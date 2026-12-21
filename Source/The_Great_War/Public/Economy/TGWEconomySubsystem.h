#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/TGWMapTypes.h"
#include "TGWEconomySubsystem.generated.h"

// Ulke ekonomisi (para birimi gecici: "bin altin")
struct FTGWCountryEconomy
{
double Treasury = 0.0;
double Debt = 0.0;
float TaxRate = 0.30f;       // 0.10 - 0.50
bool bAutomated = true;      // Ekonomi Bakanligina devredildi mi
int32 PopulationK = 0;

double BaseIncome = 0.0;     // referans vergi oraninda (%30) gelir
double MonthlyIncome = 0.0;  // gercek vergi gelirleri
double MilitaryExpense = 0.0;
double AdminExpense = 0.0;
double InterestExpense = 0.0;

double GetExpense() const { return MilitaryExpense + AdminExpense + InterestExpense; }
double GetNet() const { return MonthlyIncome - GetExpense(); }
};

DECLARE_MULTICAST_DELEGATE(FTGWOnEconomyUpdated);

// Ekonomi cekirdegi. Her karede degil, sadece "ay basi" olayinda (ve oyuncu butceyi degistirince) hesap yapar.
UCLASS()
class THE_GREAT_WAR_API UTGWEconomySubsystem : public UWorldSubsystem
{
GENERATED_BODY()

public:
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
virtual void Deinitialize() override;
virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

const FTGWCountryEconomy* GetCountryEconomy(FName CountryId) const { return CountryEcon.Find(CountryId); }
double GetProvinceMonthlyTax(const FTGWProvince& Province) const;

void AdjustTaxRate(FName CountryId, float Delta);
void SetAutomated(FName CountryId, bool bAutomated);

// Kabine sistemi icin: hazineye dogrudan ekleme/cikarma (TGW_CAB_ECON)
void AddTreasury(FName CountryId, double Amount)
{
if (FTGWCountryEconomy* E = CountryEcon.Find(CountryId))
{
E->Treasury += Amount;
OnEconomyUpdated.Broadcast();
}
}

// TGW_V010_ECON
void AddDebt(FName CountryId, double Amount)
{
if (FTGWCountryEconomy* E = CountryEcon.Find(CountryId))
{
E->Debt = FMath::Max(0.0, E->Debt + Amount);
Recalculate();
}
}

FTGWOnEconomyUpdated OnEconomyUpdated;

private:
void BuildInitialData();
void Recalculate();
void HandleMonthPassed(const FDateTime& Date);

TMap<FName, FTGWCountryEconomy> CountryEcon;
FDelegateHandle MonthHandle;
};