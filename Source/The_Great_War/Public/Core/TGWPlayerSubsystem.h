#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TGWPlayerSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FTGWOnPlayerCountrySelected, FName);

// Oyuncunun sectigi ulkeyi tutar.
UCLASS()
class THE_GREAT_WAR_API UTGWPlayerSubsystem : public UWorldSubsystem
{
GENERATED_BODY()

public:
FName GetPlayerCountryId() const { return PlayerCountryId; }
bool HasPlayerCountry() const { return !PlayerCountryId.IsNone(); }

void SetPlayerCountry(FName CountryId)
{
PlayerCountryId = CountryId;
OnPlayerCountrySelected.Broadcast(CountryId);
}

FTGWOnPlayerCountrySelected OnPlayerCountrySelected;

private:
FName PlayerCountryId;
};