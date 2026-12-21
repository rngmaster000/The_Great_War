#include "Time/TGWTimeSubsystem.h"

#include "Engine/World.h"

void UTGWTimeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
Super::Initialize(Collection);
bPaused = true;
}

bool UTGWTimeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UTGWTimeSubsystem::GetStatId() const
{
RETURN_QUICK_DECLARE_CYCLE_STAT(UTGWTimeSubsystem, STATGROUP_Tickables);
}

void UTGWTimeSubsystem::Tick(float DeltaTime)
{
Super::Tick(DeltaTime);

if (bPaused)
{
return;
}

HourAccumulator += static_cast<double>(DeltaTime) * HoursPerSecond[SpeedLevel - 1];

// Safety cap so a long frame never fast-forwards the game.
HourAccumulator = FMath::Min(HourAccumulator, 48.0);

while (HourAccumulator >= 1.0)
{
HourAccumulator -= 1.0;
AdvanceOneHour();
}
}

void UTGWTimeSubsystem::AdvanceOneHour()
{
const FDateTime Old = CurrentDate;
CurrentDate += FTimespan::FromHours(1.0);

OnHourPassed.Broadcast(CurrentDate);

if (CurrentDate.GetDay() != Old.GetDay())
{
OnDayPassed.Broadcast(CurrentDate);

if (CurrentDate.GetMonth() != Old.GetMonth())
{
OnMonthPassed.Broadcast(CurrentDate);
}
}
}

void UTGWTimeSubsystem::TogglePause()
{
bPaused = !bPaused;
}

void UTGWTimeSubsystem::SetPaused(bool bNewPaused)
{
bPaused = bNewPaused;
}

void UTGWTimeSubsystem::SetSpeed(int32 NewSpeedLevel)
{
SpeedLevel = FMath::Clamp(NewSpeedLevel, 1, 5);
}

void UTGWTimeSubsystem::IncreaseSpeed()
{
SetSpeed(SpeedLevel + 1);
}

void UTGWTimeSubsystem::DecreaseSpeed()
{
SetSpeed(SpeedLevel - 1);
}

void UTGWTimeSubsystem::SetCurrentDate(const FDateTime& NewDate)
{
CurrentDate = NewDate;
HourAccumulator = 0.0;
}

FString UTGWTimeSubsystem::GetDateString() const
{
return FString::Printf(TEXT("%02d.%02d.%04d %02d:00"),
CurrentDate.GetDay(), CurrentDate.GetMonth(), CurrentDate.GetYear(), CurrentDate.GetHour());
}
