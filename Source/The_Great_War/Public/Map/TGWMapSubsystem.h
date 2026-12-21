#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/TGWMapTypes.h"
#include "TGWMapSubsystem.generated.h"

/** Central storage for countries and provinces. Provinces are plain data, not Actors. */
UCLASS()
class THE_GREAT_WAR_API UTGWMapSubsystem : public UWorldSubsystem
{
GENERATED_BODY()

public:
virtual void Initialize(FSubsystemCollectionBase& Collection) override;

const TArray<FTGWProvince>& GetProvinces() const { return Provinces; }
const FTGWProvince* GetProvince(int32 Id) const;
const FTGWCountry* FindCountry(FName Id) const;

/** Returns province index at world X/Y, or INDEX_NONE. */
int32 FindProvinceAt(const FVector2D& WorldXY) const;

void SelectProvince(int32 Id) { SelectedProvinceId = Id; }
int32 GetSelectedProvinceId() const { return SelectedProvinceId; }
float GetProvinceHalfSize() const { return ProvinceSize * 0.5f; }

protected:
virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
void AddCountry(const TCHAR* Id, const TCHAR* Name, FColor Color);

TMap<FName, FTGWCountry> Countries;
TArray<FTGWProvince> Provinces;

static constexpr int32 Columns = 6;
static constexpr int32 Rows = 4;
float ProvinceSize = 2000.f;
int32 SelectedProvinceId = INDEX_NONE;
};
