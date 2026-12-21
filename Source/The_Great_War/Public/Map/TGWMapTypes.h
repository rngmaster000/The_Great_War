#pragma once

#include "CoreMinimal.h"

// Ulke verisi (simdilik kodda; ileride JSON'dan okunacak)
struct FTGWCountry
{
FName Id;
FString Name;
FString Description;
FString Difficulty;
FColor Color = FColor::White;
};

// Bolge verisi (simdilik kutu seklinde test bolgeleri)
struct FTGWProvince
{
FName Id;
FString Name;
FName OwnerId;
FVector Center = FVector::ZeroVector;
};