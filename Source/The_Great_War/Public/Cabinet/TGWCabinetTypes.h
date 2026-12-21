#pragma once

#include "CoreMinimal.h"

namespace TGWMinistry
{
inline FName Pm()       { return FName(TEXT("pm")); }
inline FName Finance()  { return FName(TEXT("finance")); }
inline FName Interior() { return FName(TEXT("interior")); }
inline FName Trade()    { return FName(TEXT("trade")); }
}

struct FTGWMinisterTrait
{
FName Id;
FString Name;
FString Description;
float SkillBonus = 0.f;
float IncomeBonus = 0.f;
float CorruptionMonthly = 0.f;
float LoyaltyMonthly = 0.f;
};

struct FTGWMinistryDef
{
FName Id;
FString Name;
FString Description;
FString EffectText;
float CorruptionWeight = 1.f;
};

struct FTGWMinister
{
int32 Id = 0;
FString Name;
int32 Age = 50;
FName Ideology;
float Skill = 5.f;
float Loyalty = 50.f;
float Corruption = 20.f;
TArray<FName> Traits;
};

struct FTGWMinistrySlot
{
FName MinistryId;
int32 Incumbent = 0;
TArray<FTGWMinister> Candidates;
bool bAutomated = false;
int32 MonthsSinceChange = 99;

const FTGWMinister* GetIncumbent() const { return Candidates.IsValidIndex(Incumbent) ? &Candidates[Incumbent] : nullptr; }
FTGWMinister* GetIncumbentMutable() { return Candidates.IsValidIndex(Incumbent) ? &Candidates[Incumbent] : nullptr; }
};

enum class ETGWCabinetEffect : uint8
{
None,
Treasury,     // aylik temel gelirin kati kadar hazine
TaxRate,      // vergi orani degisimi (0.01 = 1 puan)
Loyalty,      // gundemin bakaninin sadakati
Corruption,   // gundemin bakaninin yolsuzlugu
AllLoyalty    // tum bakanlarin sadakati
};

struct FTGWCabinetEffect
{
ETGWCabinetEffect Type = ETGWCabinetEffect::None;
double Value = 0.0;
};

struct FTGWAgendaChoice
{
FString Text;
TArray<FTGWCabinetEffect> Effects;
float AiWeight = 1.f;
};

struct FTGWAgenda
{
FName Id;
FName MinistryId;
FString Title;
FString Description;
TArray<FTGWAgendaChoice> Choices;
};

struct FTGWNamePool
{
FString DisplayName;
TArray<FString> First;
TArray<FString> Last;
};

struct FTGWCabinet
{
TArray<FTGWMinistrySlot> Slots;
TArray<FTGWAgenda> Pending;
TArray<FString> Log;                 // en yeni sonda
TMap<FName, int32> AgendaLastMonth;
double LastCorruptionLoss = 0.0;
double LastBonus = 0.0;

FTGWMinistrySlot* FindSlot(FName Id)
{
for (FTGWMinistrySlot& S : Slots) { if (S.MinistryId == Id) { return &S; } }
return nullptr;
}
const FTGWMinistrySlot* FindSlot(FName Id) const
{
for (const FTGWMinistrySlot& S : Slots) { if (S.MinistryId == Id) { return &S; } }
return nullptr;
}
};