#include "CueStackSubsystem.h"

#include "CueList.h"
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

void UCueStackSubsystem::Record()
{
	if (!InputPort.IsValid())
	{
		UE_LOG(LogCueStack, Warning, TEXT("RECORD failed: no DMX input port configured."));
		return;
	}

	if (!CueList)
	{
		UE_LOG(LogCueStack, Warning, TEXT("RECORD failed: no cue list loaded."));
		return;
	}

	FCue NewCue;
	NewCue.FadeTime = 3.f;

	if (const FCue* Previous = GetCue(CurrentIndex))
	{
		NewCue.Number = Previous->Number + 1.f;
	}
	NewCue.Label = FString::Printf(TEXT("Q%s"), *FString::SanitizeFloat(NewCue.Number));

	for (const TPair<int32, TSharedPtr<FDMXSignal, ESPMode::ThreadSafe>>& Signal : InputPort.Pin()->GameThreadGetAllDMXSignals())
	{
		if (!Signal.Value.IsValid())
		{
			continue;
		}

		FCueUniverse Entry;
		Entry.Universe = Signal.Key;
		Entry.Channels = Signal.Value->ChannelData;
		NewCue.Look.Add(MoveTemp(Entry));
	}

	if (NewCue.Look.Num() == 0)
	{
		UE_LOG(LogCueStack, Warning, TEXT("RECORD captured nothing: the console is not sending DMX to the input port."));
		return;
	}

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
	OutputLook.Reset();
}

void UCueStackSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (Phase == ECueStackPhase::Waiting)
	{
		const FCue* Cue = GetCue(PendingIndex);
		PhaseElapsed += DeltaTime;
		if (!Cue || PhaseElapsed >= Cue->WaitTime)
		{
			Phase = ECueStackPhase::Fading;
			PhaseElapsed = 0.f;
		}
	}
	else if (Phase == ECueStackPhase::Fading)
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

	if (bSendToOutputPort && OutputPort.IsValid())
	{
		for (const FCueUniverse& Universe : OutputLook)
		{
			const FCueUniverse* LastSent = CueStack::FindUniverse(LastSentLook, Universe.Universe);

			TMap<int32, uint8> ChangedChannels;
			for (int32 Channel = 0; Channel < Universe.Channels.Num(); ++Channel)
			{
				const uint8 Value = Universe.GetChannel(Channel);
				if (!LastSent || LastSent->GetChannel(Channel) != Value)
				{
					ChangedChannels.Add(Channel, Value);
				}
			}

			if (ChangedChannels.Num() > 0)
			{
				OutputPort.Pin()->SendDMX(Universe.Universe, ChangedChannels);
			}
		}
	}

	LastSentLook = OutputLook;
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
