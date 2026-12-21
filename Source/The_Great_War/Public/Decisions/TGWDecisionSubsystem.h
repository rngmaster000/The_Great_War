#pragma once
#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "Rules/TGWRuleTypes.h"
#include "TGWDecisionSubsystem.generated.h"

struct FTGWDecisionCategory
{
FName Id;
FString Name;
};

struct FTGWDecision
{
FName Id;
FName Category;
FString Title;
FString Description;
TArray<FName> Countries;      // bos = herkes
double Cost = 0.0;            // mutlak hazine maliyeti
double CostMonths = 0.0;      // aylik gelirin kati
int32 CooldownDays = 0;
bool bOnce = false;
float AiWeight = 0.f;
TArray<FTGWRuleNode> Visible;
TArray<FTGWRuleNode> Available;
TArray<FTGWRuleNode> AiConditions;
TArray<FTGWRuleNode> Effects;
};

// Kararlar: JSON'dan okunur, oyuncu pencereden uygular, yapay zeka ayda bir deneyebilir.
UCLASS()
class THE_GREAT_WAR_API UTGWDecisionSubsystem : public UWorldSubsystem
{
GENERATED_BODY()
public:
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
virtual void Deinitialize() override;
virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

const TArray<FTGWDecisionCategory>& GetCategories() const { return Categories; }
const TArray<FTGWDecision>& GetDecisions() const { return Decisions; }
const FString& GetLoadError() const { return LoadError; }
int32 GetRevision() const { return Revision; }

bool IsVisible(FName C, const FTGWDecision& D) const;
bool IsAvailable(FName C, const FTGWDecision& D, FString& OutReason) const;
double GetCost(FName C, const FTGWDecision& D) const;
int32 GetCooldownDaysLeft(FName C, const FTGWDecision& D) const;
bool TakeDecision(FName C, FName DecisionId, FString& OutMessage);

private:
void LoadDecisions();
void HandleMonthPassed(const FDateTime& Date);
FString MakeKey(FName C, FName Id) const { return C.ToString() + TEXT(":") + Id.ToString(); }

TArray<FTGWDecisionCategory> Categories;
TArray<FTGWDecision> Decisions;
TMap<FString, FDateTime> CooldownUntil;
TSet<FString> Done;
FString LoadError;
FDelegateHandle MonthHandle;
FRandomStream Rng = FRandomStream(1913);
int32 Revision = 0;
};