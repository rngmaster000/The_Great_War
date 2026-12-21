#pragma once
#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "Rules/TGWRuleTypes.h"
#include "TGWEventSubsystem.generated.h"

struct FTGWEventOption
{
FString Text;
float AiWeight = 1.f;
TArray<FTGWRuleNode> Effects;
};

struct FTGWEventDef
{
FName Id;
FString Title;
FString Description;
TArray<FName> Countries;        // bos = herkes
FDateTime From = FDateTime(0);
FDateTime Until = FDateTime::MaxValue();
double MtthDays = 0.0;          // ortalama beklenen gun (0 = kosullar saglaninca hemen)
bool bOnce = true;
bool bManual = false;           // sadece trigger_event ile tetiklenir
int32 CooldownDays = 365;
TArray<FTGWRuleNode> Trigger;
TArray<FTGWEventOption> Options;
};

struct FTGWPendingEvent
{
FName CountryId;
FName EventId;
};

struct FTGWScheduledEvent
{
FName CountryId;
FName EventId;
FDateTime Date;
};

// Olaylar: gunluk kontrol, oyuncuya popup, yapay zekaya otomatik secim, zincir olaylar.
UCLASS()
class THE_GREAT_WAR_API UTGWEventSubsystem : public UWorldSubsystem
{
GENERATED_BODY()
public:
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
virtual void Deinitialize() override;
virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

bool HasPendingForPlayer() const { return Pending.Num() > 0; }
int32 GetPendingCount() const { return Pending.Num(); }
const FTGWEventDef* GetCurrentEvent() const { return Pending.Num() > 0 ? FindEvent(Pending[0].EventId) : nullptr; }
FName GetCurrentCountry() const { return Pending.Num() > 0 ? Pending[0].CountryId : NAME_None; }
bool ChooseOption(int32 OptionIndex);
int32 GetRevision() const { return Revision; }
const FString& GetLoadError() const { return LoadError; }

private:
void LoadEvents();
void HandleDayPassed(const FDateTime& Date);
void HandleTriggerEvent(FName C, FName EventId, int32 DelayDays);
void FireEvent(FName C, FName EventId);
const FTGWEventDef* FindEvent(FName Id) const;
bool IsPlayer(FName C) const;
FString MakeKey(FName C, FName Id) const { return C.ToString() + TEXT(":") + Id.ToString(); }

TArray<FTGWEventDef> Events;
TArray<FTGWPendingEvent> Pending;
TArray<FTGWScheduledEvent> Scheduled;
TSet<FString> Fired;
TMap<FString, FDateTime> NextAllowed;
FString LoadError;
FDelegateHandle DayHandle;
FDelegateHandle TriggerHandle;
FRandomStream Rng = FRandomStream(1914);
int32 Revision = 0;
};