#include "Core/TGWPlayerController.h"

#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Map/TGWMapSubsystem.h"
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

InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ATGWPlayerController::OnLeftClick);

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

void ATGWPlayerController::OnLeftClick()
{
UWorld* World = GetWorld();
UTGWMapSubsystem* Map = World ? World->GetSubsystem<UTGWMapSubsystem>() : nullptr;
if (!Map)
{
return;
}

FVector Origin;
FVector Direction;
if (!DeprojectMousePositionToWorld(Origin, Direction) || Direction.Z > -KINDA_SMALL_NUMBER)
{
return;
}

// Intersect the mouse ray with the ground plane Z = 20 (province surface).
const FVector Hit = FMath::LinePlaneIntersection(
Origin, Origin + Direction * 10000000.0, FVector(0.0, 0.0, 20.0), FVector::UpVector);

Map->SelectProvince(Map->FindProvinceAt(FVector2D(Hit.X, Hit.Y)));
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

if (const UWorld* World = GetWorld())
{
if (const UTGWMapSubsystem* Map = World->GetSubsystem<UTGWMapSubsystem>())
{
const FTGWProvince* P = Map->GetProvince(Map->GetSelectedProvinceId());
if (P)
{
const FTGWCountry* C = Map->FindCountry(P->OwnerId);
GEngine->AddOnScreenDebugMessage(
3, 0.f, FColor::Cyan,
FString::Printf(TEXT("Secili bolge: %s | Sahibi: %s"), *P->Name, C ? *C->Name : TEXT("?")));
}
else
{
GEngine->AddOnScreenDebugMessage(3, 0.f, FColor::White, TEXT("Bolge secmek icin sol tikla"));
}
}
}
}
