#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/TGWMapTypes.h"
#include "TGWMapSubsystem.generated.h"

UCLASS()
class THE_GREAT_WAR_API UTGWMapSubsystem : public UWorldSubsystem
{
GENERATED_BODY()

public:
virtual void Initialize(FSubsystemCollectionBase& Collection) override;

const TArray<FTGWCountry>& GetCountries() const { return Countries; }
const TArray<FTGWProvince>& GetProvinces() const { return Provinces; }
float GetProvinceSize() const { return ProvinceSize; }
float GetMapZ() const { return MapZ; }

const FTGWCountry* FindCountry(FName CountryId) const;
const FTGWProvince* FindProvince(FName ProvinceId) const;
const FTGWProvince* FindProvinceAt(const FVector& WorldPos) const;
int32 CountProvincesOf(FName CountryId) const;
FVector GetCountryCenter(FName CountryId) const;
FColor GetCountryColor(FName CountryId) const;

void SelectProvince(FName ProvinceId) { SelectedProvinceId = ProvinceId; }
void ClearSelection() { SelectedProvinceId = NAME_None; }
FName GetSelectedProvinceId() const { return SelectedProvinceId; }

void SetHighlightedCountry(FName CountryId) { HighlightedCountryId = CountryId; }
FName GetHighlightedCountryId() const { return HighlightedCountryId; }

private:
void BuildTestData();

TArray<FTGWCountry> Countries;
TArray<FTGWProvince> Provinces;
FName SelectedProvinceId;
FName HighlightedCountryId;
float ProvinceSize = 2000.f;
float MapZ = 20.f;
};