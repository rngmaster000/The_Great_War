#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TGWPlayerController.generated.h"

UCLASS()
class THE_GREAT_WAR_API ATGWPlayerController : public APlayerController
{
GENERATED_BODY()

public:
ATGWPlayerController();

virtual void Tick(float DeltaSeconds) override;

protected:
virtual void BeginPlay() override;

UPROPERTY(EditAnywhere, Category = "Debug")
bool bShowFPS = true;

private:
float SmoothedDelta = 0.016f;
};
