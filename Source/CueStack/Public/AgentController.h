#pragma once

#include "CoreMinimal.h"
#include "LevelSpec.h"
#include "Subsystems/WorldSubsystem.h"

#include "AgentController.generated.h"

/** One decision from an agent planner, plus what the planner was looking at when it made it. */
USTRUCT()
struct FAgentStep
{
	GENERATED_BODY()

	/** World heading in degrees the planner wants the body to walk, 0 facing +X. */
	UPROPERTY()
	float Turn = 0.f;

	/** Whether the walk this decision starts keeps its feet on something. */
	UPROPERTY()
	bool bGroundAhead = true;

	UPROPERTY()
	int8 Forward = 0;

	UPROPERTY()
	int8 Right = 0;

	UPROPERTY()
	bool bJump = false;

	/** What the agent knows about the body: where it is, and whether it can jump. */
	UPROPERTY()
	FVector Position = FVector::ZeroVector;

	UPROPERTY()
	bool bOnGround = false;

	UPROPERTY()
	int32 RestartsSinceStart = 0;

	UPROPERTY()
	int32 FallsSinceStart = 0;
};

/**
 * The external agent for an automated run. It decides on a planner cadence (not per frame), writes every
 * decision to a JSONL transcript, and reports how the run ended. Swapping Plan() for an LLM call is the only
 * thing between this and a real agent driving the game.
 *
 * The run is a fixed number of sim frames so it replays identically; the game mode ends the session and the
 * process when it is done.
 *
 * Command line: -Persona=speedrunner -PlaytestFrames=1800 -PlaytestDecisionInterval=0.5
 */
UCLASS(Config = Game)
class CUESTACK_API UAgentController : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Only a played world is a playtest; the editor world never runs an agent. */
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** The referee steps the agent inside StepAgent; the engine must not tick it a second time. */
	virtual bool IsTickable() const override { return false; }

	/** Sets the persona to play. */
	void Configure(const FString& InPersona);

	/** Seconds between planner decisions, e.g. one LLM turn. */
	UPROPERTY(Config)
	float DecisionInterval = 0.5f;

	/** Sim seconds a single decision covers, so a planner turn is not tied to the frame rate. */
	UPROPERTY(Config)
	float TurnSeconds = 2.f;

	/** Sim frames a run may last. In frames, not seconds, so the same seed replays the same run. */
	UPROPERTY(Config)
	int32 MaxFrames = 1800;

	UPROPERTY(Config)
	TArray<FString> Personas;

private:
	/** Fills in what the planner can see about the body. */
	void Perceive(FAgentStep& OutStep, const APawn* Agent);

	/** The seam: scripted personas here, any planner that can answer Forward/Right/Jump elsewhere. */
	bool Plan(FAgentStep& OutStep);

	void WriteTextFile(const FString& RelativePath, const FString& Contents) const;

	FString Persona;
	FString TranscriptPath;

	FLevelBlock Goal;

	/** The stick: where the body walks and whether it hops. Turning it is the planner's job, like a mouse. */
	UPROPERTY(Config)
	float ForwardSpeed = 600.f;

	int32 RestartsAtStart = 0;
	int32 FallsAtStart = 0;

	float DecisionElapsed = 0.f;
	float RunElapsed = 0.f;
	int32 Turn = 0;
	int32 RunFrame = 0;
	bool bLoaded = false;
};
