#include "Map/TGWMapSubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
double Cross2(const FVector2D& A, const FVector2D& B, const FVector2D& C)
{
return (B.X - A.X) * (C.Y - A.Y) - (B.Y - A.Y) * (C.X - A.X);
}

bool PointInTriangle(const FVector2D& P, const FVector2D& A, const FVector2D& B, const FVector2D& C)
{
return Cross2(A, B, P) >= 0.0 && Cross2(B, C, P) >= 0.0 && Cross2(C, A, P) >= 0.0;
}

// Ear clipping. Poligon saat yonunun tersi (CCW) olmali.
void Triangulate(const TArray<FVector2D>& Poly, TArray<int32>& OutIdx)
{
const int32 N = Poly.Num();
if (N < 3) { return; }

TArray<int32> V;
for (int32 i = 0; i < N; ++i) { V.Add(i); }

int32 Guard = 0;
while (V.Num() > 3 && Guard++ < 2000)
{
bool bClipped = false;
for (int32 i = 0; i < V.Num(); ++i)
{
const int32 Ia = V[(i + V.Num() - 1) % V.Num()];
const int32 Ib = V[i];
const int32 Ic = V[(i + 1) % V.Num()];
if (Cross2(Poly[Ia], Poly[Ib], Poly[Ic]) <= 0.0) { continue; } // ic bukey degil

bool bEar = true;
for (int32 J : V)
{
if (J == Ia || J == Ib || J == Ic) { continue; }
if (PointInTriangle(Poly[J], Poly[Ia], Poly[Ib], Poly[Ic])) { bEar = false; break; }
}
if (!bEar) { continue; }

OutIdx.Add(Ia); OutIdx.Add(Ib); OutIdx.Add(Ic);
V.RemoveAt(i);
bClipped = true;
break;
}
if (!bClipped) { break; }
}
if (V.Num() == 3)
{
OutIdx.Add(V[0]); OutIdx.Add(V[1]); OutIdx.Add(V[2]);
}
}

bool PointInPolygon(const TArray<FVector2D>& Poly, const FVector2D& P)
{
bool bInside = false;
for (int32 i = 0, j = Poly.Num() - 1; i < Poly.Num(); j = i++)
{
const FVector2D& A = Poly[i];
const FVector2D& B = Poly[j];
if (((A.Y > P.Y) != (B.Y > P.Y)) &&
(P.X < (B.X - A.X) * (P.Y - A.Y) / (B.Y - A.Y) + A.X))
{
bInside = !bInside;
}
}
return bInside;
}
}

void UTGWMapSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
Super::Initialize(Collection);

const FString Path = FPaths::Combine(FPaths::ProjectDir(), TEXT("Data/Scenarios/balkans_1912.json"));
if (!LoadScenario(Path))
{
UE_LOG(LogTemp, Error, TEXT("TGW: Senaryo yuklenemedi: %s"), *LoadError);
}
}

bool UTGWMapSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

bool UTGWMapSubsystem::LoadScenario(const FString& Path)
{
Countries.Reset();
Provinces.Reset();
LoadError.Reset();

FString Text;
if (!FFileHelper::LoadFileToString(Text, *Path))
{
LoadError = FString::Printf(TEXT("Dosya okunamadi: %s"), *Path);
return false;
}

TSharedPtr<FJsonObject> Root;
TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
{
LoadError = TEXT("JSON ayristirilamadi (virgul/parantez hatasi olabilir).");
return false;
}

// Projeksiyon: enlem/boylam -> dunya (X = kuzey, Y = dogu)
double CenterLat = 42.5, CenterLon = 23.5, Scale = 1000.0;
const TSharedPtr<FJsonObject>* ProjObj = nullptr;
if (Root->TryGetObjectField(TEXT("projection"), ProjObj) && ProjObj)
{
(*ProjObj)->TryGetNumberField(TEXT("center_lat"), CenterLat);
(*ProjObj)->TryGetNumberField(TEXT("center_lon"), CenterLon);
(*ProjObj)->TryGetNumberField(TEXT("units_per_degree"), Scale);
}
const double CosLat = FMath::Cos(FMath::DegreesToRadians(CenterLat));

// Ulkeler
const TArray<TSharedPtr<FJsonValue>>* CountryArr = nullptr;
if (Root->TryGetArrayField(TEXT("countries"), CountryArr) && CountryArr)
{
for (const TSharedPtr<FJsonValue>& V : *CountryArr)
{
const TSharedPtr<FJsonObject> O = V.IsValid() ? V->AsObject() : nullptr;
if (!O.IsValid()) { continue; }

FTGWCountry C;
FString S;
double D = 0.0;
bool B = true;
if (O->TryGetStringField(TEXT("id"), S)) { C.Id = FName(*S); }
if (O->TryGetStringField(TEXT("name"), S)) { C.Name = S; }
if (O->TryGetStringField(TEXT("description"), S)) { C.Description = S; }
if (O->TryGetStringField(TEXT("difficulty"), S)) { C.Difficulty = S; }
if (O->TryGetStringField(TEXT("capital"), S)) { C.CapitalProvinceId = FName(*S); }
if (O->TryGetBoolField(TEXT("playable"), B)) { C.bPlayable = B; }
if (O->TryGetNumberField(TEXT("military_ratio"), D)) { C.MilitaryRatio = (float)D; }
if (O->TryGetNumberField(TEXT("admin_ratio"), D)) { C.AdminRatio = (float)D; }
if (O->TryGetNumberField(TEXT("debt_months"), D)) { C.DebtMonths = (float)D; }

const TArray<TSharedPtr<FJsonValue>>* Col = nullptr;
if (O->TryGetArrayField(TEXT("color"), Col) && Col && Col->Num() >= 3)
{
C.Color = FColor((uint8)(*Col)[0]->AsNumber(), (uint8)(*Col)[1]->AsNumber(), (uint8)(*Col)[2]->AsNumber());
}
if (!C.Id.IsNone()) { Countries.Add(C); }
}
}

// Kose noktalari
TMap<FString, FVector2D> Verts;
const TSharedPtr<FJsonObject>* VertObj = nullptr;
if (Root->TryGetObjectField(TEXT("vertices"), VertObj) && VertObj)
{
for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : (*VertObj)->Values)
{
if (!Pair.Value.IsValid()) { continue; }
const TArray<TSharedPtr<FJsonValue>>& A = Pair.Value->AsArray();
if (A.Num() >= 2)
{
const double Lon = A[0]->AsNumber();
const double Lat = A[1]->AsNumber();
Verts.Add(Pair.Key, FVector2D((Lat - CenterLat) * Scale, (Lon - CenterLon) * CosLat * Scale));
}
}
}

// Bolgeler
const TArray<TSharedPtr<FJsonValue>>* ProvArr = nullptr;
if (Root->TryGetArrayField(TEXT("provinces"), ProvArr) && ProvArr)
{
for (const TSharedPtr<FJsonValue>& V : *ProvArr)
{
const TSharedPtr<FJsonObject> O = V.IsValid() ? V->AsObject() : nullptr;
if (!O.IsValid()) { continue; }

FTGWProvince P;
FString S;
double D = 0.0;
if (O->TryGetStringField(TEXT("id"), S)) { P.Id = FName(*S); }
if (O->TryGetStringField(TEXT("name"), S)) { P.Name = S; }
if (O->TryGetStringField(TEXT("owner"), S)) { P.OwnerId = FName(*S); }
if (O->TryGetNumberField(TEXT("population"), D)) { P.PopulationK = (int32)D; }

const TArray<TSharedPtr<FJsonValue>>* PolyArr = nullptr;
bool bOk = O->TryGetArrayField(TEXT("polygon"), PolyArr) && PolyArr && PolyArr->Num() >= 3;
if (bOk)
{
for (const TSharedPtr<FJsonValue>& PV : *PolyArr)
{
const FVector2D* Found = Verts.Find(PV->AsString());
if (!Found)
{
UE_LOG(LogTemp, Error, TEXT("TGW: '%s' bolgesinde bilinmeyen kose: %s"), *P.Id.ToString(), *PV->AsString());
bOk = false;
break;
}
P.Polygon.Add(*Found);
}
}
if (!bOk || P.Id.IsNone()) { continue; }

// Yonu CCW yap
double Area2 = 0.0;
const int32 N = P.Polygon.Num();
for (int32 i = 0; i < N; ++i)
{
const FVector2D& A = P.Polygon[i];
const FVector2D& B = P.Polygon[(i + 1) % N];
Area2 += A.X * B.Y - B.X * A.Y;
}
if (Area2 < 0.0)
{
for (int32 i = 0; i < N / 2; ++i) { P.Polygon.Swap(i, N - 1 - i); }
Area2 = -Area2;
}

// Agirlik merkezi + sinirlar
FVector2D Min(DBL_MAX, DBL_MAX), Max(-DBL_MAX, -DBL_MAX), Avg(0.0, 0.0);
double Cx = 0.0, Cy = 0.0;
for (int32 i = 0; i < N; ++i)
{
const FVector2D& A = P.Polygon[i];
const FVector2D& B = P.Polygon[(i + 1) % N];
const double Cr = A.X * B.Y - B.X * A.Y;
Cx += (A.X + B.X) * Cr;
Cy += (A.Y + B.Y) * Cr;
Min.X = FMath::Min(Min.X, A.X); Min.Y = FMath::Min(Min.Y, A.Y);
Max.X = FMath::Max(Max.X, A.X); Max.Y = FMath::Max(Max.Y, A.Y);
Avg += A;
}
Avg /= (double)N;
FVector2D Centroid = Avg;
if (Area2 > 1e-6)
{
Centroid = FVector2D(Cx / (3.0 * Area2), Cy / (3.0 * Area2));
}
P.Center = FVector(Centroid.X, Centroid.Y, MapZ);
P.BoundsMin = Min;
P.BoundsMax = Max;

Triangulate(P.Polygon, P.Triangles);
Provinces.Add(P);
}
}

if (Countries.Num() == 0 || Provinces.Num() == 0)
{
LoadError = TEXT("Dosyada ulke ya da bolge bulunamadi.");
return false;
}

UE_LOG(LogTemp, Log, TEXT("TGW: %d ulke, %d bolge yuklendi."), Countries.Num(), Provinces.Num());
return true;
}

const FTGWCountry* UTGWMapSubsystem::FindCountry(FName CountryId) const
{
return Countries.FindByPredicate([CountryId](const FTGWCountry& C) { return C.Id == CountryId; });
}

const FTGWProvince* UTGWMapSubsystem::FindProvince(FName ProvinceId) const
{
if (ProvinceId.IsNone()) { return nullptr; }
return Provinces.FindByPredicate([ProvinceId](const FTGWProvince& P) { return P.Id == ProvinceId; });
}

const FTGWProvince* UTGWMapSubsystem::FindProvinceAt(const FVector& WorldPos) const
{
const FVector2D P2(WorldPos.X, WorldPos.Y);
for (const FTGWProvince& P : Provinces)
{
if (P2.X < P.BoundsMin.X || P2.X > P.BoundsMax.X || P2.Y < P.BoundsMin.Y || P2.Y > P.BoundsMax.Y)
{
continue;
}
if (PointInPolygon(P.Polygon, P2))
{
return &P;
}
}
return nullptr;
}

int32 UTGWMapSubsystem::CountProvincesOf(FName CountryId) const
{
int32 Count = 0;
for (const FTGWProvince& P : Provinces)
{
if (P.OwnerId == CountryId) { ++Count; }
}
return Count;
}

FVector UTGWMapSubsystem::GetCountryCenter(FName CountryId) const
{
if (const FTGWCountry* C = FindCountry(CountryId))
{
if (const FTGWProvince* Cap = FindProvince(C->CapitalProvinceId))
{
return Cap->Center;
}
}
FVector Sum = FVector::ZeroVector;
int32 Count = 0;
for (const FTGWProvince& P : Provinces)
{
if (P.OwnerId == CountryId) { Sum += P.Center; ++Count; }
}
return Count > 0 ? Sum / Count : FVector::ZeroVector;
}

FColor UTGWMapSubsystem::GetCountryColor(FName CountryId) const
{
if (const FTGWCountry* C = FindCountry(CountryId)) { return C->Color; }
return FColor(90, 90, 90);
}