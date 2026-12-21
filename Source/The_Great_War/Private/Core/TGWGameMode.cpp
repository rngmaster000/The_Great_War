#include "Core/TGWGameMode.h"
#include "Core/TGWPlayerController.h"
#include "Camera/TGWCameraPawn.h"
#include "Map/TGWMapRenderer.h"
#include "Engine/World.h"

ATGWGameMode::ATGWGameMode()
{
DefaultPawnClass = ATGWCameraPawn::StaticClass();
PlayerControllerClass = ATGWPlayerController::StaticClass();
}

void ATGWGameMode::BeginPlay()
{
Super::BeginPlay();

if (UWorld* World = GetWorld())
{
FActorSpawnParameters Params;
Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
World->SpawnActor<ATGWMapRenderer>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
}
}