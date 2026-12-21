#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TGWTimeSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FTGWOnTimeEvent, const FDateTime&);

/** Central game clock. Other systems subscribe to hour/day/month events instead of ticking themselves. */
UCLASS()
class THE_GREAT_WAR_API UTGWTimeSubsystem : public UTickableWorldSubsystem
{
GENERATED_BODY()

public:
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
virtual void Tick(float DeltaTime) override;
virtual TStatId GetStatId() const override;

void TogglePause();
void SetPaused(bool bNewPaused);
void SetSpeed(int32 NewSpeedLevel);
void IncreaseSpeed();
void DecreaseSpeed();
void SetCurrentDate(const FDateTime& NewDate);

bool IsPaused() const { return bPaused; }
int32 GetSpeed() const { return SpeedLevel; }
FDateTime GetCurrentDate() const { return CurrentDate; }
FString GetDateString() const;

FTGWOnTimeEvent OnHourPassed;
FTGWOnTimeEvent OnDayPassed;
FTGWOnTimeEvent OnMonthPassed;

protected:
virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
void AdvanceOneHour();

FDateTime CurrentDate = FDateTime(1912, 1, 1);
bool bPaused = true;
int32 SpeedLevel = 3;
double HourAccumulator = 0.0;

/** Game hours per real second for speed levels 1..5. */
static constexpr double HoursPerSecond[5] = { 1.0, 3.0, 6.0, 12.0, 24.0 };
};
