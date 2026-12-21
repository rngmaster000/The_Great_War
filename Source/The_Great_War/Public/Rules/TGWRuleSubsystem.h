#pragma once
#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "Rules/TGWRuleTypes.h"
#include "TGWRuleSubsystem.generated.h"

class FJsonObject;

// (Ulke, OlayId, GecikmeGun)
DECLARE_MULTICAST_DELEGATE_ThreeParams(FTGWTriggerEventSignature, FName, FName, int32);

// Kosul/Etki motoru + bayraklar + haber akisi. Karar ve olay sistemleri bunu kullanir.
UCLASS()
class THE_GREAT_WAR_API UTGWRuleSubsystem : public UWorldSubsystem
{
GENERATED_BODY()
public:
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

// JSON yardimcilari
static bool LoadJsonFile(const FString& RelPath, TSharedPtr<FJsonObject>& Out, FString& OutError);
static void ParseNodes(const TSharedPtr<FJsonObject>& Obj, const FString& Field, TArray<FTGWRuleNode>& Out);
static bool GetObjectArray(const TSharedPtr<FJsonObject>& O, const FString& Field, TArray<TSharedPtr<FJsonObject>>& Out);
static void GetStringArray(const TSharedPtr<FJsonObject>& O, const FString& Field, TArray<FString>& Out);
static FString GetString(const TSharedPtr<FJsonObject>& O, const FString& Field, const FString& Def = FString());
static double GetNumber(const TSharedPtr<FJsonObject>& O, const FString& Field, double Def);
static bool GetBool(const TSharedPtr<FJsonObject>& O, const FString& Field, bool Def);
static bool ParseDate(const FString& S, FDateTime& Out);

// Kosullar / etkiler
bool Evaluate(FName CountryId, const TArray<FTGWRuleNode>& Conditions) const;
bool EvaluateNode(FName CountryId, const FTGWRuleNode& Node) const;
void Execute(FName CountryId, const TArray<FTGWRuleNode>& Effects);
FString DescribeEffects(FName CountryId, const TArray<FTGWRuleNode>& Effects) const;
FString DescribeConditions(FName CountryId, const TArray<FTGWRuleNode>& Conditions) const;

// Bayraklar
bool HasFlag(FName C, FName Flag) const { const TSet<FName>* S = Flags.Find(C); return S && S->Contains(Flag); }
void SetFlag(FName C, FName Flag) { Flags.FindOrAdd(C).Add(Flag); ++Revision; }
void ClearFlag(FName C, FName Flag) { if (TSet<FName>* S = Flags.Find(C)) { S->Remove(Flag); ++Revision; } }
bool HasGlobalFlag(FName Flag) const { return GlobalFlags.Contains(Flag); }

// Haber akisi
void AddNews(FName CountryId, const FString& Text);
const TArray<FString>& GetNews(FName CountryId) const;

const TArray<FName>& GetActiveCountries() const { return ActiveCountries; }
int32 GetRevision() const { return Revision; }
FDateTime GetNow() const;

FTGWTriggerEventSignature OnTriggerEvent;

private:
FString DescribeNode(FName C, const FTGWRuleNode& N) const;

TArray<FName> ActiveCountries;
TMap<FName, TSet<FName>> Flags;
TSet<FName> GlobalFlags;
TMap<FName, TArray<FString>> News;
int32 Revision = 0;
};