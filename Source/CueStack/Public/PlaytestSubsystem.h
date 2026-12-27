#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"

#include "PlaytestSubsystem.generated.h"

class ALevelBuilder;

/**
 * The referee for a playtest run: counts restarts and falls, records what the agent pressed each frame,
 * and says whether the run reached the exit. It also steps a run forward a frame at a time, so an automated
 * run is deterministic and does not depend on the frame rate the machine happens to reach.
 */
UCLASS()
class CUESTACK_API UPlaytestSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual TStatId GetStatId() const override;

	//~ Begin FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return !IsTemplate() && !bRunOver; }
	//~ End FTickableGameObject

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void RegisterBuilder(ALevelBuilder* InBuilder) { Builder = InBuilder; }

	/** Moves the body back to the spec start and counts a restart. */
	void RestartPlayer();

	/** Counts a death caused by falling out of the world. */
	void RecordFall() { ++Falls; }

	void RecordInput(int8 MoveForward, int8 MoveRight, bool bJump, bool bRespawn);

	bool IsVictory() const { return bVictory; }

	/** Victory or time limit. The game mode ends the session and the process once this is true. */
	bool IsRunOver() const { return bRunOver; }
	void MarkRunOver() { bRunOver = true; }

	int32 GetRestarts() const { return Restarts; }
	int32 GetFalls() const { return Falls; }
	int32 GetFrameCount() const { return FrameCount; }
	int32 GetInputHistoryCount() const { return InputHistory.Num(); }

	/**
	 * With an uncapped tick budget a single tick can run many physics frames, so a victory is judged from the
	 * whole input history rather than the last frame. Returns the earliest frame that reset an already seen
	 * checkpoint and the frame the exit was touched, as frame counts from the start of the run.
	 */
	bool WasTouchedThenReset(int32& OutTouchFrame, int32& OutRestartFrame) const;

private:
	UPROPERTY()
	TObjectPtr<ALevelBuilder> Builder;

	UPROPERTY()
	TObjectPtr<APlayerController> Player;

	int32 Restarts = 0;
	int32 Falls = 0;
	int32 FrameCount = 0;
	bool bVictory = false;
	bool bRunOver = false;
	bool bReportedNoBuilder = false;
	bool bReportedNoPawn = false;

	/** Frame index (into InputHistory) of the last frame that respawned. */
	int32 LastRespawnFrame = INDEX_NONE;

	/** Frame index of the first frame the exit was ever touched. */
	int32 FirstExitTouchFrame = INDEX_NONE;

	/** Per frame, packed as move_forward / move_right / jump / respawn. */
	TArray<uint8> InputHistory;
};
