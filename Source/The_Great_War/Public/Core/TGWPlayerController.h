#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UI/STGWCountrySelect.h"
#include "UI/STGWGameHud.h"
#include "UI/STGWCabinetWindow.h"
#include "UI/STGWDecisionWindow.h"
#include "UI/STGWEventPopup.h" // TGW_CAB_H1
#include "TGWPlayerController.generated.h"

class UTGWMapSubsystem;
class ATGWCameraPawn;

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
virtual void SetupInputComponent() override;

private:
void ShowCountrySelect();
void HideCountrySelect();
void ShowHud();
void HideHud();
void OpenCabinet();      // TGW_CAB_H2
void ToggleCabinet();
void DestroyCabinet();
void OpenDecisions();       // TGW_V010_H2
void ToggleDecisions();
void DestroyDecisions();
void UpdateEventPopup();
void DestroyEventPopup();
void HandleCountryHighlighted(FName CountryId);
void HandleStartGame(FName CountryId);

void HandleMouse();
void HandleCameraKeys(float DeltaTime);
void HandleTimeKeys();
void HandleLeftClick();
void HandleRightClick();
void OnWheelUp();
void OnWheelDown();
void HandleWheel(float Notches);

ATGWCameraPawn* GetCameraPawn() const;
bool GetViewSize(FVector2D& OutSize) const;
bool GetMouseGroundPoint(FVector& OutPoint) const;

TSharedPtr<STGWCountrySelect> CountrySelectWidget;
TSharedPtr<STGWGameHud> HudWidget;
TSharedPtr<STGWCabinetWindow> CabinetWidget;
TSharedPtr<STGWDecisionWindow> DecisionWidget;   // TGW_V010_H3
TSharedPtr<STGWEventPopup> EventWidget; // TGW_CAB_H3
bool bSelectingCountry = false;
bool bHideWidgetNextTick = false;
float SmoothedFps = 60.f;

// Fare surukleme durumu
bool bLeftWasDown = false;
bool bMidWasDown = false;
bool bDragging = false;
bool bHaveGrab = false;
FVector GrabPoint = FVector::ZeroVector;
FVector2D PressPos = FVector2D::ZeroVector;
};