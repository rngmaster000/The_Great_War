#include "Rules/TGWRuleSubsystem.h"
#include "Map/TGWMapSubsystem.h"
#include "Core/TGWPlayerSubsystem.h"
#include "Economy/TGWEconomySubsystem.h"
#include "Time/TGWTimeSubsystem.h"
#include "Cabinet/TGWCabinetSubsystem.h"
#include "Engine/World.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
void ParseNodeArray(const TArray<TSharedPtr<FJsonValue>>& Arr, TArray<FTGWRuleNode>& Out)
{
for (const TSharedPtr<FJsonValue>& V : Arr)
{
if (!V.IsValid()) { continue; }
const TSharedPtr<FJsonObject>* ObjPtr = nullptr;
if (!V->TryGetObject(ObjPtr) || !ObjPtr || !ObjPtr->IsValid()) { continue; }
const TSharedPtr<FJsonObject>& O = *ObjPtr;
FTGWRuleNode N;
O->TryGetStringField(TEXT("type"), N.Type);
double D = 0.0;
if (O->TryGetNumberField(TEXT("value"), D)) { N.Value = D; }
O->TryGetStringField(TEXT("id"), N.Id);
O->TryGetStringField(TEXT("ministry"), N.Ministry);
O->TryGetStringField(TEXT("desc"), N.Desc);
const TArray<TSharedPtr<FJsonValue>>* Kids = nullptr;
if (O->TryGetArrayField(TEXT("conditions"), Kids) && Kids) { ParseNodeArray(*Kids, N.Children); }
Out.Add(MoveTemp(N));
}
}
}

void UTGWRuleSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
Super::Initialize(Collection);
Collection.InitializeDependency<UTGWMapSubsystem>();
Collection.InitializeDependency<UTGWTimeSubsystem>();
Collection.InitializeDependency<UTGWEconomySubsystem>();
Collection.InitializeDependency<UTGWCabinetSubsystem>();

TSharedPtr<FJsonObject> Root;
FString Err;
if (!LoadJsonFile(TEXT("Data/Rules/config.json"), Root, Err))
{
UE_LOG(LogTemp, Warning, TEXT("[TGW] Kural ayari yuklenemedi: %s"), *Err);
return;
}
TArray<FString> Ids;
GetStringArray(Root, TEXT("countries"), Ids);
const UTGWMapSubsystem* Map = GetWorld() ? GetWorld()->GetSubsystem<UTGWMapSubsystem>() : nullptr;
for (const FString& S : Ids)
{
const FName Id(*S);
if (!Map || Map->FindCountry(Id)) { ActiveCountries.AddUnique(Id); }
}
}

bool UTGWRuleSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

// ---------------- JSON ----------------
bool UTGWRuleSubsystem::LoadJsonFile(const FString& RelPath, TSharedPtr<FJsonObject>& Out, FString& OutError)
{
const FString Path = FPaths::Combine(FPaths::ProjectDir(), RelPath);
FString Text;
if (!FFileHelper::LoadFileToString(Text, *Path))
{
OutError = FString::Printf(TEXT("Dosya okunamadi: %s"), *Path);
return false;
}
TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
if (!FJsonSerializer::Deserialize(Reader, Out) || !Out.IsValid())
{
OutError = FString::Printf(TEXT("JSON hatali: %s"), *Path);
return false;
}
return true;
}

void UTGWRuleSubsystem::ParseNodes(const TSharedPtr<FJsonObject>& Obj, const FString& Field, TArray<FTGWRuleNode>& Out)
{
const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
if (Obj.IsValid() && Obj->TryGetArrayField(Field, Arr) && Arr) { ParseNodeArray(*Arr, Out); }
}

bool UTGWRuleSubsystem::GetObjectArray(const TSharedPtr<FJsonObject>& O, const FString& Field, TArray<TSharedPtr<FJsonObject>>& Out)
{
const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
if (!O.IsValid() || !O->TryGetArrayField(Field, Arr) || !Arr) { return false; }
for (const TSharedPtr<FJsonValue>& V : *Arr)
{
if (!V.IsValid()) { continue; }
const TSharedPtr<FJsonObject>* P = nullptr;
if (V->TryGetObject(P) && P && P->IsValid()) { Out.Add(*P); }
}
return true;
}

void UTGWRuleSubsystem::GetStringArray(const TSharedPtr<FJsonObject>& O, const FString& Field, TArray<FString>& Out)
{
const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
if (!O.IsValid() || !O->TryGetArrayField(Field, Arr) || !Arr) { return; }
for (const TSharedPtr<FJsonValue>& V : *Arr)
{
FString S;
if (V.IsValid() && V->TryGetString(S)) { Out.Add(S); }
}
}

FString UTGWRuleSubsystem::GetString(const TSharedPtr<FJsonObject>& O, const FString& Field, const FString& Def)
{
FString S;
return (O.IsValid() && O->TryGetStringField(Field, S)) ? S : Def;
}

double UTGWRuleSubsystem::GetNumber(const TSharedPtr<FJsonObject>& O, const FString& Field, double Def)
{
double V = 0.0;
return (O.IsValid() && O->TryGetNumberField(Field, V)) ? V : Def;
}

bool UTGWRuleSubsystem::GetBool(const TSharedPtr<FJsonObject>& O, const FString& Field, bool Def)
{
bool B = false;
return (O.IsValid() && O->TryGetBoolField(Field, B)) ? B : Def;
}

bool UTGWRuleSubsystem::ParseDate(const FString& S, FDateTime& Out)
{
TArray<FString> P;
S.ParseIntoArray(P, TEXT("-"));
if (P.Num() != 3) { return false; }
const int32 Y = FCString::Atoi(*P[0]);
const int32 M = FCString::Atoi(*P[1]);
const int32 D = FCString::Atoi(*P[2]);
if (!FDateTime::Validate(Y, M, D, 0, 0, 0, 0)) { return false; }
Out = FDateTime(Y, M, D);
return true;
}

FDateTime UTGWRuleSubsystem::GetNow() const
{
const UWorld* W = GetWorld();
const UTGWTimeSubsystem* T = W ? W->GetSubsystem<UTGWTimeSubsystem>() : nullptr;
return T ? T->GetCurrentDate() : FDateTime(1912, 1, 1);
}

// ---------------- Kosullar ----------------
bool UTGWRuleSubsystem::Evaluate(FName C, const TArray<FTGWRuleNode>& Conds) const
{
for (const FTGWRuleNode& N : Conds) { if (!EvaluateNode(C, N)) { return false; } }
return true;
}

bool UTGWRuleSubsystem::EvaluateNode(FName C, const FTGWRuleNode& N) const
{
const FString& T = N.Type;
if (T == TEXT("all")) { return Evaluate(C, N.Children); }
if (T == TEXT("not")) { return !Evaluate(C, N.Children); }
if (T == TEXT("any"))
{
if (N.Children.Num() == 0) { return true; }
for (const FTGWRuleNode& K : N.Children) { if (EvaluateNode(C, K)) { return true; } }
return false;
}

const UWorld* W = GetWorld();
const UTGWEconomySubsystem* Econ = W ? W->GetSubsystem<UTGWEconomySubsystem>() : nullptr;
const FTGWCountryEconomy* E = Econ ? Econ->GetCountryEconomy(C) : nullptr;
const UTGWCabinetSubsystem* Cab = W ? W->GetSubsystem<UTGWCabinetSubsystem>() : nullptr;
const UTGWTimeSubsystem* Time = W ? W->GetSubsystem<UTGWTimeSubsystem>() : nullptr;
const double V = N.Value;

auto GetMin = [&]() -> const FTGWMinister*
{
if (!Cab) { return nullptr; }
const FTGWCabinet* Cabinet = Cab->GetCabinet(C);
if (!Cabinet) { return nullptr; }
const FTGWMinistrySlot* S = Cabinet->FindSlot(FName(*N.Ministry));
return S ? S->GetIncumbent() : nullptr;
};

if (T == TEXT("treasury_gt")) { return E && E->Treasury > V; }
if (T == TEXT("treasury_lt")) { return E && E->Treasury < V; }
if (T == TEXT("treasury_months_gt")) { return E && E->Treasury > V * E->BaseIncome; }
if (T == TEXT("treasury_months_lt")) { return E && E->Treasury < V * E->BaseIncome; }
if (T == TEXT("debt_months_gt")) { return E && E->Debt > V * E->BaseIncome; }
if (T == TEXT("debt_months_lt")) { return E && E->Debt < V * E->BaseIncome; }
if (T == TEXT("net_gt")) { return E && E->GetNet() > V; }
if (T == TEXT("net_lt")) { return E && E->GetNet() < V; }
if (T == TEXT("tax_rate_gt")) { return E && E->TaxRate * 100.0 > V; }
if (T == TEXT("tax_rate_lt")) { return E && E->TaxRate * 100.0 < V; }
if (T == TEXT("population_gt")) { return E && E->PopulationK > V; }
if (T == TEXT("population_lt")) { return E && E->PopulationK < V; }
if (T == TEXT("date_gte") || T == TEXT("date_lt"))
{
FDateTime D;
if (!Time || !ParseDate(N.Id, D)) { return false; }
const FDateTime Now = Time->GetCurrentDate();
return T == TEXT("date_gte") ? (Now >= D) : (Now < D);
}
if (T == TEXT("has_flag")) { return HasFlag(C, FName(*N.Id)); }
if (T == TEXT("not_flag")) { return !HasFlag(C, FName(*N.Id)); }
if (T == TEXT("has_global_flag")) { return HasGlobalFlag(FName(*N.Id)); }
if (T == TEXT("is_country")) { return C == FName(*N.Id); }
if (T == TEXT("is_player"))
{
const UTGWPlayerSubsystem* P = W ? W->GetSubsystem<UTGWPlayerSubsystem>() : nullptr;
return P && P->HasPlayerCountry() && P->GetPlayerCountryId() == C;
}
if (T == TEXT("at_war")) { return false; } // savas sistemi gelince baglanacak
if (T == TEXT("minister_trait")) { const FTGWMinister* M = GetMin(); return M && M->Traits.Contains(FName(*N.Id)); }
if (T == TEXT("minister_ideology")) { const FTGWMinister* M = GetMin(); return M && M->Ideology == FName(*N.Id); }
if (T == TEXT("minister_skill_gte")) { const FTGWMinister* M = GetMin(); return M && Cab && Cab->GetEffectiveSkill(*M) >= V; }
if (T == TEXT("minister_loyalty_gt")) { const FTGWMinister* M = GetMin(); return M && M->Loyalty > V; }
if (T == TEXT("minister_loyalty_lt")) { const FTGWMinister* M = GetMin(); return M && M->Loyalty < V; }
if (T == TEXT("minister_corruption_gt")) { const FTGWMinister* M = GetMin(); return M && M->Corruption > V; }
if (T == TEXT("minister_corruption_lt")) { const FTGWMinister* M = GetMin(); return M && M->Corruption < V; }
if (T == TEXT("cohesion_gt")) { return Cab && Cab->GetCohesion(C) > V; }
if (T == TEXT("cohesion_lt")) { return Cab && Cab->GetCohesion(C) < V; }

UE_LOG(LogTemp, Warning, TEXT("[TGW] Bilinmeyen kosul turu: %s"), *T);
return false;
}

// ---------------- Etkiler ----------------
void UTGWRuleSubsystem::Execute(FName C, const TArray<FTGWRuleNode>& Effects)
{
UWorld* W = GetWorld();
if (!W) { return; }
UTGWEconomySubsystem* Econ = W->GetSubsystem<UTGWEconomySubsystem>();
UTGWCabinetSubsystem* Cab = W->GetSubsystem<UTGWCabinetSubsystem>();
const FTGWCountryEconomy* E = Econ ? Econ->GetCountryEconomy(C) : nullptr;

for (const FTGWRuleNode& N : Effects)
{
const FString& T = N.Type;
const double V = N.Value;
if (T == TEXT("treasury")) { if (Econ) { Econ->AddTreasury(C, V); } }
else if (T == TEXT("treasury_months")) { if (Econ && E) { Econ->AddTreasury(C, V * E->BaseIncome); } }
else if (T == TEXT("debt_months")) { if (Econ && E) { Econ->AddDebt(C, V * E->BaseIncome); } }
else if (T == TEXT("tax_rate")) { if (Econ) { Econ->AdjustTaxRate(C, static_cast<float>(V / 100.0)); } }
else if (T == TEXT("minister_loyalty")) { if (Cab) { Cab->AdjustMinisterLoyalty(C, FName(*N.Ministry), static_cast<float>(V)); } }
else if (T == TEXT("minister_corruption")) { if (Cab) { Cab->AdjustMinisterCorruption(C, FName(*N.Ministry), static_cast<float>(V)); } }
else if (T == TEXT("all_loyalty")) { if (Cab) { Cab->AdjustAllLoyalty(C, static_cast<float>(V)); } }
else if (T == TEXT("set_flag")) { Flags.FindOrAdd(C).Add(FName(*N.Id)); }
else if (T == TEXT("clear_flag")) { if (TSet<FName>* S = Flags.Find(C)) { S->Remove(FName(*N.Id)); } }
else if (T == TEXT("set_global_flag")) { GlobalFlags.Add(FName(*N.Id)); }
else if (T == TEXT("trigger_event")) { OnTriggerEvent.Broadcast(C, FName(*N.Id), FMath::RoundToInt(static_cast<float>(V))); }
else if (T == TEXT("news")) { AddNews(C, N.Id); }
else { UE_LOG(LogTemp, Warning, TEXT("[TGW] Bilinmeyen etki turu: %s"), *T); }
}
++Revision;
}

// ---------------- Aciklama metinleri ----------------
FString UTGWRuleSubsystem::DescribeNode(FName C, const FTGWRuleNode& N) const
{
if (!N.Desc.IsEmpty()) { return N.Desc; }
const UWorld* W = GetWorld();
const UTGWCabinetSubsystem* Cab = W ? W->GetSubsystem<UTGWCabinetSubsystem>() : nullptr;
const UTGWEconomySubsystem* Econ = W ? W->GetSubsystem<UTGWEconomySubsystem>() : nullptr;
const FTGWCountryEconomy* E = Econ ? Econ->GetCountryEconomy(C) : nullptr;
const FString& T = N.Type;
const double V = N.Value;
FString Min = N.Ministry;
if (Cab) { if (const FTGWMinistryDef* D = Cab->FindMinistry(FName(*N.Ministry))) { Min = D->Name; } }
const TCHAR* Op = T.EndsWith(TEXT("_gt")) ? TEXT(">") : TEXT("<");

// Etkiler
if (T == TEXT("treasury")) { return FString::Printf(TEXT("Hazine %+.0f"), V); }
if (T == TEXT("treasury_months")) { return FString::Printf(TEXT("Hazine %+.1f ayl\u0131k gelir (%+.0f)"), V, E ? V * E->BaseIncome : 0.0); }
if (T == TEXT("debt_months")) { return FString::Printf(TEXT("Bor\u00E7 %+.1f ayl\u0131k gelir (%+.0f)"), V, E ? V * E->BaseIncome : 0.0); }
if (T == TEXT("tax_rate")) { return FString::Printf(TEXT("Vergi oran\u0131 %+.0f puan"), V); }
if (T == TEXT("minister_loyalty")) { return FString::Printf(TEXT("%s Bakan\u0131 sadakati %+.0f"), *Min, V); }
if (T == TEXT("minister_corruption")) { return FString::Printf(TEXT("%s Bakan\u0131 yolsuzlu\u011Fu %+.0f"), *Min, V); }
if (T == TEXT("all_loyalty")) { return FString::Printf(TEXT("T\u00FCm bakanlar\u0131n sadakati %+.0f"), V); }
if (T == TEXT("set_flag") || T == TEXT("clear_flag") || T == TEXT("set_global_flag") || T == TEXT("trigger_event") || T == TEXT("news")) { return FString(); }

// Kosullar
if (T.StartsWith(TEXT("treasury_months_"))) { return FString::Printf(TEXT("Hazine %s %.1f ayl\u0131k gelir"), Op, V); }
if (T.StartsWith(TEXT("treasury_"))) { return FString::Printf(TEXT("Hazine %s %.0f"), Op, V); }
if (T.StartsWith(TEXT("debt_months_"))) { return FString::Printf(TEXT("Bor\u00E7 %s %.1f ayl\u0131k gelir"), Op, V); }
if (T.StartsWith(TEXT("net_"))) { return FString::Printf(TEXT("Ayl\u0131k net %s %.0f"), Op, V); }
if (T.StartsWith(TEXT("tax_rate_"))) { return FString::Printf(TEXT("Vergi oran\u0131 %s %%%.0f"), Op, V); }
if (T.StartsWith(TEXT("population_"))) { return FString::Printf(TEXT("N\u00FCfus %s %.0f bin"), Op, V); }
if (T == TEXT("date_gte")) { return FString::Printf(TEXT("Tarih: %s ve sonras\u0131"), *N.Id); }
if (T == TEXT("date_lt")) { return FString::Printf(TEXT("Tarih: %s \u00F6ncesi"), *N.Id); }
if (T == TEXT("minister_trait")) { return FString::Printf(TEXT("%s Bakan\u0131 \u00F6zelli\u011Fi: %s"), *Min, *N.Id); }
if (T == TEXT("minister_ideology")) { return FString::Printf(TEXT("%s Bakan\u0131 ideolojisi: %s"), *Min, *N.Id); }
if (T == TEXT("minister_skill_gte")) { return FString::Printf(TEXT("%s Bakan\u0131 yetene\u011Fi en az %.0f"), *Min, V); }
if (T.StartsWith(TEXT("minister_loyalty_"))) { return FString::Printf(TEXT("%s Bakan\u0131 sadakati %s %.0f"), *Min, Op, V); }
if (T.StartsWith(TEXT("minister_corruption_"))) { return FString::Printf(TEXT("%s Bakan\u0131 yolsuzlu\u011Fu %s %.0f"), *Min, Op, V); }
if (T.StartsWith(TEXT("cohesion_"))) { return FString::Printf(TEXT("Kabine uyumu %s %.0f"), Op, V); }
return TEXT("(\u00F6zel ko\u015Ful)");
}

FString UTGWRuleSubsystem::DescribeEffects(FName C, const TArray<FTGWRuleNode>& Effects) const
{
FString Out;
for (const FTGWRuleNode& N : Effects)
{
const FString S = DescribeNode(C, N);
if (S.IsEmpty()) { continue; }
if (!Out.IsEmpty()) { Out += TEXT("\n"); }
Out += TEXT("- ") + S;
}
return Out;
}

FString UTGWRuleSubsystem::DescribeConditions(FName C, const TArray<FTGWRuleNode>& Conds) const
{
FString Out;
for (const FTGWRuleNode& N : Conds)
{
if (!Out.IsEmpty()) { Out += TEXT("\n"); }
Out += EvaluateNode(C, N) ? TEXT("[+] ") : TEXT("[-] ");
Out += DescribeNode(C, N);
}
return Out;
}

// ---------------- Haberler ----------------
void UTGWRuleSubsystem::AddNews(FName CountryId, const FString& Text)
{
if (Text.IsEmpty()) { return; }
const FDateTime Now = GetNow();
TArray<FString>& L = News.FindOrAdd(CountryId);
L.Add(FString::Printf(TEXT("%04d-%02d-%02d  %s"), Now.GetYear(), Now.GetMonth(), Now.GetDay(), *Text));
while (L.Num() > 40) { L.RemoveAt(0); }
++Revision;
}

const TArray<FString>& UTGWRuleSubsystem::GetNews(FName CountryId) const
{
static const TArray<FString> Empty;
const TArray<FString>* L = News.Find(CountryId);
return L ? *L : Empty;
}