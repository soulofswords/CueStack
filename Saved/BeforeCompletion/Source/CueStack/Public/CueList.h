#pragma once

#include "CoreMinimal.h"
#include "CueTypes.h"
#include "Engine/DataAsset.h"

#include "CueList.generated.h"

/** An ordered cue stack for one show. Save one of these per production. */
UCLASS(BlueprintType)
class CUESTACK_API UCueList : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Show")
	FString ShowName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Show")
	TArray<FCue> Cues;
};
