#include "Time/TGWTimeSubsystem.h"
#include "Engine/World.h"
#include "Stats/Stats.h"

namespace
{
// Hiz 1..5 icin: gercek saniye basina oyun saati
const double HoursPerSecond[5] = { 1.0, 3.0, 6.0, 12.0, 24.0 };
}

void UTGWTimeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
Super::Initialize(Collection);
CurrentDate = FDateTime(1912, 1, 1);
HourAccumulator = 0.0;
Speed = 3;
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
if (bPaused)
{
return;
}

HourAccumulator += HoursPerSecond[Speed - 1] * DeltaTime;

int32 Guard = 0;
while (HourAccumulator >= 1.0 && Guard < 96)
{
HourAccumulator -= 1.0;
++Guard;
AdvanceOneHour();
}
if (Guard >= 96)
{
HourAccumulator = 0.0; // cok yavas kare: birikmeyi at
}
}

void UTGWTimeSubsystem::AdvanceOneHour()
{
const FDateTime Prev = CurrentDate;
CurrentDate += FTimespan::FromHours(1.0);

OnHourPassed.Broadcast(CurrentDate);

if (CurrentDate.GetDay() != Prev.GetDay())
{
OnDayPassed.Broadcast(CurrentDate);
if (CurrentDate.GetMonth() != Prev.GetMonth())
{
OnMonthPassed.Broadcast(CurrentDate);
}
}
}

FString UTGWTimeSubsystem::GetDateString() const
{
static const TCHAR* Months[12] =
{
TEXT("Ocak"), TEXT("\u015Eubat"), TEXT("Mart"), TEXT("Nisan"), TEXT("May\u0131s"), TEXT("Haziran"),
TEXT("Temmuz"), TEXT("A\u011Fustos"), TEXT("Eyl\u00FCl"), TEXT("Ekim"), TEXT("Kas\u0131m"), TEXT("Aral\u0131k")
};
const int32 M = FMath::Clamp(CurrentDate.GetMonth(), 1, 12) - 1;
return FString::Printf(TEXT("%d %s %d"), CurrentDate.GetDay(), Months[M], CurrentDate.GetYear());
}