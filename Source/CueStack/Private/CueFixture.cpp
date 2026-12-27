#include "CueFixture.h"

#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CueStackSubsystem.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

ACueFixture::ACueFixture()
{
	PrimaryActorTick.bCanEverTick = true;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	SetRootComponent(Body);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		Body->SetStaticMesh(CylinderMesh.Object);
		Body->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.5f));
	}

	// The lens sits at the bottom of the body so the beam leaves the head, not its centre.
	Beam = CreateDefaultSubobject<USpotLightComponent>(TEXT("Beam"));
	Beam->SetupAttachment(Body);
	Beam->SetRelativeLocation(FVector(0.f, 0.f, -50.f));
	Beam->SetMobility(EComponentMobility::Movable);
	Beam->SetIntensity(0.f);
	Beam->SetAttenuationRadius(4000.f);
	Beam->SetInnerConeAngle(2.f);
	Beam->SetOuterConeAngle(20.f);
	Beam->SetVolumetricScatteringIntensity(2.5f);
	Beam->SetCastShadows(false);
}

void ACueFixture::BeginPlay()
{
	Super::BeginPlay();
}

void ACueFixture::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    ApplyLook();
}

void ACueFixture::ApplyLook()
{

	const UWorld* World = GetWorld();
	UCueStackSubsystem* CueStack = World ? World->GetSubsystem<UCueStackSubsystem>() : nullptr;
	if (!CueStack || !Beam)
	{
		return;
	}

	const float Dimmer = DimmerChannel > 0 ? ReadChannel(DimmerChannel) / 255.f : 1.f;
	const bool bShutterOpen = ShutterChannel <= 0 || ReadChannel(ShutterChannel) >= 128;
	Beam->SetIntensity(bShutterOpen ? MaxLumens * Dimmer : 0.f);

	const float Red = ReadChannel(RedChannel) / 255.f;
	const float Green = ReadChannel(GreenChannel) / 255.f;
	const float Blue = ReadChannel(BlueChannel) / 255.f;
	const float White = ReadChannel(WhiteChannel) / 255.f;

	// White is added on top of the colour channels, the way an LED engine mixes its dedicated white die.
	FLinearColor Color(Red, Green, Blue);
	Color += FLinearColor(White, White, White);
	Beam->SetLightColor(Color.GetClamped());

    // Keep the patch transform intact. A hanging head points down when unpatched.
    const float Pan = PanChannel ? (ReadWideChannel(PanChannel, PanFineChannel) / 32767.5f - 1.f) * PanRangeDegrees : 0.f;
    const float Tilt = TiltChannel ? (ReadWideChannel(TiltChannel, TiltFineChannel) / 32767.5f - 1.f) * TiltRangeDegrees : -90.f;
    Beam->SetRelativeRotation(FRotator(Tilt, Pan, 0.f));

	if (ZoomChannel > 0)
	{
		const float Normalized = ReadChannel(ZoomChannel) / 255.f;
		Beam->SetOuterConeAngle(FMath::Lerp(ZoomMinDegrees, ZoomMaxDegrees, Normalized));
		Beam->SetInnerConeAngle(Beam->OuterConeAngle * 0.15f);
	}
}

uint8 ACueFixture::ReadChannel(int32 Channel) const
{
	const UWorld* World = GetWorld();
	UCueStackSubsystem* CueStack = World ? World->GetSubsystem<UCueStackSubsystem>() : nullptr;
	return (CueStack && Channel > 0) ? CueStack->GetChannelValue(Universe, Channel - 1) : 0;
}

uint16 ACueFixture::ReadWideChannel(int32 CoarseChannel, int32 FineChannel) const
{
	const uint16 Coarse = ReadChannel(CoarseChannel);
	if (FineChannel <= 0)
	{
		return Coarse * 257;
	}

	return static_cast<uint16>((Coarse << 8) | ReadChannel(FineChannel));
}
