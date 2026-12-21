#include "Core/TGWGameMode.h"

#include "Camera/TGWCameraPawn.h"
#include "Core/TGWPlayerController.h"

ATGWGameMode::ATGWGameMode()
{
DefaultPawnClass = ATGWCameraPawn::StaticClass();
PlayerControllerClass = ATGWPlayerController::StaticClass();
}
