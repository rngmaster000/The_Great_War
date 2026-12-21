#include "Camera/TGWCameraPawn.h"
#include "Components/SceneComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"

ATGWCameraPawn::ATGWCameraPawn()
{
PrimaryActorTick.bCanEverTick = false;

bUseControllerRotationPitch = false;
bUseControllerRotationYaw = false;
bUseControllerRotationRoll = false;

Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
RootComponent = Root;

SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
SpringArm->SetupAttachment(Root);
SpringArm->SetRelativeRotation(FRotator(CameraPitch, 0.f, 0.f));
SpringArm->TargetArmLength = ArmLength;
SpringArm->bDoCollisionTest = false;
SpringArm->bUsePawnControlRotation = false;
SpringArm->bInheritPitch = false;
SpringArm->bInheritYaw = false;
SpringArm->bInheritRoll = false;
SpringArm->bEnableCameraLag = false;

CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
CameraComp->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
CameraComp->bUsePawnControlRotation = false;
CameraComp->FieldOfView = 90.f;
}

void ATGWCameraPawn::BeginPlay()
{
Super::BeginPlay();
SetActorLocation(FVector(0.f, 0.f, PlaneZ));
}

void ATGWCameraPawn::ApplyLocation(FVector NewLocation)
{
NewLocation.X = FMath::Clamp(NewLocation.X, -LimitX, LimitX);
NewLocation.Y = FMath::Clamp(NewLocation.Y, -LimitY, LimitY);
NewLocation.Z = PlaneZ;
SetActorLocation(NewLocation);
}

void ATGWCameraPawn::MoveInput(const FVector2D& Dir, float DeltaSeconds)
{
const float Speed = ArmLength * 1.2f; // yakinken yavas, uzaktayken hizli
FVector Loc = GetActorLocation();
Loc.X += Dir.X * Speed * DeltaSeconds;
Loc.Y += Dir.Y * Speed * DeltaSeconds;
ApplyLocation(Loc);
}

bool ATGWCameraPawn::ScreenToGround(const FVector2D& ScreenPos, const FVector2D& ViewSize, FVector& OutPoint) const
{
if (ViewSize.X <= 1.0 || ViewSize.Y <= 1.0)
{
return false;
}

const float Fov = CameraComp ? CameraComp->FieldOfView : 90.f;
const float TanHalf = FMath::Tan(FMath::DegreesToRadians(Fov * 0.5f));
const float Nx = float(ScreenPos.X / ViewSize.X) * 2.f - 1.f;
const float Ny = 1.f - float(ScreenPos.Y / ViewSize.Y) * 2.f;
const float Aspect = float(ViewSize.X / ViewSize.Y);

// Yatay FOV: sag = Nx * tan, yukari = Ny * tan / aspect
const FVector LocalDir(1.f, Nx * TanHalf, Ny * TanHalf / Aspect);
const FRotator Rot(CameraPitch, 0.f, 0.f);
const FVector Dir = Rot.RotateVector(LocalDir).GetSafeNormal();
const FVector Origin = GetActorLocation() - Rot.Vector() * ArmLength;

if (Dir.Z > -KINDA_SMALL_NUMBER)
{
return false;
}
const float T = (PlaneZ - Origin.Z) / Dir.Z;
OutPoint = Origin + Dir * T;
return true;
}

void ATGWCameraPawn::DragPan(const FVector& GrabPoint, const FVector2D& ScreenPos, const FVector2D& ViewSize)
{
FVector Current;
if (!ScreenToGround(ScreenPos, ViewSize, Current))
{
return;
}
FVector Loc = GetActorLocation();
Loc.X += GrabPoint.X - Current.X;
Loc.Y += GrabPoint.Y - Current.Y;
ApplyLocation(Loc);
}

void ATGWCameraPawn::ZoomAtScreen(float Notches, const FVector2D& ScreenPos, const FVector2D& ViewSize)
{
FVector G0;
const bool bHit = ScreenToGround(ScreenPos, ViewSize, G0);

const float OldArm = ArmLength;
const float NewArm = FMath::Clamp(OldArm * FMath::Pow(ZoomFactor, Notches), MinArm, MaxArm);
if (FMath::IsNearlyEqual(OldArm, NewArm))
{
return;
}

const float R = NewArm / OldArm;
ArmLength = NewArm;
SpringArm->TargetArmLength = NewArm;

FVector Loc = GetActorLocation();
if (bHit)
{
// Imlecin altindaki nokta ekranda sabit kalsin
Loc.X = G0.X + (Loc.X - G0.X) * R;
Loc.Y = G0.Y + (Loc.Y - G0.Y) * R;
}
ApplyLocation(Loc);
}