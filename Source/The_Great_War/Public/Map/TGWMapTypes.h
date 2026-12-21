#pragma once

#include "CoreMinimal.h"

// Ulke verisi (JSON'dan okunur)
struct FTGWCountry
{
FName Id;
FString Name;
FString Description;
FString Difficulty;
FColor Color = FColor::White;
bool bPlayable = true;
FName CapitalProvinceId;
float MilitaryRatio = 0.35f;
float AdminRatio = 0.30f;
float DebtMonths = 6.f;
};

// Bolge verisi (JSON'dan okunur; poligon dunya koordinatindadir: X = kuzey, Y = dogu)
struct FTGWProvince
{
FName Id;
FString Name;
FName OwnerId;
FVector Center = FVector::ZeroVector;
int32 PopulationK = 0;
TArray<FVector2D> Polygon;
TArray<int32> Triangles;
FVector2D BoundsMin = FVector2D::ZeroVector;
FVector2D BoundsMax = FVector2D::ZeroVector;
};