#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TGWMapRenderer.generated.h"

// Gecici: bolgeleri debug kutulariyla cizer. Ileride gercek mesh/shader haritasi gelecek.
UCLASS()
class THE_GREAT_WAR_API ATGWMapRenderer : public AActor
{
GENERATED_BODY()

public:
ATGWMapRenderer();
virtual void Tick(float DeltaSeconds) override;
};