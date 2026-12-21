#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"

class UTGWCabinetSubsystem;
class SBox;

// Kabine penceresi. "C" tusuyla acilir/kapanir. Icerik, kabine verisi degistikce Tick icinde yeniden kurulur.
class STGWCabinetWindow : public SCompoundWidget
{
public:
SLATE_BEGIN_ARGS(STGWCabinetWindow) {}
SLATE_ARGUMENT(TWeakObjectPtr<UWorld>, World)
SLATE_END_ARGS()

void Construct(const FArguments& InArgs);
virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }

void Open();
void Close();
bool IsOpen() const { return bOpen; }

private:
UTGWCabinetSubsystem* GetCabinetSub() const;
FName GetPlayerCountry() const;
int32 ComputeKey() const;
void Rebuild();

FReply OnCloseClicked();
FReply OnSelectMinistry(FName MinistryId);
FReply OnToggleAuto(FName MinistryId);
FReply OnAppoint(FName MinistryId, int32 CandidateIndex);
FReply OnPickChoice(int32 AgendaIndex, int32 ChoiceIndex);

TWeakObjectPtr<UWorld> World;
TSharedPtr<SBox> ContentBox;
FName SelectedMinistry;
FString LastMessage;
int32 LastKey = -1;
bool bDirty = true;
bool bOpen = false;
};