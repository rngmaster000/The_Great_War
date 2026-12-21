#include "Map/TGWMapRenderer.h"
#include "Map/TGWMapSubsystem.h"
#include "DrawDebugHelpers.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

ATGWMapRenderer::ATGWMapRenderer()
{
PrimaryActorTick.bCanEverTick = true;
RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ATGWMapRenderer::Tick(float DeltaSeconds)
{
Super::Tick(DeltaSeconds);

UWorld* World = GetWorld();
UTGWMapSubsystem* Map = World ? World->GetSubsystem<UTGWMapSubsystem>() : nullptr;
if (!Map)
{
return;
}

const float Half = Map->GetProvinceSize() * 0.5f - 15.f;
const FVector Extent(Half, Half, 2.f);
const FName SelectedId = Map->GetSelectedProvinceId();
const FName HighlightId = Map->GetHighlightedCountryId();

for (const FTGWProvince& P : Map->GetProvinces())
{
const FVector C(P.Center.X, P.Center.Y, Map->GetMapZ());

DrawDebugSolidBox(World, C, Extent, Map->GetCountryColor(P.OwnerId));

if (!HighlightId.IsNone() && P.OwnerId == HighlightId)
{
DrawDebugBox(World, C + FVector(0.f, 0.f, 6.f), Extent, FColor::Yellow, false, -1.f, 0, 40.f);
}

if (P.Id == SelectedId)
{
DrawDebugBox(World, C + FVector(0.f, 0.f, 12.f), Extent, FColor::White, false, -1.f, 0, 60.f);
}

DrawDebugString(World, C + FVector(0.f, 0.f, 40.f), P.Name, nullptr, FColor::White, -1.f, true, 1.2f);
}
}