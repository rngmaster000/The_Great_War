#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TGWMapRenderer.generated.h"

/** Draws all provinces with a single Actor (prototype: debug draw, real meshes later). */
UCLASS()
class THE_GREAT_WAR_API ATGWMapRenderer : public AActor
{
GENERATED_BODY()

public:
ATGWMapRenderer();
virtual void Tick(float DeltaSeconds) override;
};
