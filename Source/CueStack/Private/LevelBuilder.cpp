#include "LevelBuilder.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerStart.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "CueStackLevel"

ALevelBuilder::ALevelBuilder()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ALevelBuilder::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Rebuild();
}

FVector ALevelBuilder::BlockBottomWorld(const FLevelBlock& Block) const
{
	return GetActorTransform().TransformPosition(FVector(Block.Min.X, Block.Min.Y, Block.Min.Z));
}

UStaticMeshComponent* ALevelBuilder::SpawnBlock(const FLevelBlock& Block, UMaterialInterface* Material, const FString& Name)
{
	const FVector Size = Block.Max - Block.Min;
	if (Size.X <= 0.f || Size.Y <= 0.f || Size.Z <= 0.f)
	{
		return nullptr;
	}

	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, FName(*Name));
	Component->SetupAttachment(RootComponent);
	Component->SetMobility(EComponentMobility::Movable);
	Component->RegisterComponent();

	Component->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Component->SetMaterial(0, Material);

	// Basic cube is 100 units on a side, centred on its origin.
	Component->SetRelativeLocation(Block.Min + Size * 0.5f);
	Component->SetRelativeScale3D(Size / (BlockHalfExtent * 2.f));

	AddInstanceComponent(Component);
	return Component;
}

void ALevelBuilder::Rebuild()
{
	for (const TObjectPtr<UStaticMeshComponent>& Block : SpawnedBlocks)
	{
		if (Block)
		{
			Block->DestroyComponent();
		}
	}
	SpawnedBlocks.Reset();

	if (!Spec)
	{
		return;
	}

	int32 Index = 0;
	for (const FLevelBlock& Block : Spec->Blocks)
	{
		// The exit is a goal volume, not a wall: its marker below has no collision.
		if (Block.Min.Equals(Spec->ExitBox.Min, 1.f) && Block.Max.Equals(Spec->ExitBox.Max, 1.f))
		{
			continue;
		}

		const FString Name = FString::Printf(TEXT("Block_%d"), Index++);
		if (UStaticMeshComponent* Component = SpawnBlock(Block, Block.bHazard ? HazardMaterial : FloorMaterial, Name))
		{
			Component->SetCollisionProfileName(Block.bHazard ? TEXT("OverlapAllDynamic") : TEXT("BlockAll"));
			if (Block.bHazard)
			{
				Component->SetGenerateOverlapEvents(true);
			}
			SpawnedBlocks.Add(Component);
		}
	}

	// Visual marker only; the game mode checks the box itself.
	if (UStaticMeshComponent* ExitMarker = SpawnBlock(Spec->ExitBox, ExitMaterial, TEXT("Exit")))
	{
		ExitMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SpawnedBlocks.Add(ExitMarker);
	}

	const FRotator SpawnRotation(0.f, 90.f, 0.f);
	const FVector SpawnLocation = GetActorTransform().TransformPosition(Spec->SpawnLocation);

	if (!SpawnPoint)
	{
		SpawnPoint = GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), SpawnLocation, SpawnRotation);
	}

	if (SpawnPoint)
	{
		SpawnPoint->SetActorLocation(SpawnLocation);
		SpawnPoint->SetActorRotation(SpawnRotation);
	}

	GetWorld()->GetWorldSettings()->KillZ = GetActorTransform().TransformPosition(FVector(0.f, 0.f, Spec->KillZ)).Z;
}

FVector ALevelBuilder::ExitCenterWorld() const
{
	return Spec ? GetActorTransform().TransformPosition((Spec->ExitBox.Min + Spec->ExitBox.Max) * 0.5f) : GetActorLocation();
}

#undef LOCTEXT_NAMESPACE
