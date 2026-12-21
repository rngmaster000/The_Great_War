#include "Core/TGWPlayerController.h"

#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Time/TGWTimeSubsystem.h"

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

void ATGWPlayerController::SetupInputComponent()
{
Super::SetupInputComponent();

if (!InputComponent)
{
return;
}

InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ATGWPlayerController::TogglePause);

InputComponent->BindKey(EKeys::Add, IE_Pressed, this, &ATGWPlayerController::IncreaseSpeed);
InputComponent->BindKey(EKeys::Equals, IE_Pressed, this, &ATGWPlayerController::IncreaseSpeed);
InputComponent->BindKey(EKeys::Subtract, IE_Pressed, this, &ATGWPlayerController::DecreaseSpeed);
InputComponent->BindKey(EKeys::Hyphen, IE_Pressed, this, &ATGWPlayerController::DecreaseSpeed);

const FKey NumberKeys[5] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five };
for (int32 i = 0; i < 5; ++i)
{
FInputKeyBinding Binding(FInputChord(NumberKeys[i]), IE_Pressed);
Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &ATGWPlayerController::SetGameSpeed, i + 1);
InputComponent->KeyBindings.Add(Binding);
}
}

UTGWTimeSubsystem* ATGWPlayerController::GetTimeSubsystem() const
{
UWorld* World = GetWorld();
return World ? World->GetSubsystem<UTGWTimeSubsystem>() : nullptr;
}

void ATGWPlayerController::TogglePause()
{
if (UTGWTimeSubsystem* Time = GetTimeSubsystem()) { Time->TogglePause(); }
}

void ATGWPlayerController::IncreaseSpeed()
{
if (UTGWTimeSubsystem* Time = GetTimeSubsystem()) { Time->IncreaseSpeed(); }
}

void ATGWPlayerController::DecreaseSpeed()
{
if (UTGWTimeSubsystem* Time = GetTimeSubsystem()) { Time->DecreaseSpeed(); }
}

void ATGWPlayerController::SetGameSpeed(int32 Level)
{
if (UTGWTimeSubsystem* Time = GetTimeSubsystem()) { Time->SetSpeed(Level); }
}

void ATGWPlayerController::Tick(float DeltaSeconds)
{
Super::Tick(DeltaSeconds);

if (!GEngine)
{
return;
}

if (bShowFPS && DeltaSeconds > 0.f)
{
SmoothedDelta = FMath::Lerp(SmoothedDelta, DeltaSeconds, 0.05f);
GEngine->AddOnScreenDebugMessage(
1, 0.f, FColor::Green,
FString::Printf(TEXT("FPS: %.0f  (%.1f ms)"), 1.f / SmoothedDelta, SmoothedDelta * 1000.f));
}

if (const UTGWTimeSubsystem* Time = GetTimeSubsystem())
{
GEngine->AddOnScreenDebugMessage(
2, 0.f, FColor::Yellow,
FString::Printf(TEXT("Tarih: %s | Hiz: %d | %s"),
*Time->GetDateString(), Time->GetSpeed(),
Time->IsPaused() ? TEXT("DURAKLATILDI (Space)") : TEXT("CALISIYOR")));
}
}
