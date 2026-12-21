#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TGWCameraPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;

/** Top-down strategy camera: WASD, edge scrolling, mouse wheel zoom, map bounds. */
UCLASS()
class THE_GREAT_WAR_API ATGWCameraPawn : public APawn
{
GENERATED_BODY()

public:
ATGWCameraPawn();

virtual void Tick(float DeltaSeconds) override;
virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
void ZoomIn();
void ZoomOut();
void ApplyZoomStep(float Direction);

UPROPERTY(VisibleAnywhere, Category = "Camera")
TObjectPtr<USceneComponent> Root;

UPROPERTY(VisibleAnywhere, Category = "Camera")
TObjectPtr<USpringArmComponent> SpringArm;

UPROPERTY(VisibleAnywhere, Category = "Camera")
TObjectPtr<UCameraComponent> Camera;

/** Camera pitch in degrees (negative = looking down). */
UPROPERTY(EditAnywhere, Category = "Camera|Settings")
float CameraPitch = -60.f;

/** Movement speed when fully zoomed in. */
UPROPERTY(EditAnywhere, Category = "Camera|Movement")
float MinMoveSpeed = 800.f;

/** Movement speed when fully zoomed out. */
UPROPERTY(EditAnywhere, Category = "Camera|Movement")
float MaxMoveSpeed = 6000.f;

UPROPERTY(EditAnywhere, Category = "Camera|Zoom")
float MinArmLength = 800.f;

UPROPERTY(EditAnywhere, Category = "Camera|Zoom")
float MaxArmLength = 8000.f;

UPROPERTY(EditAnywhere, Category = "Camera|Zoom")
float ZoomStep = 400.f;

UPROPERTY(EditAnywhere, Category = "Camera|Zoom")
float ZoomInterpSpeed = 8.f;

UPROPERTY(EditAnywhere, Category = "Camera|Edge Scrolling")
bool bEdgeScrolling = true;

/** Distance from the screen edge (pixels) that triggers scrolling. */
UPROPERTY(EditAnywhere, Category = "Camera|Edge Scrolling")
float EdgeMargin = 8.f;

UPROPERTY(EditAnywhere, Category = "Camera|Bounds")
FVector2D MapMin = FVector2D(-100000.0, -100000.0);

UPROPERTY(EditAnywhere, Category = "Camera|Bounds")
FVector2D MapMax = FVector2D(100000.0, 100000.0);

private:
float TargetArmLength = 3000.f;
};
