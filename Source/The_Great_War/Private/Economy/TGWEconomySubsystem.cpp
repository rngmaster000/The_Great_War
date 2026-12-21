#include "Economy/TGWEconomySubsystem.h"
#include "Map/TGWMapSubsystem.h"
#include "Time/TGWTimeSubsystem.h"
#include "Engine/World.h"

namespace
{
constexpr double TaxPerThousandPeople = 0.05; // %30 vergide, 1000 kisi basina aylik gelir
constexpr double ReferenceTaxRate = 0.30;
constexpr double MonthlyInterestRate = 0.004;
constexpr float MinTax = 0.10f;
constexpr float MaxTax = 0.50f;
}

bool UTGWEconomySubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTGWEconomySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
Super::Initialize(Collection);
Collection.InitializeDependency<UTGWMapSubsystem>();
Collection.InitializeDependency<UTGWTimeSubsystem>();

BuildInitialData();

if (UWorld* World = GetWorld())
{
if (UTGWTimeSubsystem* Time = World->GetSubsystem<UTGWTimeSubsystem>())
{
MonthHandle = Time->OnMonthPassed.AddUObject(this, &UTGWEconomySubsystem::HandleMonthPassed);
}
}
}

void UTGWEconomySubsystem::Deinitialize()
{
if (MonthHandle.IsValid())
{
if (UWorld* World = GetWorld())
{
if (UTGWTimeSubsystem* Time = World->GetSubsystem<UTGWTimeSubsystem>())
{
Time->OnMonthPassed.Remove(MonthHandle);
}
}
MonthHandle.Reset();
}
Super::Deinitialize();
}

void UTGWEconomySubsystem::BuildInitialData()
{
CountryEcon.Reset();

UWorld* World = GetWorld();
const UTGWMapSubsystem* Map = World ? World->GetSubsystem<UTGWMapSubsystem>() : nullptr;
if (!Map)
{
return;
}

for (const FTGWCountry& C : Map->GetCountries())
{
CountryEcon.Add(C.Id, FTGWCountryEconomy());
}

Recalculate();

for (TPair<FName, FTGWCountryEconomy>& Pair : CountryEcon)
{
const FTGWCountry* C = Map->FindCountry(Pair.Key);
Pair.Value.Treasury = Pair.Value.MonthlyIncome * 6.0;                       // 6 aylik gelir
Pair.Value.Debt = Pair.Value.BaseIncome * (C ? C->DebtMonths : 6.f);       // borc (aylik gelir cinsinden)
}

Recalculate();
}

void UTGWEconomySubsystem::Recalculate()
{
UWorld* World = GetWorld();
const UTGWMapSubsystem* Map = World ? World->GetSubsystem<UTGWMapSubsystem>() : nullptr;
if (!Map)
{
return;
}

for (TPair<FName, FTGWCountryEconomy>& Pair : CountryEcon)
{
Pair.Value.BaseIncome = 0.0;
Pair.Value.PopulationK = 0;
}

for (const FTGWProvince& P : Map->GetProvinces())
{
if (FTGWCountryEconomy* CE = CountryEcon.Find(P.OwnerId))
{
CE->BaseIncome += P.PopulationK * TaxPerThousandPeople;
CE->PopulationK += P.PopulationK;
}
}

for (TPair<FName, FTGWCountryEconomy>& Pair : CountryEcon)
{
FTGWCountryEconomy& E = Pair.Value;
const FTGWCountry* C = Map->FindCountry(Pair.Key);
const double Mil = C ? C->MilitaryRatio : 0.35;
const double Adm = C ? C->AdminRatio : 0.30;

E.MonthlyIncome = E.BaseIncome * (E.TaxRate / ReferenceTaxRate);
E.MilitaryExpense = E.BaseIncome * Mil;
E.AdminExpense = E.BaseIncome * Adm;
E.InterestExpense = E.Debt * MonthlyInterestRate;
}
}

double UTGWEconomySubsystem::GetProvinceMonthlyTax(const FTGWProvince& Province) const
{
const FTGWCountryEconomy* E = CountryEcon.Find(Province.OwnerId);
const double Rate = E ? E->TaxRate : ReferenceTaxRate;
return Province.PopulationK * TaxPerThousandPeople * (Rate / ReferenceTaxRate);
}

void UTGWEconomySubsystem::AdjustTaxRate(FName CountryId, float Delta)
{
if (FTGWCountryEconomy* E = CountryEcon.Find(CountryId))
{
E->TaxRate = FMath::Clamp(E->TaxRate + Delta, MinTax, MaxTax);
Recalculate();
OnEconomyUpdated.Broadcast();
}
}

void UTGWEconomySubsystem::SetAutomated(FName CountryId, bool bAutomated)
{
if (FTGWCountryEconomy* E = CountryEcon.Find(CountryId))
{
E->bAutomated = bAutomated;
OnEconomyUpdated.Broadcast();
}
}

void UTGWEconomySubsystem::HandleMonthPassed(const FDateTime& Date)
{
Recalculate();

// Ekonomi Bakanligi (otomasyon): vergiyi 1 puan ayarlar
for (TPair<FName, FTGWCountryEconomy>& Pair : CountryEcon)
{
FTGWCountryEconomy& E = Pair.Value;
if (!E.bAutomated) { continue; }

const double Net = E.GetNet();
if (Net < 0.0)
{
E.TaxRate = FMath::Min(E.TaxRate + 0.01f, MaxTax);
}
else if (Net > E.MonthlyIncome * 0.10)
{
E.TaxRate = FMath::Max(E.TaxRate - 0.01f, MinTax);
}
}
Recalculate();

// Ay sonu: net hazineye eklenir, hazine biterse borclanilir
for (TPair<FName, FTGWCountryEconomy>& Pair : CountryEcon)
{
FTGWCountryEconomy& E = Pair.Value;
E.Treasury += E.GetNet();
if (E.Treasury < 0.0)
{
E.Debt += -E.Treasury;
E.Treasury = 0.0;
}
}
Recalculate();

OnEconomyUpdated.Broadcast();
}