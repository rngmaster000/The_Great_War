#include "Core/TGWPlayerController.h"
#include "Core/TGWPlayerSubsystem.h"
#include "Map/TGWMapSubsystem.h"
#include "Time/TGWTimeSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"

ATGWPlayerController::ATGWPlayerController()
{
bShowMouseCursor = true;
PrimaryActorTick.bCanEverTick = true;
}

void ATGWPlayerController::BeginPlay()
{
Super::BeginPlay();

bShowMouseCursor = true;
FInputModeGameAndUI InputMode;
InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockInFullscreen);
InputMode.SetHideCursorDuringCapture(false);
SetInputMode(InputMode);

ShowCountrySelect();
}

void ATGWPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
HideCountrySelect();
Super::EndPlay(EndPlayReason);
}

void ATGWPlayerController::ShowCountrySelect()
{
UWorld* World = GetWorld();
UTGWMapSubsystem* Map = World ? World->GetSubsystem<UTGWMapSubsystem>() : nullptr;
if (!Map || !GEngine || !GEngine->GameViewport)
{
return;
}

UTGWTimeSubsystem* Time = World->GetSubsystem<UTGWTimeSubsystem>();
const FString DateText = Time ? Time->GetDateString() : FString();

CountrySelectWidget = SNew(STGWCountrySelect)
.MapSubsystem(TWeakObjectPtr<UTGWMapSubsystem>(Map))
.DateText(DateText)
.OnCountryHighlighted(FTGWOnCountryAction::CreateUObject(this, &ATGWPlayerController::HandleCountryHighlighted))
.OnStartGame(FTGWOnCountryAction::CreateUObject(this, &ATGWPlayerController::HandleStartGame));

GEngine->GameViewport->AddViewportWidgetContent(CountrySelectWidget.ToSharedRef(), 10);
bSelectingCountry = true;
}

void ATGWPlayerController::HideCountrySelect()
{
if (CountrySelectWidget.IsValid() && GEngine && GEngine->GameViewport)
{
GEngine->GameViewport->RemoveViewportWidgetContent(CountrySelectWidget.ToSharedRef());
}
CountrySelectWidget.Reset();
}

void ATGWPlayerController::HandleCountryHighlighted(FName CountryId)
{
UWorld* World = GetWorld();
UTGWMapSubsystem* Map = World ? World->GetSubsystem<UTGWMapSubsystem>() : nullptr;
if (!Map)
{
return;
}

Map->SetHighlightedCountry(CountryId);

// Kamerayi ulkenin merkezine tasi
if (APawn* P = GetPawn())
{
const FVector Center = Map->GetCountryCenter(CountryId);
const FVector Loc = P->GetActorLocation();
P->SetActorLocation(FVector(Center.X, Center.Y, Loc.Z));
}
}

void ATGWPlayerController::HandleStartGame(FName CountryId)
{
UWorld* World = GetWorld();
if (!World)
{
return;
}

if (UTGWPlayerSubsystem* PlayerSub = World->GetSubsystem<UTGWPlayerSubsystem>())
{
PlayerSub->SetPlayerCountry(CountryId);
}
if (UTGWMapSubsystem* Map = World->GetSubsystem<UTGWMapSubsystem>())
{
Map->SetHighlightedCountry(CountryId);
Map->ClearSelection();
}

bSelectingCountry = false;
bHideWidgetNextTick = true; // paneli bir sonraki karede kaldir (kendi callback'inde silinmesin)
}

void ATGWPlayerController::PlayerTick(float DeltaTime)
{
Super::PlayerTick(DeltaTime);

if (bHideWidgetNextTick)
{
bHideWidgetNextTick = false;
HideCountrySelect();
}

if (WasInputKeyJustPressed(EKeys::LeftMouseButton))
{
HandleLeftClick();
}

if (!bSelectingCountry)
{
HandleTimeKeys();
}

UpdateOnScreenInfo(DeltaTime);
}

bool ATGWPlayerController::GetMouseGroundPoint(FVector& OutPoint) const
{
FVector Origin, Direction;
if (!DeprojectMousePositionToWorld(Origin, Direction))
{
return false;
}
const UWorld* World = GetWorld();
const UTGWMapSubsystem* Map = World ? World->GetSubsystem<UTGWMapSubsystem>() : nullptr;
const float PlaneZ = Map ? Map->GetMapZ() : 20.f;

if (Direction.Z > -KINDA_SMALL_NUMBER)
{
return false;
}
const float T = (PlaneZ - Origin.Z) / Direction.Z;
if (T < 0.f)
{
return false;
}
OutPoint = Origin + Direction * T;
return true;
}

void ATGWPlayerController::HandleLeftClick()
{
UWorld* World = GetWorld();
UTGWMapSubsystem* Map = World ? World->GetSubsystem<UTGWMapSubsystem>() : nullptr;
FVector Point;
if (!Map || !GetMouseGroundPoint(Point))
{
return;
}

const FTGWProvince* Province = Map->FindProvinceAt(Point);

if (bSelectingCountry)
{
// Ulke secimi sirasinda haritaya tiklamak o bolgenin sahibini secer
if (Province && CountrySelectWidget.IsValid())
{
CountrySelectWidget->SelectCountry(Province->OwnerId);
}
return;
}

if (Province)
{
Map->SelectProvince(Province->Id);
}
else
{
Map->ClearSelection();
}
}

void ATGWPlayerController::HandleTimeKeys()
{
UWorld* World = GetWorld();
UTGWTimeSubsystem* Time = World ? World->GetSubsystem<UTGWTimeSubsystem>() : nullptr;
if (!Time)
{
return;
}

if (WasInputKeyJustPressed(EKeys::SpaceBar)) { Time->TogglePause(); }
if (WasInputKeyJustPressed(EKeys::Equals) || WasInputKeyJustPressed(EKeys::Add)) { Time->IncreaseSpeed(); }
if (WasInputKeyJustPressed(EKeys::Hyphen) || WasInputKeyJustPressed(EKeys::Subtract)) { Time->DecreaseSpeed(); }
if (WasInputKeyJustPressed(EKeys::One))   { Time->SetSpeed(1); }
if (WasInputKeyJustPressed(EKeys::Two))   { Time->SetSpeed(2); }
if (WasInputKeyJustPressed(EKeys::Three)) { Time->SetSpeed(3); }
if (WasInputKeyJustPressed(EKeys::Four))  { Time->SetSpeed(4); }
if (WasInputKeyJustPressed(EKeys::Five))  { Time->SetSpeed(5); }
}

void ATGWPlayerController::UpdateOnScreenInfo(float DeltaTime)
{
if (!GEngine)
{
return;
}

if (DeltaTime > KINDA_SMALL_NUMBER)
{
SmoothedFps = FMath::Lerp(SmoothedFps, 1.f / DeltaTime, 0.05f);
}
GEngine->AddOnScreenDebugMessage(1, 0.f, FColor::Green, FString::Printf(TEXT("FPS: %.0f"), SmoothedFps));

UWorld* World = GetWorld();
if (!World)
{
return;
}

if (UTGWTimeSubsystem* Time = World->GetSubsystem<UTGWTimeSubsystem>())
{
GEngine->AddOnScreenDebugMessage(2, 0.f, FColor::Yellow, FString::Printf(TEXT("Tarih: %s"), *Time->GetDateString()));
}

UTGWMapSubsystem* Map = World->GetSubsystem<UTGWMapSubsystem>();
if (Map && !bSelectingCountry)
{
FString SelText = TEXT("Secili bolge: yok");
if (const FTGWProvince* P = Map->FindProvince(Map->GetSelectedProvinceId()))
{
const FTGWCountry* OwnerCountry = Map->FindCountry(P->OwnerId);
SelText = FString::Printf(TEXT("Secili bolge: %s | Sahibi: %s"), *P->Name, OwnerCountry ? *OwnerCountry->Name : TEXT("?"));
}
GEngine->AddOnScreenDebugMessage(3, 0.f, FColor::Cyan, SelText);
}

if (UTGWPlayerSubsystem* PlayerSub = World->GetSubsystem<UTGWPlayerSubsystem>())
{
if (PlayerSub->HasPlayerCountry() && Map)
{
if (const FTGWCountry* C = Map->FindCountry(PlayerSub->GetPlayerCountryId()))
{
GEngine->AddOnScreenDebugMessage(4, 0.f, FColor::Orange, FString::Printf(TEXT("Ulkeniz: %s"), *C->Name));
}
}
}
}