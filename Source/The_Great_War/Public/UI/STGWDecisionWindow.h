#pragma once
#include "CoreMinimal.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SBoxPanel.h"

class UWorld;

// Kararlar penceresi: kategori sekmeleri, karar kartlari, haber akisi
class STGWDecisionWindow : public SCompoundWidget
{
public:
SLATE_BEGIN_ARGS(STGWDecisionWindow) {}
SLATE_ARGUMENT(TWeakObjectPtr<UWorld>, World)
SLATE_END_ARGS()

void Construct(const FArguments& InArgs);
void Open();
void Close();
bool IsOpen() const { return bOpen; }

virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }

private:
void Rebuild();
int64 ComputeKey() const;

TWeakObjectPtr<UWorld> World;
TSharedPtr<SHorizontalBox> CategoryBar;
TSharedPtr<SVerticalBox> List;
FName SelectedCategory;
bool bOpen = false;
bool bDirty = true;
int64 LastKey = -1;
};