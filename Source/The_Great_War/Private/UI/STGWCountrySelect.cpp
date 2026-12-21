#include "UI/STGWCountrySelect.h"
#include "Map/TGWMapSubsystem.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"

void STGWCountrySelect::Construct(const FArguments& InArgs)
{
MapSubsystem = InArgs._MapSubsystem;
OnCountryHighlighted = InArgs._OnCountryHighlighted;
OnStartGame = InArgs._OnStartGame;

SetVisibility(EVisibility::SelfHitTestInvisible);

const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("GenericWhiteBox");

TSharedRef<SVerticalBox> CountryList = SNew(SVerticalBox);
if (UTGWMapSubsystem* Map = MapSubsystem.Get())
{
for (const FTGWCountry& Country : Map->GetCountries())
{
			if (!Country.bPlayable) { continue; }
CountryList->AddSlot()
.AutoHeight()
.Padding(0.f, 3.f)
[
SNew(SButton)
.OnClicked(this, &STGWCountrySelect::HandleCountryClicked, Country.Id)
[
SNew(SHorizontalBox)
+ SHorizontalBox::Slot()
.AutoWidth()
.VAlign(VAlign_Center)
.Padding(8.f, 6.f)
[
SNew(SBox)
.WidthOverride(26.f)
.HeightOverride(26.f)
[
SNew(SBorder)
.BorderImage(WhiteBrush)
.BorderBackgroundColor(FLinearColor::FromSRGBColor(Country.Color))
]
]
+ SHorizontalBox::Slot()
.FillWidth(1.f)
.VAlign(VAlign_Center)
.Padding(8.f, 6.f)
[
SNew(STextBlock)
.Text(FText::FromString(Country.Name))
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
]
]
];
}
}

ChildSlot
[
SNew(SHorizontalBox)
.Visibility(EVisibility::SelfHitTestInvisible)
+ SHorizontalBox::Slot()
.AutoWidth()
.Padding(24.f, 24.f, 0.f, 24.f)
[
SNew(SBox)
.WidthOverride(430.f)
[
SNew(SBorder)
.BorderImage(WhiteBrush)
.BorderBackgroundColor(FLinearColor(0.03f, 0.04f, 0.07f, 0.88f))
.Padding(18.f)
[
SNew(SVerticalBox)
+ SVerticalBox::Slot()
.AutoHeight()
[
SNew(STextBlock)
.Text(FText::FromString(TEXT("THE GREAT WAR")))
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 28))
.ColorAndOpacity(FLinearColor(0.95f, 0.8f, 0.4f))
]
+ SVerticalBox::Slot()
.AutoHeight()
.Padding(0.f, 4.f)
[
SNew(STextBlock)
.Text(FText::FromString(FString::Printf(TEXT("\u00DClke Se\u00E7imi  |  Ba\u015Flang\u0131\u00E7: %s"), *InArgs._DateText)))
.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
]
+ SVerticalBox::Slot()
.AutoHeight()
.Padding(0.f, 12.f)
[
CountryList
]
+ SVerticalBox::Slot()
.FillHeight(1.f)
.Padding(0.f, 8.f)
[
SNew(STextBlock)
.Text(this, &STGWCountrySelect::GetInfoText)
.AutoWrapText(true)
.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
]
+ SVerticalBox::Slot()
.AutoHeight()
[
SNew(SButton)
.HAlign(HAlign_Center)
.ContentPadding(FMargin(12.f, 10.f))
.IsEnabled(this, &STGWCountrySelect::IsStartEnabled)
.OnClicked(this, &STGWCountrySelect::HandleStartClicked)
[
SNew(STextBlock)
.Text(this, &STGWCountrySelect::GetStartButtonText)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
]
]
]
]
]
];
}

void STGWCountrySelect::SelectCountry(FName CountryId)
{
SelectedCountryId = CountryId;
OnCountryHighlighted.ExecuteIfBound(CountryId);
}

FReply STGWCountrySelect::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
// Panelin uzerine tiklamak haritaya "gecmesin"
return FReply::Handled();
}

FReply STGWCountrySelect::HandleCountryClicked(FName CountryId)
{
SelectCountry(CountryId);
return FReply::Handled();
}

FReply STGWCountrySelect::HandleStartClicked()
{
if (!SelectedCountryId.IsNone())
{
OnStartGame.ExecuteIfBound(SelectedCountryId);
}
return FReply::Handled();
}

FText STGWCountrySelect::GetInfoText() const
{
UTGWMapSubsystem* Map = MapSubsystem.Get();
if (!Map || SelectedCountryId.IsNone())
{
return FText::FromString(TEXT("Bir \u00FClke se\u00E7in veya haritada bir b\u00F6lgeye t\u0131klay\u0131n."));
}

const FTGWCountry* C = Map->FindCountry(SelectedCountryId);
if (!C)
{
return FText::GetEmpty();
}

return FText::FromString(FString::Printf(
TEXT("%s\n\nZorluk: %s\nB\u00F6lge say\u0131s\u0131: %d\n\n%s"),
*C->Name, *C->Difficulty, Map->CountProvincesOf(C->Id), *C->Description));
}

FText STGWCountrySelect::GetStartButtonText() const
{
UTGWMapSubsystem* Map = MapSubsystem.Get();
if (Map && !SelectedCountryId.IsNone())
{
if (const FTGWCountry* C = Map->FindCountry(SelectedCountryId))
{
return FText::FromString(FString::Printf(TEXT("%s ile Ba\u015Fla"), *C->Name));
}
}
return FText::FromString(TEXT("Bir \u00DClke Se\u00E7in"));
}