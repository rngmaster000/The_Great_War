#include "Cabinet/TGWCabinetSubsystem.h"
#include "Core/TGWPlayerSubsystem.h"
#include "Economy/TGWEconomySubsystem.h"
#include "Time/TGWTimeSubsystem.h"
#include "Map/TGWMapSubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
bool LoadJson(const FString& Rel, TSharedPtr<FJsonObject>& Out, FString& Err)
{
FString Text;
const FString Path = FPaths::Combine(FPaths::ProjectDir(), Rel);
if (!FFileHelper::LoadFileToString(Text, *Path))
{
Err += FString::Printf(TEXT("Dosya okunamadi: %s\n"), *Rel);
return false;
}
TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
if (!FJsonSerializer::Deserialize(Reader, Out) || !Out.IsValid())
{
Err += FString::Printf(TEXT("JSON hatali: %s\n"), *Rel);
return false;
}
return true;
}

FString GetStr(const TSharedPtr<FJsonObject>& O, const FString& Key, const FString& Def = FString())
{
FString V;
if (O->TryGetStringField(Key, V)) { return V; }
return Def;
}

double GetNum(const TSharedPtr<FJsonObject>& O, const FString& Key, double Def = 0.0)
{
double V = 0.0;
if (O->TryGetNumberField(Key, V)) { return V; }
return Def;
}

void GetObjArray(const TSharedPtr<FJsonObject>& O, const FString& Key, TArray<TSharedPtr<FJsonObject>>& Out)
{
const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
if (!O->TryGetArrayField(Key, Arr) || !Arr) { return; }
for (const TSharedPtr<FJsonValue>& V : *Arr)
{
if (!V.IsValid()) { continue; }
TSharedPtr<FJsonObject> Obj = V->AsObject();
if (Obj.IsValid()) { Out.Add(Obj); }
}
}

void GetStrArray(const TSharedPtr<FJsonObject>& O, const FString& Key, TArray<FString>& Out)
{
const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
if (!O->TryGetArrayField(Key, Arr) || !Arr) { return; }
for (const TSharedPtr<FJsonValue>& V : *Arr)
{
if (V.IsValid()) { Out.Add(V->AsString()); }
}
}

ETGWCabinetEffect ParseEffectType(const FString& S)
{
if (S == TEXT("treasury_months")) { return ETGWCabinetEffect::Treasury; }
if (S == TEXT("tax_rate"))        { return ETGWCabinetEffect::TaxRate; }
if (S == TEXT("loyalty"))         { return ETGWCabinetEffect::Loyalty; }
if (S == TEXT("corruption"))      { return ETGWCabinetEffect::Corruption; }
if (S == TEXT("all_loyalty"))     { return ETGWCabinetEffect::AllLoyalty; }
return ETGWCabinetEffect::None;
}
}

bool UTGWCabinetSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTGWCabinetSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
Super::Initialize(Collection);
Collection.InitializeDependency<UTGWMapSubsystem>();
Collection.InitializeDependency<UTGWTimeSubsystem>();
Collection.InitializeDependency<UTGWEconomySubsystem>();

LoadTraits();
LoadMinistries();
LoadNames();
LoadAgendas();
BuildCabinets();

if (UWorld* W = GetWorld())
{
if (UTGWTimeSubsystem* Time = W->GetSubsystem<UTGWTimeSubsystem>())
{
MonthHandle = Time->OnMonthPassed.AddUObject(this, &UTGWCabinetSubsystem::HandleMonthPassed);
}
}

if (!LoadError.IsEmpty())
{
UE_LOG(LogTemp, Warning, TEXT("[Kabine] %s"), *LoadError);
if (GEngine)
{
GEngine->AddOnScreenDebugMessage(-1, 20.f, FColor::Red, FString::Printf(TEXT("Kabine verisi: %s"), *LoadError));
}
}
}

void UTGWCabinetSubsystem::Deinitialize()
{
if (MonthHandle.IsValid())
{
if (UWorld* W = GetWorld())
{
if (UTGWTimeSubsystem* Time = W->GetSubsystem<UTGWTimeSubsystem>())
{
Time->OnMonthPassed.Remove(MonthHandle);
}
}
MonthHandle.Reset();
}
Super::Deinitialize();
}

// ---------------- Veri yukleme ----------------

void UTGWCabinetSubsystem::LoadTraits()
{
TSharedPtr<FJsonObject> Root;
if (!LoadJson(TEXT("Data/Cabinet/traits.json"), Root, LoadError)) { return; }
TArray<TSharedPtr<FJsonObject>> Items;
GetObjArray(Root, TEXT("traits"), Items);
for (const TSharedPtr<FJsonObject>& O : Items)
{
FTGWMinisterTrait T;
T.Id = FName(*GetStr(O, TEXT("id")));
T.Name = GetStr(O, TEXT("name"));
T.Description = GetStr(O, TEXT("description"));
T.SkillBonus = static_cast<float>(GetNum(O, TEXT("skill_bonus")));
T.IncomeBonus = static_cast<float>(GetNum(O, TEXT("income_bonus")));
T.CorruptionMonthly = static_cast<float>(GetNum(O, TEXT("corruption_monthly")));
T.LoyaltyMonthly = static_cast<float>(GetNum(O, TEXT("loyalty_monthly")));
if (T.Id.IsNone()) { continue; }
Traits.Add(T.Id, T);
TraitIds.Add(T.Id);
}
}

void UTGWCabinetSubsystem::LoadMinistries()
{
TSharedPtr<FJsonObject> Root;
if (!LoadJson(TEXT("Data/Cabinet/ministries.json"), Root, LoadError)) { return; }

TArray<FString> Ideo;
GetStrArray(Root, TEXT("ideologies"), Ideo);
for (const FString& S : Ideo) { Ideologies.Add(FName(*S)); }

TArray<TSharedPtr<FJsonObject>> Items;
GetObjArray(Root, TEXT("ministries"), Items);
for (const TSharedPtr<FJsonObject>& O : Items)
{
FTGWMinistryDef D;
D.Id = FName(*GetStr(O, TEXT("id")));
D.Name = GetStr(O, TEXT("name"));
D.Description = GetStr(O, TEXT("description"));
D.EffectText = GetStr(O, TEXT("effect"));
D.CorruptionWeight = static_cast<float>(GetNum(O, TEXT("corruption_weight"), 1.0));
if (!D.Id.IsNone()) { Ministries.Add(D); }
}
}

void UTGWCabinetSubsystem::LoadNames()
{
TSharedPtr<FJsonObject> Root;
if (!LoadJson(TEXT("Data/Cabinet/names.json"), Root, LoadError)) { return; }
for (const auto& Pair : Root->Values)
{
if (!Pair.Value.IsValid()) { continue; }
TSharedPtr<FJsonObject> O = Pair.Value->AsObject();
if (!O.IsValid()) { continue; }
FTGWNamePool Pool;
const FString PoolKey = FString(*Pair.Key);
    Pool.DisplayName = GetStr(O, TEXT("display"), PoolKey);
GetStrArray(O, TEXT("first"), Pool.First);
GetStrArray(O, TEXT("last"), Pool.Last);
NamePools.Add(FName(*PoolKey), Pool);
}
}

void UTGWCabinetSubsystem::LoadAgendas()
{
TSharedPtr<FJsonObject> Root;
if (!LoadJson(TEXT("Data/Cabinet/agendas.json"), Root, LoadError)) { return; }
TArray<TSharedPtr<FJsonObject>> Items;
GetObjArray(Root, TEXT("agendas"), Items);
for (const TSharedPtr<FJsonObject>& O : Items)
{
FTGWAgenda A;
A.Id = FName(*GetStr(O, TEXT("id")));
A.MinistryId = FName(*GetStr(O, TEXT("ministry")));
A.Title = GetStr(O, TEXT("title"));
A.Description = GetStr(O, TEXT("description"));

TArray<TSharedPtr<FJsonObject>> Choices;
GetObjArray(O, TEXT("choices"), Choices);
for (const TSharedPtr<FJsonObject>& C : Choices)
{
FTGWAgendaChoice Ch;
Ch.Text = GetStr(C, TEXT("text"));
Ch.AiWeight = static_cast<float>(GetNum(C, TEXT("ai_weight"), 1.0));
TArray<TSharedPtr<FJsonObject>> Effects;
GetObjArray(C, TEXT("effects"), Effects);
for (const TSharedPtr<FJsonObject>& E : Effects)
{
FTGWCabinetEffect Ef;
const FString TypeStr = GetStr(E, TEXT("type"));
Ef.Type = ParseEffectType(TypeStr);
Ef.Value = GetNum(E, TEXT("value"));
if (Ef.Type == ETGWCabinetEffect::None)
{
LoadError += FString::Printf(TEXT("Bilinmeyen etki tipi: %s (%s)\n"), *TypeStr, *A.Id.ToString());
continue;
}
Ch.Effects.Add(Ef);
}
A.Choices.Add(Ch);
}
if (!A.Id.IsNone() && A.Choices.Num() > 0) { Agendas.Add(A); }
}
}

FTGWMinister UTGWCabinetSubsystem::GenerateMinister(FName CountryId, FRandomStream& R, TSet<FString>& UsedNames)
{
FTGWMinister M;
M.Id = NextMinisterId++;

const FTGWNamePool* Pool = NamePools.Find(CountryId);
if (!Pool) { Pool = NamePools.Find(FName(TEXT("default"))); }

FString Name;
for (int32 Try = 0; Try < 12; ++Try)
{
FString F = TEXT("Ahmed");
FString L = TEXT("Efendi");
if (Pool && Pool->First.Num() > 0) { F = Pool->First[R.RandRange(0, Pool->First.Num() - 1)]; }
if (Pool && Pool->Last.Num() > 0)  { L = Pool->Last[R.RandRange(0, Pool->Last.Num() - 1)]; }
Name = F + TEXT(" ") + L;
if (!UsedNames.Contains(Name)) { break; }
}
UsedNames.Add(Name);
M.Name = Name;
M.Age = R.RandRange(42, 72);
M.Ideology = Ideologies.Num() > 0 ? Ideologies[R.RandRange(0, Ideologies.Num() - 1)] : FName(TEXT("Bilinmiyor"));
M.Skill = FMath::RoundToFloat(R.FRandRange(3.f, 8.5f) * 2.f) / 2.f;
M.Loyalty = FMath::RoundToFloat(R.FRandRange(45.f, 80.f));
M.Corruption = FMath::RoundToFloat(R.FRandRange(5.f, 45.f));

const int32 TraitCount = TraitIds.Num() > 0 ? R.RandRange(1, FMath::Min(2, TraitIds.Num())) : 0;
while (M.Traits.Num() < TraitCount)
{
M.Traits.AddUnique(TraitIds[R.RandRange(0, TraitIds.Num() - 1)]);
}
return M;
}

void UTGWCabinetSubsystem::BuildCabinets()
{
for (const TPair<FName, FTGWNamePool>& P : NamePools)
{
if (P.Key == FName(TEXT("default"))) { continue; }
FRandomStream R(static_cast<int32>(FCrc::StrCrc32(*P.Key.ToString()) ^ 0x9E3779B9u));
TSet<FString> Used;
FTGWCabinet Cab;
for (const FTGWMinistryDef& Def : Ministries)
{
FTGWMinistrySlot Slot;
Slot.MinistryId = Def.Id;
for (int32 i = 0; i < 3; ++i)
{
Slot.Candidates.Add(GenerateMinister(P.Key, R, Used));
}
Slot.Incumbent = 0;
Cab.Slots.Add(Slot);
}
Cabinets.Add(P.Key, MoveTemp(Cab));
}
}

// ---------------- Sorgular ----------------

const FTGWMinistryDef* UTGWCabinetSubsystem::FindMinistry(FName Id) const
{
for (const FTGWMinistryDef& D : Ministries) { if (D.Id == Id) { return &D; } }
return nullptr;
}

FString UTGWCabinetSubsystem::GetCountryDisplayName(FName CountryId) const
{
if (const FTGWNamePool* P = NamePools.Find(CountryId)) { return P->DisplayName; }
return CountryId.ToString();
}

float UTGWCabinetSubsystem::GetEffectiveSkill(const FTGWMinister& M) const
{
float S = M.Skill;
for (FName T : M.Traits)
{
if (const FTGWMinisterTrait* Tr = FindTrait(T)) { S += Tr->SkillBonus; }
}
return FMath::Clamp(S, 1.f, 10.f);
}

float UTGWCabinetSubsystem::GetCohesion(FName CountryId) const
{
const FTGWCabinet* Cab = GetCabinet(CountryId);
if (!Cab) { return 0.f; }
float Sum = 0.f;
int32 N = 0;
for (const FTGWMinistrySlot& S : Cab->Slots)
{
if (const FTGWMinister* M = S.GetIncumbent()) { Sum += M->Loyalty; ++N; }
}
return N > 0 ? Sum / N : 0.f;
}

FString UTGWCabinetSubsystem::DescribeTraits(const FTGWMinister& M, bool bDetailed) const
{
if (M.Traits.Num() == 0) { return TEXT("Özel özelliği yok"); }
TArray<FString> Parts;
for (FName T : M.Traits)
{
if (const FTGWMinisterTrait* Tr = FindTrait(T))
{
Parts.Add(bDetailed ? FString::Printf(TEXT("%s: %s"), *Tr->Name, *Tr->Description) : Tr->Name);
}
}
return bDetailed ? FString::Join(Parts, TEXT("\n")) : (FString(TEXT("Özellikler: ")) + FString::Join(Parts, TEXT(", ")));
}

FString UTGWCabinetSubsystem::DescribeChoice(FName CountryId, const FTGWAgendaChoice& Choice) const
{
UWorld* W = GetWorld();
UTGWEconomySubsystem* Econ = W ? W->GetSubsystem<UTGWEconomySubsystem>() : nullptr;
const FTGWCountryEconomy* E = Econ ? Econ->GetCountryEconomy(CountryId) : nullptr;

TArray<FString> Parts;
for (const FTGWCabinetEffect& Ef : Choice.Effects)
{
switch (Ef.Type)
{
case ETGWCabinetEffect::Treasury:
Parts.Add(E ? FString::Printf(TEXT("Hazine %+.0f"), Ef.Value * E->BaseIncome)
            : FString::Printf(TEXT("Hazine %+.1f aylık gelir"), Ef.Value));
break;
case ETGWCabinetEffect::TaxRate:
Parts.Add(FString::Printf(TEXT("Vergi %+.0f puan"), Ef.Value * 100.0));
break;
case ETGWCabinetEffect::Loyalty:
Parts.Add(FString::Printf(TEXT("Bakan sadakati %+.0f"), Ef.Value));
break;
case ETGWCabinetEffect::Corruption:
Parts.Add(FString::Printf(TEXT("Bakan yolsuzluğu %+.0f"), Ef.Value));
break;
case ETGWCabinetEffect::AllLoyalty:
Parts.Add(FString::Printf(TEXT("Tüm bakanların sadakati %+.0f"), Ef.Value));
break;
default:
break;
}
}
if (Parts.Num() == 0) { return TEXT("Etkisi yok"); }
return FString::Join(Parts, TEXT(",  "));
}

bool UTGWCabinetSubsystem::IsMinistryAutomated(FName CountryId, FName MinistryId) const
{
if (MinistryId == TGWMinistry::Finance())
{
UWorld* W = GetWorld();
UTGWEconomySubsystem* Econ = W ? W->GetSubsystem<UTGWEconomySubsystem>() : nullptr;
const FTGWCountryEconomy* E = Econ ? Econ->GetCountryEconomy(CountryId) : nullptr;
return E ? E->bAutomated : false;
}
const FTGWCabinet* Cab = GetCabinet(CountryId);
const FTGWMinistrySlot* Slot = Cab ? Cab->FindSlot(MinistryId) : nullptr;
return Slot ? Slot->bAutomated : false;
}

FDateTime UTGWCabinetSubsystem::GetNow() const
{
UWorld* W = GetWorld();
UTGWTimeSubsystem* Time = W ? W->GetSubsystem<UTGWTimeSubsystem>() : nullptr;
return Time ? Time->GetCurrentDate() : FDateTime(1912, 1, 1);
}

void UTGWCabinetSubsystem::AddLog(FTGWCabinet& Cab, const FDateTime& Date, const FString& Text)
{
Cab.Log.Add(FString::Printf(TEXT("%02d.%02d.%d  %s"), Date.GetDay(), Date.GetMonth(), Date.GetYear(), *Text));
if (Cab.Log.Num() > 40) { Cab.Log.RemoveAt(0, Cab.Log.Num() - 40); }
}

// ---------------- Eylemler ----------------

bool UTGWCabinetSubsystem::AppointMinister(FName CountryId, FName MinistryId, int32 CandidateIndex, FString& OutMessage)
{
FTGWCabinet* Cab = Cabinets.Find(CountryId);
FTGWMinistrySlot* Slot = Cab ? Cab->FindSlot(MinistryId) : nullptr;
if (!Slot || !Slot->Candidates.IsValidIndex(CandidateIndex))
{
OutMessage = TEXT("Geçersiz atama.");
return false;
}
if (CandidateIndex == Slot->Incumbent)
{
OutMessage = TEXT("Bu kişi zaten görevde.");
return false;
}
if (Slot->MonthsSinceChange < 3)
{
OutMessage = TEXT("Bu bakanlıkta yakın zamanda değişiklik yapıldı. 3 ay beklemelisin.");
return false;
}

FTGWMinister* Old = Slot->GetIncumbentMutable();
FString OldName = TEXT("-");
if (Old)
{
OldName = Old->Name;
Old->Loyalty = FMath::Max(0.f, Old->Loyalty - 15.f);   // gorevden alinan kusar
}
Slot->Incumbent = CandidateIndex;
FTGWMinister& New = Slot->Candidates[CandidateIndex];
New.Loyalty = FMath::Min(100.f, New.Loyalty + 5.f);        // minnettar kalir
Slot->MonthsSinceChange = 0;

const FTGWMinistryDef* Def = FindMinistry(MinistryId);
OutMessage = FString::Printf(TEXT("%s göreve atandı (önceki: %s)."), *New.Name, *OldName);
AddLog(*Cab, GetNow(), FString::Printf(TEXT("%s: %s atandı, %s görevden alındı."), Def ? *Def->Name : TEXT("Bakanlık"), *New.Name, *OldName));
++Revision;
return true;
}

void UTGWCabinetSubsystem::SetMinistryAutomated(FName CountryId, FName MinistryId, bool bAutomated)
{
if (MinistryId == TGWMinistry::Finance())
{
if (UWorld* W = GetWorld())
{
if (UTGWEconomySubsystem* Econ = W->GetSubsystem<UTGWEconomySubsystem>())
{
Econ->SetAutomated(CountryId, bAutomated);
}
}
}
else if (FTGWCabinet* Cab = Cabinets.Find(CountryId))
{
if (FTGWMinistrySlot* Slot = Cab->FindSlot(MinistryId)) { Slot->bAutomated = bAutomated; }
}
++Revision;
}

bool UTGWCabinetSubsystem::ResolveAgenda(FName CountryId, int32 PendingIndex, int32 ChoiceIndex)
{
FTGWCabinet* Cab = Cabinets.Find(CountryId);
if (!Cab || !Cab->Pending.IsValidIndex(PendingIndex)) { return false; }
const FTGWAgenda Agenda = Cab->Pending[PendingIndex];   // kopya
if (!Agenda.Choices.IsValidIndex(ChoiceIndex)) { return false; }

Cab->Pending.RemoveAt(PendingIndex);
const FTGWAgendaChoice& Choice = Agenda.Choices[ChoiceIndex];
ApplyChoice(CountryId, *Cab, Agenda, Choice);
AddLog(*Cab, GetNow(), FString::Printf(TEXT("Karar: %s -> %s"), *Agenda.Title, *Choice.Text));
++Revision;
return true;
}

void UTGWCabinetSubsystem::ApplyChoice(FName CountryId, FTGWCabinet& Cab, const FTGWAgenda& Agenda, const FTGWAgendaChoice& Choice)
{
UWorld* W = GetWorld();
UTGWEconomySubsystem* Econ = W ? W->GetSubsystem<UTGWEconomySubsystem>() : nullptr;
const FTGWCountryEconomy* E = Econ ? Econ->GetCountryEconomy(CountryId) : nullptr;
FTGWMinistrySlot* Slot = Cab.FindSlot(Agenda.MinistryId);
FTGWMinister* M = Slot ? Slot->GetIncumbentMutable() : nullptr;

for (const FTGWCabinetEffect& Ef : Choice.Effects)
{
switch (Ef.Type)
{
case ETGWCabinetEffect::Treasury:
if (Econ && E) { Econ->AddTreasury(CountryId, Ef.Value * E->BaseIncome); }
break;
case ETGWCabinetEffect::TaxRate:
if (Econ) { Econ->AdjustTaxRate(CountryId, static_cast<float>(Ef.Value)); }
break;
case ETGWCabinetEffect::Loyalty:
if (M) { M->Loyalty = FMath::Clamp(M->Loyalty + static_cast<float>(Ef.Value), 0.f, 100.f); }
break;
case ETGWCabinetEffect::Corruption:
if (M) { M->Corruption = FMath::Clamp(M->Corruption + static_cast<float>(Ef.Value), 0.f, 100.f); }
break;
case ETGWCabinetEffect::AllLoyalty:
for (FTGWMinistrySlot& S : Cab.Slots)
{
if (FTGWMinister* Mi = S.GetIncumbentMutable())
{
Mi->Loyalty = FMath::Clamp(Mi->Loyalty + static_cast<float>(Ef.Value), 0.f, 100.f);
}
}
break;
default:
break;
}
}
}

int32 UTGWCabinetSubsystem::PickAiChoice(const FTGWAgenda& Agenda)
{
float Total = 0.f;
for (const FTGWAgendaChoice& C : Agenda.Choices) { Total += FMath::Max(0.01f, C.AiWeight); }
float R = Rng.FRand() * Total;
for (int32 i = 0; i < Agenda.Choices.Num(); ++i)
{
R -= FMath::Max(0.01f, Agenda.Choices[i].AiWeight);
if (R <= 0.f) { return i; }
}
return Agenda.Choices.Num() - 1;
}

// ---------------- Aylik isleyis ----------------

void UTGWCabinetSubsystem::HandleMonthPassed(const FDateTime& Date)
{
UWorld* W = GetWorld();
if (!W) { return; }
UTGWPlayerSubsystem* PS = W->GetSubsystem<UTGWPlayerSubsystem>();
const FName PlayerId = (PS && PS->HasPlayerCountry()) ? PS->GetPlayerCountryId() : NAME_None;
const int32 MonthIndex = Date.GetYear() * 12 + Date.GetMonth();

bool bPlayerMeeting = false;
for (TPair<FName, FTGWCabinet>& Pair : Cabinets)
{
const bool bPlayer = (Pair.Key == PlayerId);
ApplyMonthly(Pair.Key, Pair.Value, Date, bPlayer);
HoldMeeting(Pair.Key, Pair.Value, MonthIndex, bPlayer, Date);
if (bPlayer && Pair.Value.Pending.Num() > 0) { bPlayerMeeting = true; }
}

if (bPlayerMeeting)
{
bMeetingFlag = true;
if (UTGWTimeSubsystem* Time = W->GetSubsystem<UTGWTimeSubsystem>()) { Time->SetPaused(true); }
}
++Revision;
}

void UTGWCabinetSubsystem::ApplyMonthly(FName CountryId, FTGWCabinet& Cab, const FDateTime& Date, bool bPlayer)
{
UWorld* W = GetWorld();
UTGWEconomySubsystem* Econ = W ? W->GetSubsystem<UTGWEconomySubsystem>() : nullptr;
const FTGWCountryEconomy* E = Econ ? Econ->GetCountryEconomy(CountryId) : nullptr;

float InteriorSkill = 5.f;
float PmSkill = 5.f;
if (const FTGWMinistrySlot* S = Cab.FindSlot(TGWMinistry::Interior()))
{
if (const FTGWMinister* M = S->GetIncumbent()) { InteriorSkill = GetEffectiveSkill(*M); }
}
if (const FTGWMinistrySlot* S = Cab.FindSlot(TGWMinistry::Pm()))
{
if (const FTGWMinister* M = S->GetIncumbent()) { PmSkill = GetEffectiveSkill(*M); }
}
const bool bDeficit = E && E->GetNet() < 0.0;

double Loss = 0.0;
double Bonus = 0.0;
for (FTGWMinistrySlot& Slot : Cab.Slots)
{
Slot.MonthsSinceChange = FMath::Min(Slot.MonthsSinceChange + 1, 99);
FTGWMinister* M = Slot.GetIncumbentMutable();
if (!M) { continue; }

float LoyTrait = 0.f, CorrTrait = 0.f, IncTrait = 0.f;
for (FName T : M->Traits)
{
if (const FTGWMinisterTrait* Tr = FindTrait(T))
{
LoyTrait += Tr->LoyaltyMonthly;
CorrTrait += Tr->CorruptionMonthly;
IncTrait += Tr->IncomeBonus;
}
}
const float Skill = GetEffectiveSkill(*M);

M->Corruption = FMath::Clamp(M->Corruption + 0.4f - (InteriorSkill - 5.f) * 0.1f + CorrTrait, 0.f, 100.f);
const float Drift = FMath::Clamp((55.f - M->Loyalty) * 0.08f, -2.f, 2.f);
M->Loyalty = FMath::Clamp(M->Loyalty + Drift + LoyTrait + (PmSkill - 5.f) * 0.1f + (bDeficit ? -0.3f : 0.f), 0.f, 100.f);

const FTGWMinistryDef* Def = FindMinistry(Slot.MinistryId);
const double Weight = Def ? Def->CorruptionWeight : 1.0;
if (E)
{
Loss += E->MonthlyIncome * 0.03 * (M->Corruption / 100.0) * Weight;
if (Slot.MinistryId == TGWMinistry::Finance())
{
Bonus += E->MonthlyIncome * ((Skill - 5.f) * 0.01 + IncTrait);
}
else if (Slot.MinistryId == TGWMinistry::Trade())
{
Bonus += E->MonthlyIncome * ((Skill - 4.f) * 0.004 + IncTrait * 0.5);
}
}

// Istifa
if (M->Loyalty < 15.f && Rng.FRand() < 0.4f)
{
const FString OldName = M->Name;
TSet<FString> Used;
const int32 Inc = Slot.Incumbent;
Slot.Candidates[Inc] = GenerateMinister(CountryId, Rng, Used);
Slot.Candidates[Inc].Loyalty = 50.f;
Slot.MonthsSinceChange = 0;
if (bPlayer)
{
const FTGWMinistryDef* D2 = FindMinistry(Slot.MinistryId);
AddLog(Cab, Date, FString::Printf(TEXT("%s: %s istifa etti, yerine %s atandı."),
D2 ? *D2->Name : TEXT("Bakanlık"), *OldName, *Slot.Candidates[Inc].Name));
}
}
}

Cab.LastCorruptionLoss = Loss;
Cab.LastBonus = Bonus;
if (Econ && E) { Econ->AddTreasury(CountryId, Bonus - Loss); }
}

void UTGWCabinetSubsystem::HoldMeeting(FName CountryId, FTGWCabinet& Cab, int32 MonthIndex, bool bPlayer, const FDateTime& Date)
{
// Cevaplanmayan onceki gundemler
for (const FTGWAgenda& Old : Cab.Pending)
{
if (FTGWMinistrySlot* S = Cab.FindSlot(Old.MinistryId))
{
if (FTGWMinister* M = S->GetIncumbentMutable()) { M->Loyalty = FMath::Clamp(M->Loyalty - 5.f, 0.f, 100.f); }
}
AddLog(Cab, Date, FString::Printf(TEXT("Cevapsız kaldı: %s (bakan sadakati -5)"), *Old.Title));
}
Cab.Pending.Reset();

TArray<int32> Pool;
for (int32 i = 0; i < Agendas.Num(); ++i)
{
const FTGWAgenda& A = Agendas[i];
if (!Cab.FindSlot(A.MinistryId)) { continue; }
const int32* Last = Cab.AgendaLastMonth.Find(A.Id);
if (Last && MonthIndex - *Last < 12) { continue; }
Pool.Add(i);
}

const int32 Count = FMath::Min(Pool.Num(), Rng.RandRange(1, 3));
int32 AutoCount = 0;
for (int32 n = 0; n < Count; ++n)
{
const int32 PickPos = Rng.RandRange(0, Pool.Num() - 1);
const FTGWAgenda& A = Agendas[Pool[PickPos]];
Pool.RemoveAtSwap(PickPos);
Cab.AgendaLastMonth.Add(A.Id, MonthIndex);

const bool bAuto = !bPlayer || IsMinistryAutomated(CountryId, A.MinistryId);
if (bAuto)
{
const int32 Choice = PickAiChoice(A);
ApplyChoice(CountryId, Cab, A, A.Choices[Choice]);
if (bPlayer)
{
++AutoCount;
AddLog(Cab, Date, FString::Printf(TEXT("[Devredilen] %s -> %s"), *A.Title, *A.Choices[Choice].Text));
}
}
else
{
Cab.Pending.Add(A);
}
}
if (bPlayer)
{
AddLog(Cab, Date, FString::Printf(TEXT("Kabine toplantısı: %d gündem karar bekliyor, %d gündem devredilen bakanlıklarca çözüldü."), Cab.Pending.Num(), AutoCount));
}
}