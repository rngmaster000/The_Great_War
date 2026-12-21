#include "Core/TGWPlayerController.h"
#include "Core/TGWPlayerSubsystem.h"
#include "Map/TGWMapSubsystem.h"
#include "Economy/TGWEconomySubsystem.h"
#include "Time/TGWTimeSubsystem.h"
#include "Cabinet/TGWCabinetSubsystem.h"
#include "Events/TGWEventSubsystem.h" // TGW_CAB_C1
#include "Camera/TGWCameraPawn.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"

namespace
{
constexpr float DragThresholdPixels = 6.f;
constexpr float EdgeScrollMargin = 8.f;
}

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
HideHud();
DestroyCabinet();
DestroyDecisions();   // TGW_V010_C2
DestroyEventPopup(); // TGW_CAB_C2
Super::EndPlay(EndPlayReason);
}

void ATGWPlayerController::SetupInputComponent()
{
Super::SetupInputComponent();

if (InputComponent)
{
InputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ATGWPlayerController::OnWheelUp);
InputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ATGWPlayerController::OnWheelDown);
}
}

ATGWCameraPawn* ATGWPlayerController::GetCameraPawn() const
{
return Cast<ATGWCameraPawn>(GetPawn());
}

bool ATGWPlayerController::GetViewSize(FVector2D& OutSize) const
{
int32 W = 0, H = 0;
GetViewportSize(W, H);
if (W <= 0 || H <= 0)
{
return false;
}
OutSize = FVector2D(W, H);
return true;
}

// ---------------- Arayuz ----------------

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

void ATGWPlayerController::ShowHud()
{
if (HudWidget.IsValid() || !GEngine || !GEngine->GameViewport)
{
return;
}

HudWidget = SNew(STGWGameHud)
.World(TWeakObjectPtr<UWorld>(GetWorld()))
.OnOpenCabinet(FSimpleDelegate::CreateUObject(this, &ATGWPlayerController::ToggleCabinet))      // TGW_V010_C3
.OnOpenDecisions(FSimpleDelegate::CreateUObject(this, &ATGWPlayerController::ToggleDecisions));

GEngine->GameViewport->AddViewportWidgetContent(HudWidget.ToSharedRef(), 5);
}

void ATGWPlayerController::HideHud()
{
if (HudWidget.IsValid() && GEngine && GEngine->GameViewport)
{
GEngine->GameViewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
}
HudWidget.Reset();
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

// Kamerayi ulkenin baskentine tasi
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
if (UTGWEconomySubsystem* Econ = World->GetSubsystem<UTGWEconomySubsystem>())
{
Econ->SetAutomated(CountryId, false); // oyuncu butceyi kendi yonetir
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
ShowHud();
}

HandleMouse();
HandleCameraKeys(DeltaTime);

if (!bSelectingCountry)
{
HandleTimeKeys();
}

if (DeltaTime > KINDA_SMALL_NUMBER)
{
SmoothedFps = FMath::Lerp(SmoothedFps, 1.f / DeltaTime, 0.05f);
}
if (HudWidget.IsValid())
{
HudWidget->SetFps(SmoothedFps);
}
}

// ---------------- Fare: tikla / surukle ----------------

void ATGWPlayerController::HandleMouse()
{
ATGWCameraPawn* Cam = GetCameraPawn();

FVector2D View = FVector2D::ZeroVector;
float Mx = 0.f, My = 0.f;
const bool bHaveMouse = GetMousePosition(Mx, My) && GetViewSize(View);
const FVector2D Mouse(Mx, My);

const bool bLeft = IsInputKeyDown(EKeys::LeftMouseButton);
const bool bMid = IsInputKeyDown(EKeys::MiddleMouseButton);
const bool bLeftPressed = bLeft && !bLeftWasDown;
const bool bMidPressed = bMid && !bMidWasDown;
const bool bLeftReleased = !bLeft && bLeftWasDown;

if ((bLeftPressed || bMidPressed) && bHaveMouse)
{
PressPos = Mouse;
bDragging = false;
bHaveGrab = Cam && Cam->ScreenToGround(Mouse, View, GrabPoint);
}

if ((bLeft || bMid) && bHaveGrab && bHaveMouse && Cam)
{
if (!bDragging && (bMid || FVector2D::Distance(Mouse, PressPos) > DragThresholdPixels))
{
bDragging = true;
}
if (bDragging)
{
Cam->DragPan(GrabPoint, Mouse, View);
}
}

if (bLeftReleased && !bDragging)
{
HandleLeftClick();
}

if (!bLeft && !bMid)
{
bDragging = false;
bHaveGrab = false;
}

bLeftWasDown = bLeft;
bMidWasDown = bMid;

if (WasInputKeyJustPressed(EKeys::RightMouseButton))
{
HandleRightClick();
}
}

void ATGWPlayerController::OnWheelUp()   { HandleWheel(1.f); }
void ATGWPlayerController::OnWheelDown() { HandleWheel(-1.f); }

void ATGWPlayerController::HandleWheel(float Notches)
{
ATGWCameraPawn* Cam = GetCameraPawn();
FVector2D View = FVector2D::ZeroVector;
if (!Cam || !GetViewSize(View))
{
return;
}

float Mx = 0.f, My = 0.f;
FVector2D Mouse = View * 0.5;
if (GetMousePosition(Mx, My))
{
Mouse = FVector2D(Mx, My);
}
Cam->ZoomAtScreen(Notches, Mouse, View);
}

// ---------------- Klavye / ekran kenari kamera ----------------

void ATGWPlayerController::HandleCameraKeys(float DeltaTime)
{
ATGWCameraPawn* Cam = GetCameraPawn();
if (!Cam)
{
return;
}

FVector2D Dir = FVector2D::ZeroVector; // X = kuzey/guney, Y = dogu/bati

if (IsInputKeyDown(EKeys::Up))    { Dir.X += 1.0; }
if (IsInputKeyDown(EKeys::Down))  { Dir.X -= 1.0; }
if (IsInputKeyDown(EKeys::Right)) { Dir.Y += 1.0; }
if (IsInputKeyDown(EKeys::Left))  { Dir.Y -= 1.0; }

// Ekran kenari (surukleme sirasinda kapali)
FVector2D View = FVector2D::ZeroVector;
float Mx = 0.f, My = 0.f;
const bool bMouseBusy = bLeftWasDown || bMidWasDown;
if (!bMouseBusy && GetViewSize(View) && GetMousePosition(Mx, My))
{
const bool bInside = Mx >= 0.f && My >= 0.f && Mx <= View.X && My <= View.Y;
if (bInside)
{
if (Mx < EdgeScrollMargin)          { Dir.Y -= 1.0; }
if (Mx > View.X - EdgeScrollMargin) { Dir.Y += 1.0; }
if (My < EdgeScrollMargin)          { Dir.X += 1.0; }
if (My > View.Y - EdgeScrollMargin) { Dir.X -= 1.0; }
}
}

if (!Dir.IsNearlyZero())
{
Cam->MoveInput(Dir.GetSafeNormal(), DeltaTime);
}
}

// ---------------- Secim ----------------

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
// Ulke secimi sirasinda haritaya tiklamak o bolgenin sahibini secer (sadece oynanabilir ulkeler)
if (Province && CountrySelectWidget.IsValid())
{
const FTGWCountry* C = Map->FindCountry(Province->OwnerId);
if (C && C->bPlayable)
{
CountrySelectWidget->SelectCountry(Province->OwnerId);
}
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

void ATGWPlayerController::HandleRightClick()
{
if (bSelectingCountry)
{
return;
}
if (UWorld* World = GetWorld())
{
if (UTGWMapSubsystem* Map = World->GetSubsystem<UTGWMapSubsystem>())
{
Map->ClearSelection();
}
}
}

// ---------------- Zaman / kisayol tuslari ----------------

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

if (WasInputKeyJustPressed(EKeys::C)) { ToggleCabinet(); }
if (WasInputKeyJustPressed(EKeys::K)) { ToggleDecisions(); }   // TGW_V010_C4
UpdateEventPopup(); // TGW_CAB_C3
if (UTGWCabinetSubsystem* CabSub = World->GetSubsystem<UTGWCabinetSubsystem>())
{
if (CabSub->ConsumeMeetingFlag()) { OpenCabinet(); }
}
if (WasInputKeyJustPressed(EKeys::B) && HudWidget.IsValid())
{
HudWidget->ToggleBudget();
}
}

// ---------------- Kabine penceresi (TGW_CAB_FUNCS) ----------------
void ATGWPlayerController::OpenCabinet()
{
if (!CabinetWidget.IsValid())
{
if (!GEngine || !GEngine->GameViewport)
{
return;
}
CabinetWidget = SNew(STGWCabinetWindow)
.World(TWeakObjectPtr<UWorld>(GetWorld()));
GEngine->GameViewport->AddViewportWidgetContent(CabinetWidget.ToSharedRef(), 8);
}
CabinetWidget->Open();
}

void ATGWPlayerController::ToggleCabinet()
{
if (CabinetWidget.IsValid() && CabinetWidget->IsOpen())
{
CabinetWidget->Close();
}
else
{
OpenCabinet();
}
}

void ATGWPlayerController::DestroyCabinet()
{
if (CabinetWidget.IsValid() && GEngine && GEngine->GameViewport)
{
GEngine->GameViewport->RemoveViewportWidgetContent(CabinetWidget.ToSharedRef());
}
CabinetWidget.Reset();
}
// ---------------- v0.1.0: Kararlar penceresi ve olay penceresi (TGW_V010_FUNCS) ----------------
void ATGWPlayerController::OpenDecisions()
{
if (!DecisionWidget.IsValid())
{
if (!GEngine || !GEngine->GameViewport) { return; }
DecisionWidget = SNew(STGWDecisionWindow)
.World(TWeakObjectPtr<UWorld>(GetWorld()));
GEngine->GameViewport->AddViewportWidgetContent(DecisionWidget.ToSharedRef(), 9);
}
DecisionWidget->Open();
}

void ATGWPlayerController::ToggleDecisions()
{
if (DecisionWidget.IsValid() && DecisionWidget->IsOpen()) { DecisionWidget->Close(); }
else { OpenDecisions(); }
}

void ATGWPlayerController::DestroyDecisions()
{
if (DecisionWidget.IsValid() && GEngine && GEngine->GameViewport)
{
GEngine->GameViewport->RemoveViewportWidgetContent(DecisionWidget.ToSharedRef());
}
DecisionWidget.Reset();
}

void ATGWPlayerController::UpdateEventPopup()
{
UWorld* World = GetWorld();
UTGWEventSubsystem* Ev = World ? World->GetSubsystem<UTGWEventSubsystem>() : nullptr;
if (!Ev || !GEngine || !GEngine->GameViewport) { return; }
if (Ev->HasPendingForPlayer())
{
if (UTGWTimeSubsystem* Time = World->GetSubsystem<UTGWTimeSubsystem>()) { Time->SetPaused(true); }
if (!EventWidget.IsValid())
{
EventWidget = SNew(STGWEventPopup)
.World(TWeakObjectPtr<UWorld>(World));
GEngine->GameViewport->AddViewportWidgetContent(EventWidget.ToSharedRef(), 12);
}
}
else if (EventWidget.IsValid())
{
DestroyEventPopup();
}
}

void ATGWPlayerController::DestroyEventPopup()
{
if (EventWidget.IsValid() && GEngine && GEngine->GameViewport)
{
GEngine->GameViewport->RemoveViewportWidgetContent(EventWidget.ToSharedRef());
}
EventWidget.Reset();
}