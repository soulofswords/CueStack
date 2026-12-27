#include "CueList.h"
#include "CueStackSubsystem.h"
#include "CueTypes.h"
#include "Editor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	FCue MakeCue(float Number, uint8 Value)
	{
		FCue Cue;
		Cue.Number = Number;
		Cue.Label = FString::Printf(TEXT("Cue %s"), *FString::SanitizeFloat(Number));
		Cue.FadeTime = 1.f;

		FCueUniverse Universe;
		Universe.Universe = 1;
		Universe.Channels.SetNumZeroed(512);
		Universe.Channels[0] = Value;
		Cue.Look.Add(Universe);

		return Cue;
	}

	UCueStackSubsystem* GetTestCueStack()
	{
		if (!GEditor)
		{
			return nullptr;
		}

		UWorld* World = GEditor->GetEditorWorldContext().World();
		return World ? World->GetSubsystem<UCueStackSubsystem>() : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCueStackBlendTest, "CueStack.BlendLooks", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCueStackBlendTest::RunTest(const FString& Parameters)
{
	FCueUniverse Dark;
	Dark.Universe = 1;
	Dark.Channels.SetNumZeroed(512);

	FCueUniverse Lit = Dark;
	Lit.Channels[0] = 255;

	TArray<FCueUniverse> From { Dark };
	TArray<FCueUniverse> To { Lit };
	TArray<FCueUniverse> Out;

	CueStack::BlendLooks(From, To, 0.f, Out);
	TestEqual(TEXT("Alpha 0 is the from look"), static_cast<int32>(Out[0].GetChannel(0)), 0);

	CueStack::BlendLooks(From, To, 1.f, Out);
	TestEqual(TEXT("Alpha 1 is the to look"), static_cast<int32>(Out[0].GetChannel(0)), 255);

	CueStack::BlendLooks(From, To, 0.5f, Out);
	TestEqual(TEXT("Alpha 0.5 is halfway"), static_cast<int32>(Out[0].GetChannel(0)), 128);

	// A universe that only exists in the incoming look must fade up from zero, not pop.
	TArray<FCueUniverse> Empty;
	CueStack::BlendLooks(Empty, To, 0.5f, Out);
	TestEqual(TEXT("Missing source universe fades from zero"), static_cast<int32>(Out[0].GetChannel(0)), 128);

	CueStack::BlendLooks(To, Empty, 0.5f, Out);
    TestEqual(TEXT("Removed universe fades out"), Out.Num() ? int32(Out[0].GetChannel(0)) : -1, 128);
    CueStack::BlendLooks(To, Empty, 1.f, Out);
    TestEqual(TEXT("Removed universe released"), Out.Num(), 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCueStackPlaybackTest, "CueStack.StackPlayback", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCueStackPlaybackTest::RunTest(const FString& Parameters)
{
	UCueStackSubsystem* CueStack = GetTestCueStack();
	if (!TestNotNull(TEXT("Cue stack subsystem exists in the editor world"), CueStack))
	{
		return false;
	}

	UCueList* Show = NewObject<UCueList>();
	Show->Cues.Add(MakeCue(1.f, 0));
	Show->Cues.Add(MakeCue(2.f, 200));
	Show->Cues.Add(MakeCue(3.f, 100));

	CueStack->SetCueList(Show);
	TestEqual(TEXT("Starts on the first cue"), CueStack->GetCurrentIndex(), 0);
	TestEqual(TEXT("First cue look is on stage immediately"), static_cast<int32>(CueStack->GetChannelValue(1, 0)), 0);

	// GO starts a one second fade out of cue 1 and into cue 2.
	CueStack->Go();
	TestTrue(TEXT("Fade started"), CueStack->GetPhase() == ECueStackPhase::Fading);
	TestEqual(TEXT("Still on cue 1 while fading"), CueStack->GetCurrentIndex(), 0);

	CueStack->Tick(0.5f);
	TestEqual(TEXT("Halfway through the fade"), static_cast<int32>(CueStack->GetChannelValue(1, 0)), 100);

	CueStack->Tick(0.6f);
	TestEqual(TEXT("Landed on cue 2"), CueStack->GetCurrentIndex(), 1);
	TestEqual(TEXT("Cue 2 look is on stage"), static_cast<int32>(CueStack->GetChannelValue(1, 0)), 200);
	TestTrue(TEXT("Idle after the fade"), CueStack->GetPhase() == ECueStackPhase::Idle);

	CueStack->Back();
	CueStack->Tick(1.f);
	TestEqual(TEXT("BACK returns to cue 1"), CueStack->GetCurrentIndex(), 0);

	// GO on the last cue must not run off the end of the stack.
	CueStack->GoTo(2);
	CueStack->Tick(1.f);
	TestEqual(TEXT("Jumped to the last cue"), CueStack->GetCurrentIndex(), 2);

	CueStack->Go();
	CueStack->Tick(1.f);
	TestEqual(TEXT("GO on the last cue stays put"), CueStack->GetCurrentIndex(), 2);

	CueStack->Blackout();
	TestEqual(TEXT("Blackout kills the output"), static_cast<int32>(CueStack->GetChannelValue(1, 0)), 0);

	Show->Cues[1].WaitTime = .25f;
    CueStack->GoTo(1);
    CueStack->Tick(.75f);
    TestEqual(TEXT("Wait carries remaining time into fade"), int32(CueStack->GetChannelValue(1,0)), 100);
    CueStack->SetLive(true);
    CueStack->SetSendToRig(true);
    TestFalse(TEXT("Live preview blocks rig feedback"), CueStack->IsSendingToRig());
    // Opt-in integration check with Scripts/console.py --cue 3.
    if (FParse::Param(FCommandLine::Get(), TEXT("CueLoopback")))
    {
        CueStack->Tick(.01f);
        TestEqual(TEXT("ArtDMX dimmer"), int32(CueStack->GetChannelValue(1,0)), 240);
        TestEqual(TEXT("Crossfire blue"), int32(CueStack->GetChannelValue(1,4)), 255);
        TestEqual(TEXT("Third head blue"), int32(CueStack->GetChannelValue(1,26)), 85);
        CueStack->Record();
        TestEqual(TEXT("REC inserted a cue"), CueStack->NumCues(), 4);
        CueStack->Blackout();
        CueStack->GoTo(CueStack->GetCurrentIndex());
        CueStack->Tick(4.f);
        TestEqual(TEXT("Replayed console snapshot"), int32(CueStack->GetChannelValue(1,26)), 85);
    }
    CueStack->SetCueList(nullptr);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
