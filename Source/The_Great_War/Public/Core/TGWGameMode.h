#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TGWGameMode.generated.h"

UCLASS()
class THE_GREAT_WAR_API ATGWGameMode : public AGameModeBase
{
GENERATED_BODY()

public:
ATGWGameMode();

protected:
virtual void BeginPlay() override;
};
