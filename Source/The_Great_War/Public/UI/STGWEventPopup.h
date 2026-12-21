#pragma once
#include "CoreMinimal.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SBoxPanel.h"

class UWorld;

// Olay penceresi: sirada bekleyen ilk olayi gosterir, secenek secilince siradakine gecer
class STGWEventPopup : public SCompoundWidget
{
public:
SLATE_BEGIN_ARGS(STGWEventPopup) {}
SLATE_ARGUMENT(TWeakObjectPtr<UWorld>, World)
SLATE_END_ARGS()

void Construct(const FArguments& InArgs);
virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }

private:
void Rebuild();

TWeakObjectPtr<UWorld> World;
TSharedPtr<SVerticalBox> Content;
int32 LastRevision = -1;
};