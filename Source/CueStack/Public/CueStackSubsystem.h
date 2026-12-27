#pragma once

#include "CoreMinimal.h"
#include "CueTypes.h"
#include "Subsystems/WorldSubsystem.h"

#include "CueStackSubsystem.generated.h"

class UCueList;
class FDMXInputPort;
class FDMXOutputPort;

/**
 * Plays a cue stack into DMX.
 *
 * The stack is the desk: GO advances, BACK reverses, RECORD captures whatever the console is currently sending.
 * Output is written to the DMX output port (so the real rig sees it) and exposed to fixtures in the level via
 * GetChannelValue, which is what the previs renders from.
 */
UCLASS()
class CUESTACK_API UCueStackSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	//~ Begin USubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End USubsystem

	//~ Begin FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickableInEditor() const override { return true; }
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return !IsTemplate(); }
	//~ End FTickableGameObject

	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** Assigns the show to play. Clears the output. */
	void SetCueList(UCueList* InCueList);

	UCueList* GetCueList() const { return CueList; }

	/** Advances to the next cue and cross-fades into it. */
	void Go();

	/** Goes back to the previous cue. */
	void Back();

	/** Jumps to a cue by index, honouring its wait and fade times. */
	void GoTo(int32 Index);

	/** Captures the console's current DMX from the input port into a new cue after the current one, then goes to it. */
	void Record();

	/** Kills all channels. */
	void Blackout();

	void SetLive(bool bEnable);
    bool IsLive() const { return bLive; }
    virtual void OnWorldBeginPlay(UWorld& World) override;
    void SetSendToRig(bool bEnable) { bSendToOutputPort = bEnable && !bLive; LastSentLook.Reset(); }
	bool IsSendingToRig() const { return bSendToOutputPort; }

	int32 NumCues() const;
	int32 GetCurrentIndex() const { return CurrentIndex; }
	const FCue* GetCue(int32 Index) const;
	float GetFadeAlpha() const { return FadeAlpha; }
	ECueStackPhase GetPhase() const { return Phase; }

	/** Current output of a single channel, 0-255. Missing universes read as zero. */
	uint8 GetChannelValue(int32 InUniverse, int32 InChannel) const;

	FString GetStatusText() const;

private:
	/** Starts the wait/fade into TargetIndex. */
	void BeginTransition(int32 TargetIndex);
	bool ReadConsole(TArray<FCueUniverse>& Look);
    bool bLive = false;
    bool bDemo = false;
    bool bCapture = false;
    float Hold = 0;
    FString Notice;

	UPROPERTY()
	TObjectPtr<UCueList> CueList;

	int32 CurrentIndex = INDEX_NONE;
	int32 PendingIndex = INDEX_NONE;

	ECueStackPhase Phase = ECueStackPhase::Idle;
	float PhaseElapsed = 0.f;
	float FadeAlpha = 0.f;

	TArray<FCueUniverse> FromLook;
	TArray<FCueUniverse> TargetLook;
	TArray<FCueUniverse> OutputLook;
	TArray<FCueUniverse> LastSentLook;

	bool bSendToOutputPort = false;

	TWeakPtr<FDMXInputPort> InputPort;
	TWeakPtr<FDMXOutputPort> OutputPort;
};
