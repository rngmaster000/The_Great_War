#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TGWCameraPawn.generated.h"

class USceneComponent;
class USpringArmComponent;
class UCameraComponent;

// Strateji kamerasi. Girdiyi PlayerController verir; pawn sadece hareket/zoom matematigini yapar.
UCLASS()
class THE_GREAT_WAR_API ATGWCameraPawn : public APawn
{
GENERATED_BODY()

public:
ATGWCameraPawn();

virtual void BeginPlay() override;

// Klavye / ekran kenari hareketi. Dir.X = kuzey(+)/guney(-), Dir.Y = dogu(+)/bati(-)
void MoveInput(const FVector2D& Dir, float DeltaSeconds);

// Ekran noktasinin harita zemini ustundeki dunya konumu
bool ScreenToGround(const FVector2D& ScreenPos, const FVector2D& ViewSize, FVector& OutPoint) const;

// Haritayi "tutup" surukle: GrabPoint imlecin altinda kalir
void DragPan(const FVector& GrabPoint, const FVector2D& ScreenPos, const FVector2D& ViewSize);

// Imlecin oldugu noktaya dogru yaklas (Notches > 0) / uzaklas (Notches < 0)
void ZoomAtScreen(float Notches, const FVector2D& ScreenPos, const FVector2D& ViewSize);

float GetArmLength() const { return ArmLength; }

private:
void ApplyLocation(FVector NewLocation);

UPROPERTY(VisibleAnywhere)
TObjectPtr<USceneComponent> Root;

UPROPERTY(VisibleAnywhere)
TObjectPtr<USpringArmComponent> SpringArm;

UPROPERTY(VisibleAnywhere)
TObjectPtr<UCameraComponent> CameraComp;

float CameraPitch = -60.f;
float ArmLength = 9000.f;
float MinArm = 600.f;
float MaxArm = 12000.f;
float ZoomFactor = 0.85f;   // her tekerlek tiki icin carpan
float PlaneZ = 20.f;        // harita zemini
float LimitX = 6500.f;      // kuzey-guney sinir
float LimitY = 6500.f;      // dogu-bati sinir
};