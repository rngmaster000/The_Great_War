#include "Core/TGWPlayerController.h"

#include "Engine/Engine.h"

ATGWPlayerController::ATGWPlayerController()
{
PrimaryActorTick.bCanEverTick = true;
bShowMouseCursor = true;
DefaultMouseCursor = EMouseCursor::Default;
}

void ATGWPlayerController::BeginPlay()
{
Super::BeginPlay();

FInputModeGameAndUI InputMode;
InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockInFullscreen);
InputMode.SetHideCursorDuringCapture(false);
SetInputMode(InputMode);
}

void ATGWPlayerController::Tick(float DeltaSeconds)
{
Super::Tick(DeltaSeconds);

if (bShowFPS && GEngine && DeltaSeconds > 0.f)
{
SmoothedDelta = FMath::Lerp(SmoothedDelta, DeltaSeconds, 0.05f);
GEngine->AddOnScreenDebugMessage(
1, 0.f, FColor::Green,
FString::Printf(TEXT("FPS: %.0f  (%.1f ms)"), 1.f / SmoothedDelta, SmoothedDelta * 1000.f));
}
}
