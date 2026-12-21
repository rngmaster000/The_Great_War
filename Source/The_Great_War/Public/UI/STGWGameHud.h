#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"

class UWorld;

// Oyun ici arayuz: ust cubuk, secili bolge paneli, butce penceresi, kontrol ipucu
class STGWGameHud : public SCompoundWidget
{
public:
SLATE_BEGIN_ARGS(STGWGameHud) {}
SLATE_ARGUMENT(TWeakObjectPtr<UWorld>, World)
SLATE_EVENT(FSimpleDelegate, OnOpenCabinet)    // TGW_V010_HUD_H1
SLATE_EVENT(FSimpleDelegate, OnOpenDecisions)
SLATE_END_ARGS()

void Construct(const FArguments& InArgs);
void SetFps(float InFps) { Fps = InFps; }
void ToggleBudget() { bBudgetOpen = !bBudgetOpen; }
bool IsBudgetOpen() const { return bBudgetOpen; }

virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
TWeakObjectPtr<UWorld> World;
float Fps = 0.f;
bool bBudgetOpen = false;
FSimpleDelegate OnOpenCabinet;    // TGW_V010_HUD_H2
FSimpleDelegate OnOpenDecisions;
};