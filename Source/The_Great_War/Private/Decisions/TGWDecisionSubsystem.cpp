#include "Decisions/TGWDecisionSubsystem.h"
#include "Rules/TGWRuleSubsystem.h"
#include "Core/TGWPlayerSubsystem.h"
#include "Economy/TGWEconomySubsystem.h"
#include "Time/TGWTimeSubsystem.h"
#include "Engine/World.h"
#include "Dom/JsonObject.h"

void UTGWDecisionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
Super::Initialize(Collection);
Collection.InitializeDependency<UTGWTimeSubsystem>();
Collection.InitializeDependency<UTGWEconomySubsystem>();
Collection.InitializeDependency<UTGWRuleSubsystem>();
LoadDecisions();
if (UTGWTimeSubsystem* T = GetWorld()->GetSubsystem<UTGWTimeSubsystem>())
{
MonthHandle = T->OnMonthPassed.AddUObject(this, &UTGWDecisionSubsystem::HandleMonthPassed);
}
}

void UTGWDecisionSubsystem::Deinitialize()
{
if (UWorld* W = GetWorld())
{
if (UTGWTimeSubsystem* T = W->GetSubsystem<UTGWTimeSubsystem>()) { T->OnMonthPassed.Remove(MonthHandle); }
}
Super::Deinitialize();
}

bool UTGWDecisionSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTGWDecisionSubsystem::LoadDecisions()
{
TSharedPtr<FJsonObject> Root;
if (!UTGWRuleSubsystem::LoadJsonFile(TEXT("Data/Decisions/decisions.json"), Root, LoadError))
{
UE_LOG(LogTemp, Warning, TEXT("[TGW] %s"), *LoadError);
return;
}
TArray<TSharedPtr<FJsonObject>> Cats;
UTGWRuleSubsystem::GetObjectArray(Root, TEXT("categories"), Cats);
for (const TSharedPtr<FJsonObject>& O : Cats)
{
FTGWDecisionCategory C;
C.Id = FName(*UTGWRuleSubsystem::GetString(O, TEXT("id")));
C.Name = UTGWRuleSubsystem::GetString(O, TEXT("name"));
if (!C.Id.IsNone()) { Categories.Add(C); }
}
TArray<TSharedPtr<FJsonObject>> Items;
UTGWRuleSubsystem::GetObjectArray(Root, TEXT("decisions"), Items);
for (const TSharedPtr<FJsonObject>& O : Items)
{
FTGWDecision D;
D.Id = FName(*UTGWRuleSubsystem::GetString(O, TEXT("id")));
D.Category = FName(*UTGWRuleSubsystem::GetString(O, TEXT("category")));
D.Title = UTGWRuleSubsystem::GetString(O, TEXT("title"));
D.Description = UTGWRuleSubsystem::GetString(O, TEXT("description"));
TArray<FString> Cs;
UTGWRuleSubsystem::GetStringArray(O, TEXT("countries"), Cs);
for (const FString& S : Cs) { D.Countries.Add(FName(*S)); }
D.Cost = UTGWRuleSubsystem::GetNumber(O, TEXT("cost"), 0.0);
D.CostMonths = UTGWRuleSubsystem::GetNumber(O, TEXT("cost_months"), 0.0);
D.CooldownDays = FMath::RoundToInt(static_cast<float>(UTGWRuleSubsystem::GetNumber(O, TEXT("cooldown_days"), 0.0)));
D.bOnce = UTGWRuleSubsystem::GetBool(O, TEXT("once"), false);
D.AiWeight = static_cast<float>(UTGWRuleSubsystem::GetNumber(O, TEXT("ai_weight"), 0.0));
UTGWRuleSubsystem::ParseNodes(O, TEXT("visible"), D.Visible);
UTGWRuleSubsystem::ParseNodes(O, TEXT("available"), D.Available);
UTGWRuleSubsystem::ParseNodes(O, TEXT("ai_conditions"), D.AiConditions);
UTGWRuleSubsystem::ParseNodes(O, TEXT("effects"), D.Effects);
if (!D.Id.IsNone()) { Decisions.Add(D); }
}
}

bool UTGWDecisionSubsystem::IsVisible(FName C, const FTGWDecision& D) const
{
if (D.Countries.Num() > 0 && !D.Countries.Contains(C)) { return false; }
if (D.bOnce && Done.Contains(MakeKey(C, D.Id))) { return false; }
const UTGWRuleSubsystem* R = GetWorld()->GetSubsystem<UTGWRuleSubsystem>();
return R && R->Evaluate(C, D.Visible);
}

double UTGWDecisionSubsystem::GetCost(FName C, const FTGWDecision& D) const
{
const UTGWEconomySubsystem* Econ = GetWorld()->GetSubsystem<UTGWEconomySubsystem>();
const FTGWCountryEconomy* E = Econ ? Econ->GetCountryEconomy(C) : nullptr;
return D.Cost + (E ? D.CostMonths * E->BaseIncome : 0.0);
}

int32 UTGWDecisionSubsystem::GetCooldownDaysLeft(FName C, const FTGWDecision& D) const
{
const FDateTime* Until = CooldownUntil.Find(MakeKey(C, D.Id));
const UTGWTimeSubsystem* T = GetWorld()->GetSubsystem<UTGWTimeSubsystem>();
if (!Until || !T) { return 0; }
const double Days = (*Until - T->GetCurrentDate()).GetTotalDays();
return Days > 0.0 ? FMath::CeilToInt(static_cast<float>(Days)) : 0;
}

bool UTGWDecisionSubsystem::IsAvailable(FName C, const FTGWDecision& D, FString& OutReason) const
{
OutReason.Reset();
const int32 Left = GetCooldownDaysLeft(C, D);
if (Left > 0) { OutReason = FString::Printf(TEXT("Bekleme s\u00FCresi: %d g\u00FCn"), Left); return false; }
const UTGWEconomySubsystem* Econ = GetWorld()->GetSubsystem<UTGWEconomySubsystem>();
const FTGWCountryEconomy* E = Econ ? Econ->GetCountryEconomy(C) : nullptr;
if (!E) { OutReason = TEXT("\u00DClke verisi yok"); return false; }
if (E->Treasury < GetCost(C, D)) { OutReason = TEXT("Yetersiz hazine"); return false; }
const UTGWRuleSubsystem* R = GetWorld()->GetSubsystem<UTGWRuleSubsystem>();
if (!R || !R->Evaluate(C, D.Available)) { OutReason = TEXT("Ko\u015Fullar kar\u015F\u0131lanm\u0131yor"); return false; }
return true;
}

bool UTGWDecisionSubsystem::TakeDecision(FName C, FName DecisionId, FString& OutMessage)
{
const FTGWDecision* D = nullptr;
for (const FTGWDecision& X : Decisions) { if (X.Id == DecisionId) { D = &X; break; } }
UWorld* W = GetWorld();
UTGWRuleSubsystem* R = W->GetSubsystem<UTGWRuleSubsystem>();
UTGWEconomySubsystem* Econ = W->GetSubsystem<UTGWEconomySubsystem>();
UTGWTimeSubsystem* T = W->GetSubsystem<UTGWTimeSubsystem>();
if (!D || !R || !Econ || !T) { OutMessage = TEXT("Karar bulunamad\u0131"); return false; }
FString Why;
if (!IsVisible(C, *D) || !IsAvailable(C, *D, Why)) { OutMessage = Why; return false; }

const double Cost = GetCost(C, *D);
if (Cost > 0.0) { Econ->AddTreasury(C, -Cost); }
const FString Key = MakeKey(C, D->Id);
if (D->bOnce) { Done.Add(Key); }
if (D->CooldownDays > 0) { CooldownUntil.Add(Key, T->GetCurrentDate() + FTimespan::FromDays(D->CooldownDays)); }
R->AddNews(C, TEXT("Karar: ") + D->Title);
R->Execute(C, D->Effects);
++Revision;
OutMessage = TEXT("Uyguland\u0131");
return true;
}

void UTGWDecisionSubsystem::HandleMonthPassed(const FDateTime& Date)
{
UWorld* W = GetWorld();
UTGWRuleSubsystem* R = W->GetSubsystem<UTGWRuleSubsystem>();
const UTGWPlayerSubsystem* P = W->GetSubsystem<UTGWPlayerSubsystem>();
if (!R) { return; }
for (const FName C : R->GetActiveCountries())
{
if (P && P->HasPlayerCountry() && P->GetPlayerCountryId() == C) { continue; }
if (Rng.FRand() > 0.4f) { continue; }
TArray<const FTGWDecision*> Cands;
float Total = 0.f;
for (const FTGWDecision& D : Decisions)
{
if (D.AiWeight <= 0.f || !IsVisible(C, D)) { continue; }
FString Why;
if (!IsAvailable(C, D, Why) || !R->Evaluate(C, D.AiConditions)) { continue; }
Cands.Add(&D);
Total += D.AiWeight;
}
if (Cands.Num() == 0) { continue; }
float Roll = Rng.FRand() * Total;
const FTGWDecision* Pick = Cands.Last();
for (const FTGWDecision* D : Cands) { Roll -= D->AiWeight; if (Roll <= 0.f) { Pick = D; break; } }
FString Msg;
TakeDecision(C, Pick->Id, Msg);
}
}