#pragma once

#include "CoreMinimal.h"

struct FTGWCountry
{
FName Id;
FString Name;
FColor Color = FColor::White;
};

struct FTGWProvince
{
int32 Id = INDEX_NONE;
FString Name;
FName OwnerId;
FVector2D Center = FVector2D::ZeroVector;
};
