#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "LevelSpec.generated.h"

/** A box of the play space, in centimetres. Mins/maxes are relative to the level actor. */
USTRUCT(BlueprintType)
struct FLevelBlock
{
	GENERATED_BODY()

	FLevelBlock() = default;
	FLevelBlock(FVector InMin, FVector InMax, bool bInHazard = false)
		: Min(InMin), Max(InMax), bHazard(bInHazard) {}

	UPROPERTY(EditAnywhere, Category = "Level")
	FVector Min = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Level")
	FVector Max = FVector::ZeroVector;

	/** Touching a hazard counts as a death, like lava or a spike pit. */
	UPROPERTY(EditAnywhere, Category = "Level")
	bool bHazard = false;
};

/**
 * The described world an agent plays. This is the "game spec" a QA run is written against: geometry, spawn,
 * goal, and the height a fall counts as a death below.
 */
UCLASS(BlueprintType)
class CUESTACK_API ULevelSpec : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Level")
	FString LevelName;

	UPROPERTY(EditAnywhere, Category = "Level")
	TArray<FLevelBlock> Blocks;

	UPROPERTY(EditAnywhere, Category = "Level")
	FVector SpawnLocation = FVector(0.f, 0.f, 100.f);

	/** Touch this to win. */
	UPROPERTY(EditAnywhere, Category = "Level")
	FLevelBlock ExitBox = FLevelBlock(FVector(1800.f, -300.f, 0.f), FVector(2200.f, 300.f, 400.f));

	/** Falling below this Z is a death. */
	UPROPERTY(EditAnywhere, Category = "Level")
	float KillZ = -1000.f;
};