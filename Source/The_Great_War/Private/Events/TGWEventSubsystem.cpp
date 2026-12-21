#include "Events/TGWEventSubsystem.h"
#include "Rules/TGWRuleSubsystem.h"
#include "Core/TGWPlayerSubsystem.h"
#include "Time/TGWTimeSubsystem.h"
#include "Engine/World.h"
#include "Dom/JsonObject.h"

void UTGWEventSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
Super::Initialize(Collection);
Collection.InitializeDependency<UTGWTimeSubsystem>();
Collection.InitializeDependency<UTGWRuleSubsystem>();
LoadEvents();
if (UTGWRuleSubsystem* R = GetWorld()->GetSubsystem<UTGWRuleSubsystem>())
{
TriggerHandle = R->OnTriggerEvent.AddUObject(this, &UTGWEventSubsystem::HandleTriggerEvent);
}
if (UTGWTimeSubsystem* T = GetWorld()->GetSubsystem<UTGWTimeSubsystem>())
{
DayHandle = T->OnDayPassed.AddUObject(this, &UTGWEventSubsystem::HandleDayPassed);
}
}

void UTGWEventSubsystem::Deinitialize()
{
if (UWorld* W = GetWorld())
{
if (UTGWTimeSubsystem* T = W->GetSubsystem<UTGWTimeSubsystem>()) { T->OnDayPassed.Remove(DayHandle); }
if (UTGWRuleSubsystem* R = W->GetSubsystem<UTGWRuleSubsystem>()) { R->OnTriggerEvent.Remove(TriggerHandle); }
}
Super::Deinitialize();
}

bool UTGWEventSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTGWEventSubsystem::LoadEvents()
{
TSharedPtr<FJsonObject> Root;
if (!UTGWRuleSubsystem::LoadJsonFile(TEXT("Data/Events/events.json"), Root, LoadError))
{
UE_LOG(LogTemp, Warning, TEXT("[TGW] %s"), *LoadError);
return;
}
TArray<TSharedPtr<FJsonObject>> Items;
UTGWRuleSubsystem::GetObjectArray(Root, TEXT("events"), Items);
for (const TSharedPtr<FJsonObject>& O : Items)
{
FTGWEventDef E;
E.Id = FName(*UTGWRuleSubsystem::GetString(O, TEXT("id")));
E.Title = UTGWRuleSubsystem::GetString(O, TEXT("title"));
E.Description = UTGWRuleSubsystem::GetString(O, TEXT("description"));
TArray<FString> Cs;
UTGWRuleSubsystem::GetStringArray(O, TEXT("countries"), Cs);
for (const FString& S : Cs) { E.Countries.Add(FName(*S)); }
FDateTime D;
if (UTGWRuleSubsystem::ParseDate(UTGWRuleSubsystem::GetString(O, TEXT("from")), D)) { E.From = D; }
if (UTGWRuleSubsystem::ParseDate(UTGWRuleSubsystem::GetString(O, TEXT("until")), D)) { E.Until = D; }
E.MtthDays = UTGWRuleSubsystem::GetNumber(O, TEXT("mtth_days"), 0.0);
E.bOnce = UTGWRuleSubsystem::GetBool(O, TEXT("once"), true);
E.bManual = UTGWRuleSubsystem::GetBool(O, TEXT("manual"), false);
E.CooldownDays = FMath::RoundToInt(static_cast<float>(UTGWRuleSubsystem::GetNumber(O, TEXT("cooldown_days"), 365.0)));
UTGWRuleSubsystem::ParseNodes(O, TEXT("trigger"), E.Trigger);
TArray<TSharedPtr<FJsonObject>> Opts;
UTGWRuleSubsystem::GetObjectArray(O, TEXT("options"), Opts);
for (const TSharedPtr<FJsonObject>& OO : Opts)
{
FTGWEventOption Op;
Op.Text = UTGWRuleSubsystem::GetString(OO, TEXT("text"));
Op.AiWeight = static_cast<float>(UTGWRuleSubsystem::GetNumber(OO, TEXT("ai_weight"), 1.0));
UTGWRuleSubsystem::ParseNodes(OO, TEXT("effects"), Op.Effects);
E.Options.Add(Op);
}
if (E.Options.Num() == 0)
{
FTGWEventOption Op;
Op.Text = TEXT("Tamam");
E.Options.Add(Op);
}
if (!E.Id.IsNone()) { Events.Add(E); }
}
}

const FTGWEventDef* UTGWEventSubsystem::FindEvent(FName Id) const
{
for (const FTGWEventDef& E : Events) { if (E.Id == Id) { return &E; } }
return nullptr;
}

bool UTGWEventSubsystem::IsPlayer(FName C) const
{
const UTGWPlayerSubsystem* P = GetWorld()->GetSubsystem<UTGWPlayerSubsystem>();
return P && P->HasPlayerCountry() && P->GetPlayerCountryId() == C;
}

void UTGWEventSubsystem::HandleTriggerEvent(FName C, FName EventId, int32 DelayDays)
{
if (DelayDays <= 0) { FireEvent(C, EventId); return; }
const UTGWTimeSubsystem* T = GetWorld()->GetSubsystem<UTGWTimeSubsystem>();
if (!T) { return; }
FTGWScheduledEvent S;
S.CountryId = C;
S.EventId = EventId;
S.Date = T->GetCurrentDate() + FTimespan::FromDays(DelayDays);
Scheduled.Add(S);
}

void UTGWEventSubsystem::HandleDayPassed(const FDateTime& Date)
{
UTGWRuleSubsystem* R = GetWorld()->GetSubsystem<UTGWRuleSubsystem>();
if (!R) { return; }

// Zamanlanmis (zincir) olaylar
TArray<FTGWScheduledEvent> Due;
for (int32 i = Scheduled.Num() - 1; i >= 0; --i)
{
if (Scheduled[i].Date <= Date) { Due.Add(Scheduled[i]); Scheduled.RemoveAtSwap(i); }
}
for (const FTGWScheduledEvent& S : Due) { FireEvent(S.CountryId, S.EventId); }

// Normal olaylar
for (const FName C : R->GetActiveCountries())
{
for (const FTGWEventDef& E : Events)
{
if (E.bManual) { continue; }
if (E.Countries.Num() > 0 && !E.Countries.Contains(C)) { continue; }
if (Date < E.From || Date > E.Until) { continue; }
const FString Key = MakeKey(C, E.Id);
if (E.bOnce && Fired.Contains(Key)) { continue; }
if (const FDateTime* Next = NextAllowed.Find(Key)) { if (Date < *Next) { continue; } }
if (!R->Evaluate(C, E.Trigger)) { continue; }
if (E.MtthDays > 0.0)
{
const double P = 1.0 - FMath::Exp(-1.0 / E.MtthDays);
if (Rng.FRand() >= static_cast<float>(P)) { continue; }
}
FireEvent(C, E.Id);
}
}
}

void UTGWEventSubsystem::FireEvent(FName C, FName EventId)
{
const FTGWEventDef* E = FindEvent(EventId);
UTGWRuleSubsystem* R = GetWorld()->GetSubsystem<UTGWRuleSubsystem>();
UTGWTimeSubsystem* T = GetWorld()->GetSubsystem<UTGWTimeSubsystem>();
if (!E || !R || !T) { return; }

const FString Key = MakeKey(C, EventId);
Fired.Add(Key);
NextAllowed.Add(Key, T->GetCurrentDate() + FTimespan::FromDays(E->CooldownDays));

if (IsPlayer(C))
{
FTGWPendingEvent P;
P.CountryId = C;
P.EventId = EventId;
Pending.Add(P);
T->SetPaused(true);
++Revision;
return;
}

// Yapay zeka: agirlikli rastgele secenek
float Total = 0.f;
for (const FTGWEventOption& O : E->Options) { Total += FMath::Max(0.f, O.AiWeight); }
int32 Pick = 0;
if (Total > 0.f)
{
float Roll = Rng.FRand() * Total;
for (int32 i = 0; i < E->Options.Num(); ++i)
{
Roll -= FMath::Max(0.f, E->Options[i].AiWeight);
if (Roll <= 0.f) { Pick = i; break; }
}
}
R->Execute(C, E->Options[Pick].Effects);
}

bool UTGWEventSubsystem::ChooseOption(int32 OptionIndex)
{
if (Pending.Num() == 0) { return false; }
const FTGWPendingEvent P = Pending[0];
Pending.RemoveAt(0);
++Revision;
const FTGWEventDef* E = FindEvent(P.EventId);
UTGWRuleSubsystem* R = GetWorld()->GetSubsystem<UTGWRuleSubsystem>();
if (E && R && E->Options.IsValidIndex(OptionIndex))
{
R->AddNews(P.CountryId, FString::Printf(TEXT("Olay: %s - %s"), *E->Title, *E->Options[OptionIndex].Text));
R->Execute(P.CountryId, E->Options[OptionIndex].Effects);
}
return true;
}