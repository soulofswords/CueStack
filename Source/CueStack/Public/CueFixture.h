#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "CueFixture.generated.h"

class USpotLightComponent;
class UStaticMeshComponent;

/**
 * One patched fixture in the previs. Reads its channels from the cue stack's output and drives a spot light,
 * so what you see is what the desk is sending.
 *
 * Channels are 1-based like a patch sheet. Leave a channel at 0 to ignore it.
 */
UCLASS()
class CUESTACK_API ACueFixture : public AActor
{
	GENERATED_BODY()

public:
	ACueFixture();
	void ApplyLook();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patch")
	int32 Universe = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patch")
	int32 DimmerChannel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patch")
	int32 ShutterChannel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patch")
	int32 RedChannel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patch")
	int32 GreenChannel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patch")
	int32 BlueChannel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patch")
	int32 WhiteChannel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patch")
	int32 PanChannel = 0;

	/** Optional 16-bit fine channel paired with PanChannel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patch")
	int32 PanFineChannel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patch")
	int32 TiltChannel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patch")
	int32 TiltFineChannel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patch")
	int32 ZoomChannel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beam")
	float MaxLumens = 60000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beam")
	float ZoomMinDegrees = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beam")
	float ZoomMaxDegrees = 45.f;

	/** Full pan/tilt travel, in degrees either side of centre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beam")
	float PanRangeDegrees = 270.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Beam")
	float TiltRangeDegrees = 135.f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Fixture")
	TObjectPtr<USpotLightComponent> Beam;

	UPROPERTY(VisibleAnywhere, Category = "Fixture")
	TObjectPtr<UStaticMeshComponent> Body;

private:
	/** Reads a channel as 0-255. Unpatched channels read 0. */
	uint8 ReadChannel(int32 Channel) const;

	/** Reads a 16-bit pair as 0-65535. A missing fine channel yields the scaled coarse value. */
	uint16 ReadWideChannel(int32 CoarseChannel, int32 FineChannel) const;
};
