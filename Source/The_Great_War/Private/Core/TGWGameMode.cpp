#include "Core/TGWGameMode.h"

#include "Camera/TGWCameraPawn.h"
#include "Core/TGWPlayerController.h"
#include "Engine/World.h"
#include "Map/TGWMapRenderer.h"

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
World->SpawnActor<ATGWMapRenderer>(ATGWMapRenderer::StaticClass(), FTransform::Identity);
}
}
