#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "Cabinet/TGWCabinetTypes.h"
#include "TGWCabinetSubsystem.generated.h"

// Kabine: bakanlar, adaylar, aylik toplanti, bakanlik otomasyonu.
UCLASS()
class THE_GREAT_WAR_API UTGWCabinetSubsystem : public UWorldSubsystem
{
GENERATED_BODY()

public:
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
virtual void Deinitialize() override;
virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

// Sorgular
const FTGWCabinet* GetCabinet(FName CountryId) const { return Cabinets.Find(CountryId); }
const TArray<FTGWMinistryDef>& GetMinistries() const { return Ministries; }
const FTGWMinistryDef* FindMinistry(FName Id) const;
const FTGWMinisterTrait* FindTrait(FName Id) const { return Traits.Find(Id); }
FString GetCountryDisplayName(FName CountryId) const;
const FString& GetLoadError() const { return LoadError; }
int32 GetRevision() const { return Revision; }
float GetEffectiveSkill(const FTGWMinister& Minister) const;
float GetCohesion(FName CountryId) const;
FString DescribeTraits(const FTGWMinister& Minister, bool bDetailed) const;
FString DescribeChoice(FName CountryId, const FTGWAgendaChoice& Choice) const;
bool IsMinistryAutomated(FName CountryId, FName MinistryId) const;

// Eylemler
bool AppointMinister(FName CountryId, FName MinistryId, int32 CandidateIndex, FString& OutMessage);
void SetMinistryAutomated(FName CountryId, FName MinistryId, bool bAutomated);
bool ResolveAgenda(FName CountryId, int32 PendingIndex, int32 ChoiceIndex);

// Oyuncu toplantisi yapildiysa bir kez true doner
// TGW_V010_CAB
void AdjustMinisterLoyalty(FName CountryId, FName MinistryId, float Delta)
{
if (FTGWCabinet* Cab = Cabinets.Find(CountryId))
{
if (FTGWMinistrySlot* S = Cab->FindSlot(MinistryId))
{
if (FTGWMinister* M = S->GetIncumbentMutable()) { M->Loyalty = FMath::Clamp(M->Loyalty + Delta, 0.f, 100.f); ++Revision; }
}
}
}
void AdjustMinisterCorruption(FName CountryId, FName MinistryId, float Delta)
{
if (FTGWCabinet* Cab = Cabinets.Find(CountryId))
{
if (FTGWMinistrySlot* S = Cab->FindSlot(MinistryId))
{
if (FTGWMinister* M = S->GetIncumbentMutable()) { M->Corruption = FMath::Clamp(M->Corruption + Delta, 0.f, 100.f); ++Revision; }
}
}
}
void AdjustAllLoyalty(FName CountryId, float Delta)
{
if (FTGWCabinet* Cab = Cabinets.Find(CountryId))
{
for (FTGWMinistrySlot& S : Cab->Slots)
{
if (FTGWMinister* M = S.GetIncumbentMutable()) { M->Loyalty = FMath::Clamp(M->Loyalty + Delta, 0.f, 100.f); }
}
++Revision;
}
}

bool ConsumeMeetingFlag() { const bool b = bMeetingFlag; bMeetingFlag = false; return b; }

private:
void LoadTraits();
void LoadMinistries();
void LoadNames();
void LoadAgendas();
void BuildCabinets();
FTGWMinister GenerateMinister(FName CountryId, FRandomStream& R, TSet<FString>& UsedNames);

void HandleMonthPassed(const FDateTime& Date);
void ApplyMonthly(FName CountryId, FTGWCabinet& Cab, const FDateTime& Date, bool bPlayer);
void HoldMeeting(FName CountryId, FTGWCabinet& Cab, int32 MonthIndex, bool bPlayer, const FDateTime& Date);
void ApplyChoice(FName CountryId, FTGWCabinet& Cab, const FTGWAgenda& Agenda, const FTGWAgendaChoice& Choice);
int32 PickAiChoice(const FTGWAgenda& Agenda);
void AddLog(FTGWCabinet& Cab, const FDateTime& Date, const FString& Text);
FDateTime GetNow() const;

TMap<FName, FTGWMinisterTrait> Traits;
TArray<FName> TraitIds;
TArray<FTGWMinistryDef> Ministries;
TArray<FName> Ideologies;
TMap<FName, FTGWNamePool> NamePools;
TArray<FTGWAgenda> Agendas;
TMap<FName, FTGWCabinet> Cabinets;

FString LoadError;
FDelegateHandle MonthHandle;
FRandomStream Rng = FRandomStream(1912);
int32 NextMinisterId = 1;
int32 Revision = 0;
bool bMeetingFlag = false;
};