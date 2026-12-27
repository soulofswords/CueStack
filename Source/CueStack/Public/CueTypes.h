#pragma once

#include "CoreMinimal.h"

#include "CueTypes.generated.h"

/** One universe of channel values. Channel indices are 0-based, universe numbers are 1-based like on a desk. */
USTRUCT(BlueprintType)
struct FCueUniverse
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cue")
	int32 Universe = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cue")
	TArray<uint8> Channels;

	uint8 GetChannel(int32 Channel) const { return Channels.IsValidIndex(Channel) ? Channels[Channel] : 0; }
	void SetChannel(int32 Channel, uint8 Value) { if (Channels.IsValidIndex(Channel)) Channels[Channel] = Value; }
};

/** One cue on the stack: a recorded look plus its timings. */
USTRUCT(BlueprintType)
struct FCue
{
	GENERATED_BODY()

	/** Desk cue number, e.g. 1, 1.5, 2. Kept as float because theatre cue numbers are not integers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cue")
	float Number = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cue")
	FString Label;

	/** Seconds to cross-fade into this cue. 0 snaps. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cue")
	float FadeTime = 3.f;

	/** Seconds to hold before the fade starts (wait time). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cue")
	float WaitTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cue")
	TArray<FCueUniverse> Look;
};

UENUM(BlueprintType)
enum class ECueStackPhase : uint8
{
	Idle,
	Waiting,
	Fading
};

namespace CueStack
{
	/** Finds a universe in a look. Returns nullptr when absent. */
	inline const FCueUniverse* FindUniverse(const TArray<FCueUniverse>& Look, int32 InUniverse)
	{
		return Look.FindByPredicate([InUniverse](const FCueUniverse& Entry) { return Entry.Universe == InUniverse; });
	}

	/**
	 * Cross-fades two looks. Channels missing from either side fade from or to zero, which is what a desk does
	 * when a fixture is not in the incoming cue.
	 */
	inline void BlendLooks(const TArray<FCueUniverse>& From, const TArray<FCueUniverse>& To, float Alpha, TArray<FCueUniverse>& Out)
	{
		Out.Reset();
		Alpha = FMath::Clamp(Alpha, 0.f, 1.f);

		for (const FCueUniverse& Target : To)
		{
			const FCueUniverse* Source = FindUniverse(From, Target.Universe);

			FCueUniverse Blended;
			Blended.Universe = Target.Universe;
			Blended.Channels.SetNumZeroed(FMath::Max(Target.Channels.Num(), Source ? Source->Channels.Num() : 0));

			for (int32 Channel = 0; Channel < Blended.Channels.Num(); ++Channel)
			{
				const float SourceValue = Source ? Source->GetChannel(Channel) : 0.f;
				const float Value = FMath::Lerp(SourceValue, static_cast<float>(Target.GetChannel(Channel)), Alpha);
				Blended.Channels[Channel] = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Value), 0, 255));
			}

			Out.Add(MoveTemp(Blended));
        }
        if (Alpha < 1.f)
        {
            for (const FCueUniverse& Source : From)
            {
                if (FindUniverse(To, Source.Universe)) continue;
                FCueUniverse& Fading = Out.Add_GetRef(Source);
                for (uint8& Value : Fading.Channels)
                    Value = static_cast<uint8>(FMath::RoundToInt(Value * (1.f - Alpha)));
            }
        }
	}
}
