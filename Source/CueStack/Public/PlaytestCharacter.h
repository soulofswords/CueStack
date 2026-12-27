#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"

#include "PlaytestCharacter.generated.h"

class ALevelBuilder;
class UCameraComponent;
class USpringArmComponent;

/**
 * The body an automation agent plays: no camera, no look input. The referee steps it one fixed frame at a
 * time, and every move goes through ACharacter::AddMovementInput / Jump, so it travels exactly like a player.
 */
UCLASS()
class CUESTACK_API APlaytestCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	APlaytestCharacter();

	/** One fixed simulated frame: think, move, fall, land. Called by UPlaytestSubsystem. */
	void StepAgent(float StepSeconds);

	/** Heading in world degrees the planner wants; 0 faces +X. */
	void SetAgentTurn(float InTurn) { AgentTurn = InTurn; }

	/** A planner's intent for the frames until its next decision. */
	void SetAgentInput(int8 InForward, int8 InRight) { AgentForward = InForward; AgentRight = InRight; }

	/** Latches, so a bridge network packet that repeats is harmless. */
	void SetJumpLatch(bool bPressed) { bJumpLatch = bPressed; }
	void SetRespawnLatch(bool bPressed) { bRespawnLatch = bPressed; }

protected:
	virtual void BeginPlay() override;

private:
	void ReadKeyboard();
	void Think(float StepSeconds);

	UPROPERTY(VisibleAnywhere, Category = "Playtest")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Playtest")
	TObjectPtr<UCameraComponent> ViewCamera;

	float AgentTurn = 0.f;
	int8 AgentForward = 0;
	int8 AgentRight = 0;
	bool bJumpLatch = false;
	bool bRespawnLatch = false;
	FRotator Heading;
};
