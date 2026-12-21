#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/TGWMapTypes.h"
#include "TGWMapSubsystem.generated.h"

UCLASS()
class THE_GREAT_WAR_API UTGWMapSubsystem : public UWorldSubsystem
{
GENERATED_BODY()

public:
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

const TArray<FTGWCountry>& GetCountries() const { return Countries; }
const TArray<FTGWProvince>& GetProvinces() const { return Provinces; }
float GetMapZ() const { return MapZ; }
const FString& GetLoadError() const { return LoadError; }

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
bool LoadScenario(const FString& Path);

TArray<FTGWCountry> Countries;
TArray<FTGWProvince> Provinces;
FName SelectedProvinceId;
FName HighlightedCountryId;
FString LoadError;
float MapZ = 20.f;
};