#include "CueStackSubsystem.h"

#include "CueList.h"
#include "CueFixture.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "DMXSubsystem.h"
#include "IO/DMXInputPort.h"
#include "IO/DMXOutputPort.h"
#include "IO/DMXPortManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogCueStack, Log, All);

namespace
{
	/** Channel count of a DMX universe. */
	constexpr int32 GDMXChannelsPerUniverse = 512;

	/** Finds the port named like the settings do, else the first one. */
	template <typename PortType>
	TSharedPtr<PortType, ESPMode::ThreadSafe> FindPort(const TArray<TSharedRef<PortType, ESPMode::ThreadSafe>>& Ports, const TCHAR* PreferredName)
	{
		for (const TSharedRef<PortType, ESPMode::ThreadSafe>& Port : Ports)
		{
			if (Port->GetPortName().Equals(PreferredName, ESearchCase::IgnoreCase))
			{
				return Port;
			}
		}

		if (Ports.Num() == 0)
		{
			return nullptr;
		}

		return Ports[0];
	}
}

void UCueStackSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FDMXPortManager& PortManager = FDMXPortManager::Get();
	InputPort = FindPort<FDMXInputPort>(PortManager.GetInputPorts(), TEXT("Console"));
	OutputPort = FindPort<FDMXOutputPort>(PortManager.GetOutputPorts(), TEXT("Rig"));

	UE_LOG(LogCueStack, Log, TEXT("Cue stack ready. Input port: %s, output port: %s"),
		InputPort.IsValid() ? *InputPort.Pin()->GetPortName() : TEXT("none"),
		OutputPort.IsValid() ? *OutputPort.Pin()->GetPortName() : TEXT("none"));
}

void UCueStackSubsystem::Deinitialize()
{
	CueList = nullptr;
	InputPort.Reset();
	OutputPort.Reset();

	Super::Deinitialize();
}

bool UCueStackSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::Editor;
}

TStatId UCueStackSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCueStackSubsystem, STATGROUP_Tickables);
}

void UCueStackSubsystem::SetCueList(UCueList* InCueList)
{
	SetLive(false);
	CueList = InCueList;
	CurrentIndex = CueList && CueList->Cues.Num() > 0 ? 0 : INDEX_NONE;
	PendingIndex = INDEX_NONE;
	Phase = ECueStackPhase::Idle;
	PhaseElapsed = 0.f;
	FadeAlpha = 0.f;

	OutputLook.Reset();
	LastSentLook.Reset();

	// Starting on cue 1 means its look is already on stage, not fading in from black.
	if (const FCue* FirstCue = GetCue(CurrentIndex))
	{
		OutputLook = FirstCue->Look;
	}
}

int32 UCueStackSubsystem::NumCues() const
{
	return CueList ? CueList->Cues.Num() : 0;
}

const FCue* UCueStackSubsystem::GetCue(int32 Index) const
{
	return CueList && CueList->Cues.IsValidIndex(Index) ? &CueList->Cues[Index] : nullptr;
}

void UCueStackSubsystem::Go()
{
	if (NumCues() == 0)
	{
		return;
	}

	const int32 Target = (CurrentIndex == INDEX_NONE) ? 0 : CurrentIndex + 1;
	if (Target >= NumCues())
	{
		UE_LOG(LogCueStack, Verbose, TEXT("GO ignored: already on the last cue."));
		return;
	}

	GoTo(Target);
}

void UCueStackSubsystem::Back()
{
	if (NumCues() == 0)
	{
		return;
	}

	GoTo(FMath::Max(0, CurrentIndex - 1));
}

void UCueStackSubsystem::GoTo(int32 Index)
{
	const FCue* Cue = GetCue(Index);
	if (!Cue)
	{
		return;
	}

	BeginTransition(Index);
}

void UCueStackSubsystem::BeginTransition(int32 TargetIndex)
{
	const FCue* Cue = GetCue(TargetIndex);
	if (!Cue)
	{
		return;
	}

	SetLive(false);
	PendingIndex = TargetIndex;
	FromLook = OutputLook;
	TargetLook = Cue->Look;

	FadeAlpha = 0.f;
	PhaseElapsed = 0.f;
	Phase = Cue->WaitTime > 0.f ? ECueStackPhase::Waiting : ECueStackPhase::Fading;

	// A zero-length fade still has to land the cue.
	if (Phase == ECueStackPhase::Fading && Cue->FadeTime <= 0.f)
	{
		OutputLook = TargetLook;
		CurrentIndex = PendingIndex;
		PendingIndex = INDEX_NONE;
		Phase = ECueStackPhase::Idle;
		FadeAlpha = 1.f;
	}
}

void UCueStackSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (!World.GetMapName().EndsWith(TEXT("Stage"))) return;
    SetCueList(LoadObject<UCueList>(nullptr,TEXT("/Game/Shows/LS_Demo.LS_Demo")));
    bCapture = FParse::Param(FCommandLine::Get(), TEXT("CueCapture"));
    bDemo = bCapture || FParse::Param(FCommandLine::Get(), TEXT("CueDemo"));
    if (FParse::Param(FCommandLine::Get(), TEXT("CueLive"))) SetLive(true);
}

void UCueStackSubsystem::SetLive(bool bEnable)
{
    Notice.Reset();
    bLive = bEnable;
    if (bLive)
    {
        SetSendToRig(false);
        bDemo = false;
        Phase = ECueStackPhase::Idle;
        PendingIndex = INDEX_NONE;
    }
}

bool UCueStackSubsystem::ReadConsole(TArray<FCueUniverse>& Look)
{
    const auto Port = InputPort.Pin();
    if (!Port) return false;
    TArray<FCueUniverse> Frames;
    for (const auto& Entry : Port->GameThreadGetAllDMXSignals())
    {
        if (!Entry.Value) continue;
        FCueUniverse& Frame = Frames.AddDefaulted_GetRef();
        Frame.Universe = Port->ConvertExternToLocalUniverseID(Entry.Key);
        Frame.Channels = Entry.Value->ChannelData;
    }
    if (!Frames.Num()) return false;
    Look = MoveTemp(Frames);
    return true;
}

void UCueStackSubsystem::Record()
{
    FCue NewCue;
    if (!CueList || !ReadConsole(NewCue.Look))
    {
        Notice = TEXT("REC failed. Load a show and check DMX input.");
        return;
    }
    SetLive(false);
    const FCue* Previous = GetCue(CurrentIndex);
    const FCue* Next = GetCue(CurrentIndex+1);
    NewCue.Number = Previous ? Previous->Number + 1.f : 1.f;
    if (Previous && Next) NewCue.Number = (Previous->Number + Next->Number) * .5f;
    NewCue.Label = TEXT("Console snapshot");
    CueList->Modify();
	const int32 InsertAt = (CurrentIndex == INDEX_NONE) ? 0 : CurrentIndex + 1;
	CueList->MarkPackageDirty();
	CueList->Cues.Insert(NewCue, InsertAt);

	// Land in the recorded cue instantly; a fade from the previous look would be wrong here.
	CurrentIndex = InsertAt;
	PendingIndex = INDEX_NONE;
	Phase = ECueStackPhase::Idle;
	FadeAlpha = 1.f;
	OutputLook = NewCue.Look;
	LastSentLook.Reset();

	UE_LOG(LogCueStack, Log, TEXT("Recorded Q%s with %d universes."), *FString::SanitizeFloat(NewCue.Number), NewCue.Look.Num());
}

void UCueStackSubsystem::Blackout()
{
	Phase = ECueStackPhase::Idle;
	PendingIndex = INDEX_NONE;
	FadeAlpha = 0.f;
	SetLive(false);
	bDemo = false;
	OutputLook.Reset();
	Notice = TEXT("Blackout");
}

void UCueStackSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
    if (bLive)
        Notice = ReadConsole(OutputLook) ? TEXT("Live DMX") : TEXT("Waiting for input");
    if (GetWorld()->IsGameWorld() && CueList)
    {
        if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
        {
            if (PC->WasInputKeyJustPressed(EKeys::SpaceBar)) { bDemo = false; Go(); }
            if (PC->WasInputKeyJustPressed(EKeys::BackSpace)) { bDemo = false; Back(); }
            if (PC->WasInputKeyJustPressed(EKeys::B)) Blackout();
            if (PC->WasInputKeyJustPressed(EKeys::L)) SetLive(!bLive);
            if (PC->WasInputKeyJustPressed(EKeys::A)) { SetLive(false); bDemo = true; }
        }
        if (bDemo && Phase == ECueStackPhase::Idle && NumCues() && (Hold += DeltaTime) >= 3.f)
        {
            if (bCapture && CurrentIndex == NumCues()-1 && Hold > 4.f)
                FPlatformMisc::RequestExit(false);
            else if (Hold - DeltaTime < 3.f)
            {
                if (bCapture)
                {
                    const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Review/Q%d.png"), CurrentIndex+1));
                    FScreenshotRequest::RequestScreenshot(File,false,false);
                }
                if (!bCapture || CurrentIndex < NumCues()-1)
                {
                    Hold = 0;
                    GoTo((CurrentIndex+1)%NumCues());
                }
            }
        }
    }

	if (Phase == ECueStackPhase::Waiting)
	{
		const FCue* Cue = GetCue(PendingIndex);
		PhaseElapsed += DeltaTime;
		if (!Cue || PhaseElapsed >= Cue->WaitTime)
		{
			Phase = ECueStackPhase::Fading;
			DeltaTime = Cue ? PhaseElapsed - Cue->WaitTime : 0.f;
			PhaseElapsed = 0.f;
		}
	}
	if (Phase == ECueStackPhase::Fading)
	{
		const FCue* Cue = GetCue(PendingIndex);
		if (!Cue)
		{
			Phase = ECueStackPhase::Idle;
		}
		else
		{
			PhaseElapsed += DeltaTime;
			FadeAlpha = Cue->FadeTime > 0.f ? FMath::Clamp(PhaseElapsed / Cue->FadeTime, 0.f, 1.f) : 1.f;
			CueStack::BlendLooks(FromLook, TargetLook, FadeAlpha, OutputLook);

			if (FadeAlpha >= 1.f)
			{
				CurrentIndex = PendingIndex;
				PendingIndex = INDEX_NONE;
				Phase = ECueStackPhase::Idle;
			}
		}
	}

	if (GetWorld()->WorldType == EWorldType::Editor && CueList)
    {
        for (TActorIterator<ACueFixture> It(GetWorld()); It; ++It) It->ApplyLook();
    }
    if (bSendToOutputPort && OutputPort.IsValid())
	{
		for (const FCueUniverse& Old : LastSentLook)
        {
            if (CueStack::FindUniverse(OutputLook, Old.Universe)) continue;
            TMap<int32,uint8> Clear;
            for (int32 I=1; I<=Old.Channels.Num(); ++I) Clear.Add(I,0);
            OutputPort.Pin()->SendDMX(Old.Universe,Clear);
        }
        for (const FCueUniverse& Universe : OutputLook)
		{
			const FCueUniverse* LastSent = CueStack::FindUniverse(LastSentLook, Universe.Universe);

			TMap<int32, uint8> ChangedChannels;
			for (int32 Channel = 0; Channel < FMath::Max(Universe.Channels.Num(), LastSent ? LastSent->Channels.Num() : 0); ++Channel)
			{
				const uint8 Value = Universe.GetChannel(Channel);
				if (!LastSent || LastSent->GetChannel(Channel) != Value)
				{
					ChangedChannels.Add(Channel + 1, Value);
				}
			}

			if (ChangedChannels.Num() > 0)
			{
				OutputPort.Pin()->SendDMX(Universe.Universe, ChangedChannels);
			}
		}
        LastSentLook = OutputLook;
    }
}

uint8 UCueStackSubsystem::GetChannelValue(int32 InUniverse, int32 InChannel) const
{
	if (InChannel < 0 || InChannel >= GDMXChannelsPerUniverse)
	{
		return 0;
	}

	const FCueUniverse* Universe = CueStack::FindUniverse(OutputLook, InUniverse);
	return Universe ? Universe->GetChannel(InChannel) : 0;
}

FString UCueStackSubsystem::GetStatusText() const
{
	if (!Notice.IsEmpty()) return Notice;
	const FCue* Cue = GetCue(CurrentIndex);
	if (!Cue)
	{
		return TEXT("No cue list loaded");
	}

	FString Status = FString::Printf(TEXT("Q%s  %s"), *FString::SanitizeFloat(Cue->Number), *Cue->Label);

	switch (Phase)
	{
	case ECueStackPhase::Waiting:
		Status += TEXT("  (waiting)");
		break;
	case ECueStackPhase::Fading:
		Status += FString::Printf(TEXT("  — fading %d%%"), FMath::RoundToInt(FadeAlpha * 100.f));
		break;
	default:
		break;
	}

	return Status;
}
