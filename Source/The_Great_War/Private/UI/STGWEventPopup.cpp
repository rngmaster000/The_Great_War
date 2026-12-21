#include "UI/STGWEventPopup.h"
#include "Events/TGWEventSubsystem.h"
#include "Rules/TGWRuleSubsystem.h"
#include "Time/TGWTimeSubsystem.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"

void STGWEventPopup::Construct(const FArguments& InArgs)
{
World = InArgs._World;
const FSlateBrush* White = FCoreStyle::Get().GetBrush("GenericWhiteBox");
ChildSlot
[
SNew(SBorder)
.BorderImage(White)
.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.55f))
.HAlign(HAlign_Center)
.VAlign(VAlign_Center)
[
SNew(SBox).WidthOverride(720.f)
[
SNew(SBorder)
.BorderImage(White)
.BorderBackgroundColor(FLinearColor(0.08f, 0.07f, 0.05f, 0.99f))
.Padding(22.f)
[
SAssignNew(Content, SVerticalBox)
]
]
]
];
}

void STGWEventPopup::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
const UWorld* Wd = World.Get();
const UTGWEventSubsystem* Ev = Wd ? Wd->GetSubsystem<UTGWEventSubsystem>() : nullptr;
if (!Ev) { return; }
if (Ev->GetRevision() != LastRevision)
{
LastRevision = Ev->GetRevision();
Rebuild();
}
}

void STGWEventPopup::Rebuild()
{
if (!Content.IsValid()) { return; }
Content->ClearChildren();
UWorld* Wd = World.Get();
UTGWEventSubsystem* Ev = Wd ? Wd->GetSubsystem<UTGWEventSubsystem>() : nullptr;
UTGWRuleSubsystem* Rule = Wd ? Wd->GetSubsystem<UTGWRuleSubsystem>() : nullptr;
const UTGWTimeSubsystem* Time = Wd ? Wd->GetSubsystem<UTGWTimeSubsystem>() : nullptr;
const FTGWEventDef* E = Ev ? Ev->GetCurrentEvent() : nullptr;
if (!E || !Rule) { return; }

const FName Country = Ev->GetCurrentCountry();
const TWeakObjectPtr<UWorld> WeakW = World;
FString Header = Time ? Time->GetDateString() : FString();
if (Ev->GetPendingCount() > 1) { Header += FString::Printf(TEXT("   (+%d olay daha)"), Ev->GetPendingCount() - 1); }

Content->AddSlot().AutoHeight()
[
SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.7f)).Text(FText::FromString(Header))
];
Content->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 10.f)
[
SNew(STextBlock).AutoWrapText(true).Font(FCoreStyle::GetDefaultFontStyle("Bold", 24))
.ColorAndOpacity(FLinearColor(0.95f, 0.8f, 0.4f)).Text(FText::FromString(E->Title))
];
Content->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
[
SNew(STextBlock).AutoWrapText(true).Font(FCoreStyle::GetDefaultFontStyle("Regular", 15)).Text(FText::FromString(E->Description))
];
for (int32 i = 0; i < E->Options.Num(); ++i)
{
const FTGWEventOption& O = E->Options[i];
const FString Eff = Rule->DescribeEffects(Country, O.Effects);
Content->AddSlot().AutoHeight().Padding(0.f, 4.f)
[
SNew(SButton)
.IsFocusable(false)
.HAlign(HAlign_Left)
.ContentPadding(FMargin(14.f, 8.f))
.OnClicked_Lambda([WeakW, i]() -> FReply
{
if (UWorld* W2 = WeakW.Get())
{
if (UTGWEventSubsystem* E2 = W2->GetSubsystem<UTGWEventSubsystem>()) { E2->ChooseOption(i); }
}
return FReply::Handled();
})
[
SNew(SVerticalBox)
+ SVerticalBox::Slot().AutoHeight()
[
SNew(STextBlock).AutoWrapText(true).Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).Text(FText::FromString(O.Text))
]
+ SVerticalBox::Slot().AutoHeight()
[
SNew(STextBlock).AutoWrapText(true).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
.ColorAndOpacity(FLinearColor(0.5f, 0.95f, 0.6f)).Text(FText::FromString(Eff))
]
]
];
}
}