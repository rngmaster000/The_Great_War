#include "Camera/TGWCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"

ATGWCameraPawn::ATGWCameraPawn()
{
PrimaryActorTick.bCanEverTick = true;
bUseControllerRotationYaw = false;
bUseControllerRotationPitch = false;
bUseControllerRotationRoll = false;

Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
SetRootComponent(Root);

SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
SpringArm->SetupAttachment(Root);
SpringArm->SetUsingAbsoluteRotation(true);
SpringArm->bDoCollisionTest = false;
SpringArm->bEnableCameraLag = false;
SpringArm->SetRelativeRotation(FRotator(CameraPitch, 0.f, 0.f));
SpringArm->TargetArmLength = TargetArmLength;

Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
}

void ATGWCameraPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
Super::SetupPlayerInputComponent(PlayerInputComponent);

if (PlayerInputComponent)
{
PlayerInputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ATGWCameraPawn::ZoomIn);
PlayerInputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ATGWCameraPawn::ZoomOut);
}
}

void ATGWCameraPawn::ZoomIn()
{
ApplyZoomStep(-1.f);
}

void ATGWCameraPawn::ZoomOut()
{
ApplyZoomStep(1.f);
}

void ATGWCameraPawn::ApplyZoomStep(float Direction)
{
TargetArmLength = FMath::Clamp(TargetArmLength + Direction * ZoomStep, MinArmLength, MaxArmLength);
}

void ATGWCameraPawn::Tick(float DeltaSeconds)
{
Super::Tick(DeltaSeconds);

// Smooth zoom
SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetArmLength, DeltaSeconds, ZoomInterpSpeed);

APlayerController* PC = Cast<APlayerController>(GetController());
if (!PC)
{
return;
}

// Keyboard input (X = forward/back, Y = right/left)
FVector2D MoveInput(0.0, 0.0);
if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up))    { MoveInput.X += 1.0; }
if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down))  { MoveInput.X -= 1.0; }
if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right)) { MoveInput.Y += 1.0; }
if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left))  { MoveInput.Y -= 1.0; }

// Edge scrolling (only while the mouse is inside the game viewport)
if (bEdgeScrolling)
{
float MouseX = 0.f;
float MouseY = 0.f;
int32 ViewX = 0;
int32 ViewY = 0;
PC->GetViewportSize(ViewX, ViewY);

if (ViewX > 0 && ViewY > 0 && PC->GetMousePosition(MouseX, MouseY))
{
const bool bInside = MouseX >= 0.f && MouseY >= 0.f && MouseX <= ViewX && MouseY <= ViewY;
if (bInside)
{
if (MouseX <= EdgeMargin)           { MoveInput.Y -= 1.0; }
if (MouseX >= ViewX - EdgeMargin)   { MoveInput.Y += 1.0; }
if (MouseY <= EdgeMargin)           { MoveInput.X += 1.0; }
if (MouseY >= ViewY - EdgeMargin)   { MoveInput.X -= 1.0; }
}
}
}

if (MoveInput.IsNearlyZero())
{
return;
}

MoveInput = MoveInput.GetSafeNormal();

// Faster movement when zoomed out
const float ZoomAlpha = FMath::GetRangePct(MinArmLength, MaxArmLength, SpringArm->TargetArmLength);
const float Speed = FMath::Lerp(MinMoveSpeed, MaxMoveSpeed, FMath::Clamp(ZoomAlpha, 0.f, 1.f));

FVector NewLocation = GetActorLocation();
NewLocation.X += MoveInput.X * Speed * DeltaSeconds;
NewLocation.Y += MoveInput.Y * Speed * DeltaSeconds;

// Map bounds
NewLocation.X = FMath::Clamp(NewLocation.X, MapMin.X, MapMax.X);
NewLocation.Y = FMath::Clamp(NewLocation.Y, MapMin.Y, MapMax.Y);

SetActorLocation(NewLocation);
}
