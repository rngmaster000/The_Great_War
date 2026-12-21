#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"

class UTGWMapSubsystem;

DECLARE_DELEGATE_OneParam(FTGWOnCountryAction, FName);

// Ulke secme paneli (saf C++ Slate)
class STGWCountrySelect : public SCompoundWidget
{
public:
SLATE_BEGIN_ARGS(STGWCountrySelect) {}
SLATE_ARGUMENT(TWeakObjectPtr<UTGWMapSubsystem>, MapSubsystem)
SLATE_ARGUMENT(FString, DateText)
SLATE_EVENT(FTGWOnCountryAction, OnCountryHighlighted)
SLATE_EVENT(FTGWOnCountryAction, OnStartGame)
SLATE_END_ARGS()

void Construct(const FArguments& InArgs);

// Disaridan (ornegin haritaya tiklayinca) ulke sec
void SelectCountry(FName CountryId);

virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
FReply HandleCountryClicked(FName CountryId);
FReply HandleStartClicked();
FText GetInfoText() const;
FText GetStartButtonText() const;
bool IsStartEnabled() const { return !SelectedCountryId.IsNone(); }

TWeakObjectPtr<UTGWMapSubsystem> MapSubsystem;
FTGWOnCountryAction OnCountryHighlighted;
FTGWOnCountryAction OnStartGame;
FName SelectedCountryId;
};