#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"

#include "PlaytestHud.generated.h"

/** The on-screen referee readout, so a recorded run can be read back without the log. */
UCLASS()
class CUESTACK_API APlaytestHud : public AHUD
{
	GENERATED_BODY()

public:
	APlaytestHud();

	virtual void DrawHUD() override;
};
