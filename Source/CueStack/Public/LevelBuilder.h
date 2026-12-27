#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelSpec.h"

#include "LevelBuilder.generated.h"

class APlayerStart;
class UMaterialInterface;
class UStaticMeshComponent;

/**
 * Turns a ULevelSpec into a playable world: one block actor per FLevelBlock, a player start, and an exit marker.
 * The agent only ever sees the geometry this produces, so a level is fully described by its data asset.
 */
UCLASS()
class CUESTACK_API ALevelBuilder : public AActor
{
	GENERATED_BODY()

public:
	ALevelBuilder();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, Category = "Level")
	TObjectPtr<ULevelSpec> Spec;

	UPROPERTY(EditAnywhere, Category = "Level")
	TObjectPtr<UMaterialInterface> FloorMaterial;

	UPROPERTY(EditAnywhere, Category = "Level")
	TObjectPtr<UMaterialInterface> HazardMaterial;

	UPROPERTY(EditAnywhere, Category = "Level")
	TObjectPtr<UMaterialInterface> ExitMaterial;

	/** Builds the level out of basic shape meshes. */
	void Rebuild();

	/** World position of the exit, used by the bridge to tell an agent where to go. */
	FVector ExitCenterWorld() const;

protected:
	/** Half extents of the engine's basic cube mesh, which is 100 units wide. */
	static constexpr float BlockHalfExtent = 50.f;

	/** Position of a block's bottom surface, in world space. */
	FVector BlockBottomWorld(const FLevelBlock& Block) const;

	UStaticMeshComponent* SpawnBlock(const FLevelBlock& Block, UMaterialInterface* Material, const FString& Name);

private:
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> SpawnedBlocks;

	UPROPERTY()
	TObjectPtr<APlayerStart> SpawnPoint;
};
