#include "PlaytestCharacter.h"

#include "AgentController.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "LevelBuilder.h"
#include "Misc/CommandLine.h"
#include "PlaytestSubsystem.h"

namespace
{
	/** Degrees per second the body turns while the steering input is held. */
	constexpr float TurnRateDegrees = 120.f;
}

APlaytestCharacter::APlaytestCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	// The body keeps its own heading; the controller yaw is only ever a readout of it for the spring arm.
	bUseControllerRotationYaw = true;

	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = false;
	Movement->JumpZVelocity = 700.f;
	Movement->AirControl = 0.75f;
	Movement->MaxWalkSpeed = 600.f;
	Movement->GravityScale = 1.75f;
	Movement->BrakingDecelerationWalking = 2048.f;

	// The camera only exists so a recorded run can be watched; the agent never reads it.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 900.f;
	CameraBoom->SetRelativeRotation(FRotator(-25.f, 0.f, 0.f));
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = false;

	ViewCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ViewCamera"));
	ViewCamera->SetupAttachment(CameraBoom);
	ViewCamera->SetFieldOfView(80.f);
	ViewCamera->bUsePawnControlRotation = false;
}

void APlaytestCharacter::BeginPlay()
{
	Super::BeginPlay();
	Heading = GetActorRotation();
}

void APlaytestCharacter::Think(float StepSeconds)
{
	if (UAgentController* Agent = GetWorld()->GetSubsystem<UAgentController>())
	{
		Agent->Tick(StepSeconds);
	}
}

void APlaytestCharacter::ReadKeyboard()
{
	APlayerController* InputController = Cast<APlayerController>(GetController());
	UPlaytestSubsystem* Playtest = GetWorld()->GetSubsystem<UPlaytestSubsystem>();
	if (!InputController || !Playtest)
	{
		return;
	}

	// Whoever holds the controller drives: a keyboard for a person, the agent's step for a scripted run.
	const int8 Forward = FMath::Clamp<int8>(AgentForward + (InputController->IsInputKeyDown(EKeys::W) ? 1 : 0) - (InputController->IsInputKeyDown(EKeys::S) ? 1 : 0), -1, 1);
	const int8 Right = FMath::Clamp<int8>(AgentRight + (InputController->IsInputKeyDown(EKeys::D) ? 1 : 0) - (InputController->IsInputKeyDown(EKeys::A) ? 1 : 0), -1, 1);

	const bool bJump = InputController->IsInputKeyDown(EKeys::SpaceBar) || bJumpLatch;
	const bool bRespawn = InputController->IsInputKeyDown(EKeys::R) || bRespawnLatch;

	if (Forward == 0 && Right == 0 && !bJump && !bRespawn)
	{
		return;
	}

	Playtest->RecordInput(Forward, Right, bJump, bRespawn);

	// Intent follows the body's heading: local +X is "onward", local +Y is "sideways".
	AddMovementInput(GetActorForwardVector(), Forward);
	AddMovementInput(GetActorRightVector(), Right);

	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (bJump && Movement->IsMovingOnGround())
	{
		Jump();
	}

	if (bRespawn)
	{
		bRespawnLatch = false;
		Playtest->RestartPlayer();
	}
}

void APlaytestCharacter::StepAgent(float StepSeconds)
{
	Think(StepSeconds);

	// The body holds whatever heading the agent asks for. Nothing else changes yaw, so a batch of planner turns
	// replays exactly: -Turn=0 walks +X, -Turn=90 walks +Y, and so on.
	Heading.Yaw = FMath::UnwindDegrees(static_cast<float>(AgentTurn));
	SetActorRotation(FRotator(0.f, Heading.Yaw, 0.f));
	if (APlayerController* InputController = Cast<APlayerController>(GetController()))
	{
		InputController->SetControlRotation(FRotator(0.f, Heading.Yaw, 0.f));
	}

	ReadKeyboard();

	// Only holds while the key is held, so the agent's next decision is free to drop it.
	if (bJumpLatch && GetCharacterMovement()->IsMovingOnGround())
	{
		bJumpLatch = false;
	}
}