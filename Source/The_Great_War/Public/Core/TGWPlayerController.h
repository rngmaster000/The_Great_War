#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UI/STGWCountrySelect.h"
#include "TGWPlayerController.generated.h"

class UTGWMapSubsystem;

UCLASS()
class THE_GREAT_WAR_API ATGWPlayerController : public APlayerController
{
GENERATED_BODY()

public:
ATGWPlayerController();

protected:
virtual void BeginPlay() override;
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
virtual void PlayerTick(float DeltaTime) override;

private:
void ShowCountrySelect();
void HideCountrySelect();
void HandleCountryHighlighted(FName CountryId);
void HandleStartGame(FName CountryId);
void HandleLeftClick();
void HandleTimeKeys();
bool GetMouseGroundPoint(FVector& OutPoint) const;
void UpdateOnScreenInfo(float DeltaTime);

TSharedPtr<STGWCountrySelect> CountrySelectWidget;
bool bSelectingCountry = false;
bool bHideWidgetNextTick = false;
float SmoothedFps = 60.f;
};