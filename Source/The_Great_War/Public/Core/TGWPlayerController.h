#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TGWPlayerController.generated.h"

class UTGWTimeSubsystem;

UCLASS()
class THE_GREAT_WAR_API ATGWPlayerController : public APlayerController
{
GENERATED_BODY()

public:
ATGWPlayerController();

virtual void Tick(float DeltaSeconds) override;

protected:
virtual void BeginPlay() override;
virtual void SetupInputComponent() override;

void TogglePause();
void IncreaseSpeed();
void DecreaseSpeed();
void SetGameSpeed(int32 Level);
void OnLeftClick();

UTGWTimeSubsystem* GetTimeSubsystem() const;

UPROPERTY(EditAnywhere, Category = "Debug")
bool bShowFPS = true;

private:
float SmoothedDelta = 0.016f;
};
