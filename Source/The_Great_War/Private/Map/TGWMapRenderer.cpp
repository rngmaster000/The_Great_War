#include "Map/TGWMapRenderer.h"
#include "Map/TGWMapSubsystem.h"
#include "DrawDebugHelpers.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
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

if (!Map->GetLoadError().IsEmpty() && GEngine)
{
GEngine->AddOnScreenDebugMessage(10, 0.f, FColor::Red,
FString::Printf(TEXT("HARITA YUKLENEMEDI: %s"), *Map->GetLoadError()));
return;
}

const float Z = Map->GetMapZ();
const FName SelectedId = Map->GetSelectedProvinceId();
const FName HighlightId = Map->GetHighlightedCountryId();

TArray<FVector> Verts;
TArray<int32> Indices;

for (const FTGWProvince& P : Map->GetProvinces())
{
// Dolgu
Verts.Reset();
Indices.Reset();
for (const FVector2D& V : P.Polygon)
{
Verts.Add(FVector(V.X, V.Y, Z));
}
for (int32 i = 0; i + 2 < P.Triangles.Num(); i += 3)
{
const int32 A = P.Triangles[i], B = P.Triangles[i + 1], C = P.Triangles[i + 2];
Indices.Add(A); Indices.Add(B); Indices.Add(C);
Indices.Add(A); Indices.Add(C); Indices.Add(B); // iki yuz de gorunsun
}
DrawDebugMesh(World, Verts, Indices, Map->GetCountryColor(P.OwnerId), false, -1.f, 0);

// Sinirlar
const bool bHighlight = !HighlightId.IsNone() && P.OwnerId == HighlightId;
const bool bSelected = P.Id == SelectedId;
const int32 N = P.Polygon.Num();
for (int32 i = 0; i < N; ++i)
{
const FVector2D& A = P.Polygon[i];
const FVector2D& B = P.Polygon[(i + 1) % N];
DrawDebugLine(World, FVector(A.X, A.Y, Z + 3.f), FVector(B.X, B.Y, Z + 3.f), FColor(20, 20, 20), false, -1.f, 0, 6.f);
if (bHighlight)
{
DrawDebugLine(World, FVector(A.X, A.Y, Z + 6.f), FVector(B.X, B.Y, Z + 6.f), FColor::Yellow, false, -1.f, 0, 18.f);
}
if (bSelected)
{
DrawDebugLine(World, FVector(A.X, A.Y, Z + 10.f), FVector(B.X, B.Y, Z + 10.f), FColor::White, false, -1.f, 0, 28.f);
}
}

DrawDebugString(World, FVector(P.Center.X, P.Center.Y, Z + 40.f), P.Name, nullptr, FColor::White, -1.f, true, 1.0f);
}
}