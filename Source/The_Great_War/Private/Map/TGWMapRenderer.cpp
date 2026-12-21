#include "Map/TGWMapRenderer.h"

#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Map/TGWMapSubsystem.h"

ATGWMapRenderer::ATGWMapRenderer()
{
PrimaryActorTick.bCanEverTick = true;
SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ATGWMapRenderer::Tick(float DeltaSeconds)
{
Super::Tick(DeltaSeconds);

UWorld* World = GetWorld();
const UTGWMapSubsystem* Map = World ? World->GetSubsystem<UTGWMapSubsystem>() : nullptr;
if (!Map)
{
return;
}

const float Half = Map->GetProvinceHalfSize();
const int32 Selected = Map->GetSelectedProvinceId();

for (const FTGWProvince& P : Map->GetProvinces())
{
const FTGWCountry* Country = Map->FindCountry(P.OwnerId);
const FColor Fill = Country ? Country->Color : FColor(80, 80, 80);
const bool bSelected = (P.Id == Selected);

const FVector Center(P.Center.X, P.Center.Y, 20.0);
DrawDebugSolidBox(World, Center, FVector(Half - 10.f, Half - 10.f, 5.f), Fill, false, -1.f, 0);
DrawDebugBox(World, Center + FVector(0.0, 0.0, 6.0), FVector(Half, Half, 5.f),
bSelected ? FColor::White : FColor::Black, false, -1.f, 0, bSelected ? 50.f : 15.f);
}
}
