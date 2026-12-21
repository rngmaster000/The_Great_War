#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "TGWTimeSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FTGWTimeEvent, const FDateTime&);

// Oyun zamani. Sadece PIE / Game dunyalarinda calisir. Oyun duraklatilmis baslar.
UCLASS()
class THE_GREAT_WAR_API UTGWTimeSubsystem : public UTickableWorldSubsystem
{
GENERATED_BODY()

public:
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
virtual void Tick(float DeltaTime) override;
virtual TStatId GetStatId() const override;

void TogglePause() { bPaused = !bPaused; }
void SetPaused(bool bInPaused) { bPaused = bInPaused; }
bool IsPaused() const { return bPaused; }

void SetSpeed(int32 NewSpeed) { Speed = FMath::Clamp(NewSpeed, 1, 5); }
void IncreaseSpeed() { SetSpeed(Speed + 1); }
void DecreaseSpeed() { SetSpeed(Speed - 1); }
int32 GetSpeed() const { return Speed; }

void SetCurrentDate(const FDateTime& NewDate) { CurrentDate = NewDate; HourAccumulator = 0.0; }
const FDateTime& GetCurrentDate() const { return CurrentDate; }
FString GetDateString() const;

FTGWTimeEvent OnHourPassed;
FTGWTimeEvent OnDayPassed;
FTGWTimeEvent OnMonthPassed;

private:
void AdvanceOneHour();

FDateTime CurrentDate;
double HourAccumulator = 0.0;
int32 Speed = 3;
bool bPaused = true;
};