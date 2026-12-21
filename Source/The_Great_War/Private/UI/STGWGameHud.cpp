#include "UI/STGWGameHud.h"
#include "Core/TGWPlayerSubsystem.h"
#include "Map/TGWMapSubsystem.h"
#include "Economy/TGWEconomySubsystem.h"
#include "Time/TGWTimeSubsystem.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"

namespace
{
UTGWTimeSubsystem* GetTime(const TWeakObjectPtr<UWorld>& W)
{
UWorld* P = W.Get();
return P ? P->GetSubsystem<UTGWTimeSubsystem>() : nullptr;
}
UTGWMapSubsystem* GetMap(const TWeakObjectPtr<UWorld>& W)
{
UWorld* P = W.Get();
return P ? P->GetSubsystem<UTGWMapSubsystem>() : nullptr;
}
UTGWEconomySubsystem* GetEcon(const TWeakObjectPtr<UWorld>& W)
{
UWorld* P = W.Get();
return P ? P->GetSubsystem<UTGWEconomySubsystem>() : nullptr;
}
UTGWPlayerSubsystem* GetPlayer(const TWeakObjectPtr<UWorld>& W)
{
UWorld* P = W.Get();
return P ? P->GetSubsystem<UTGWPlayerSubsystem>() : nullptr;
}
}

void STGWGameHud::Construct(const FArguments& InArgs)
{
World = InArgs._World;
OnOpenCabinet = InArgs._OnOpenCabinet;       // TGW_V010_HUD_C1
OnOpenDecisions = InArgs._OnOpenDecisions;
const TWeakObjectPtr<UWorld> W = World;

SetVisibility(EVisibility::SelfHitTestInvisible);

const FSlateBrush* White = FCoreStyle::Get().GetBrush("GenericWhiteBox");

// Oyuncu ulkesi (HUD oyun basladiktan sonra olusturulur)
FString CountryName = TEXT("?");
FColor CountryColor = FColor(120, 120, 120);
if (UTGWPlayerSubsystem* PlayerSub = GetPlayer(W))
{
if (UTGWMapSubsystem* Map = GetMap(W))
{
if (const FTGWCountry* C = Map->FindCountry(PlayerSub->GetPlayerCountryId()))
{
CountryName = C->Name;
CountryColor = C->Color;
}
}
}

auto MakeSpeedButton = [W](int32 SpeedValue) -> TSharedRef<SWidget>
{
return SNew(SButton)
.IsFocusable(false)
.ContentPadding(FMargin(10.f, 3.f))
.OnClicked_Lambda([W, SpeedValue]() -> FReply
{
if (UTGWTimeSubsystem* T = GetTime(W)) { T->SetSpeed(SpeedValue); }
return FReply::Handled();
})
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
.Text_Lambda([W, SpeedValue]() -> FText
{
const UTGWTimeSubsystem* T = GetTime(W);
if (T && T->GetSpeed() == SpeedValue)
{
return FText::FromString(FString::Printf(TEXT("[%d]"), SpeedValue));
}
return FText::AsNumber(SpeedValue);
})
];
};

auto MakeTaxButton = [W](const FString& Label, float Delta) -> TSharedRef<SWidget>
{
return SNew(SButton)
.IsFocusable(false)
.ContentPadding(FMargin(10.f, 3.f))
.OnClicked_Lambda([W, Delta]() -> FReply
{
UTGWEconomySubsystem* E = GetEcon(W);
UTGWPlayerSubsystem* P = GetPlayer(W);
if (E && P) { E->AdjustTaxRate(P->GetPlayerCountryId(), Delta); }
return FReply::Handled();
})
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
.Text(FText::FromString(Label))
];
};

// ---------------- Ust cubuk ----------------
TSharedRef<SWidget> TopBar =
SNew(SBorder)
.BorderImage(White)
.BorderBackgroundColor(FLinearColor(0.03f, 0.04f, 0.07f, 0.92f))
.Padding(FMargin(12.f, 6.f))
[
SNew(SHorizontalBox)
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
[
SNew(SBox).WidthOverride(22.f).HeightOverride(22.f)
[
SNew(SBorder)
.BorderImage(White)
.BorderBackgroundColor(FLinearColor::FromSRGBColor(CountryColor))
]
]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 24.f, 0.f)
[
SNew(STextBlock)
.Text(FText::FromString(CountryName))
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
.Text_Lambda([W]() -> FText
{
const UTGWEconomySubsystem* E = GetEcon(W);
const UTGWPlayerSubsystem* P = GetPlayer(W);
if (!E || !P) { return FText::GetEmpty(); }
const FTGWCountryEconomy* C = E->GetCountryEconomy(P->GetPlayerCountryId());
if (!C) { return FText::GetEmpty(); }
return FText::FromString(FString::Printf(TEXT("Hazine: %.0f   Ayl\u0131k: %+.1f"), C->Treasury, C->GetNet()));
})
]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
[
SNew(SButton)
.IsFocusable(false)
.ContentPadding(FMargin(12.f, 3.f))
.OnClicked_Lambda([this]() -> FReply
{
ToggleBudget();
return FReply::Handled();
})
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
.Text(FText::FromString(TEXT("B\u00FCt\u00E7e (B)")))
]
]
// TGW_V010_HUD_C2
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
[
SNew(SButton)
.IsFocusable(false)
.ContentPadding(FMargin(12.f, 3.f))
.OnClicked_Lambda([this]() -> FReply { OnOpenCabinet.ExecuteIfBound(); return FReply::Handled(); })
[
SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).Text(FText::FromString(TEXT("Kabine (C)")))
]
]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
[
SNew(SButton)
.IsFocusable(false)
.ContentPadding(FMargin(12.f, 3.f))
.OnClicked_Lambda([this]() -> FReply { OnOpenDecisions.ExecuteIfBound(); return FReply::Handled(); })
[
SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).Text(FText::FromString(TEXT("Kararlar (K)")))
]
]
+ SHorizontalBox::Slot().FillWidth(1.f)
[
SNew(SSpacer)
]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 16.f, 0.f)
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
.Text_Lambda([W]() -> FText
{
const UTGWTimeSubsystem* T = GetTime(W);
if (!T) { return FText::GetEmpty(); }
FString S = T->GetDateString();
if (T->IsPaused()) { S += TEXT("   [DURAKLATILDI]"); }
return FText::FromString(S);
})
]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
[
SNew(SButton)
.IsFocusable(false)
.ContentPadding(FMargin(12.f, 3.f))
.OnClicked_Lambda([W]() -> FReply
{
if (UTGWTimeSubsystem* T = GetTime(W)) { T->TogglePause(); }
return FReply::Handled();
})
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
.Text_Lambda([W]() -> FText
{
const UTGWTimeSubsystem* T = GetTime(W);
return FText::FromString((T && T->IsPaused()) ? TEXT("Oynat") : TEXT("Duraklat"));
})
]
]
+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)[ MakeSpeedButton(1) ]
+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)[ MakeSpeedButton(2) ]
+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)[ MakeSpeedButton(3) ]
+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)[ MakeSpeedButton(4) ]
+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)[ MakeSpeedButton(5) ]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(20.f, 0.f, 0.f, 0.f)
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
.ColorAndOpacity(FLinearColor(0.4f, 1.f, 0.4f))
.Text_Lambda([this]() -> FText
{
return FText::FromString(FString::Printf(TEXT("FPS: %.0f"), Fps));
})
]
];

// ---------------- Secili bolge paneli ----------------
TSharedRef<SWidget> ProvincePanel =
SNew(SBox)
.WidthOverride(320.f)
.Visibility_Lambda([W]() -> EVisibility
{
const UTGWMapSubsystem* Map = GetMap(W);
if (Map && Map->FindProvince(Map->GetSelectedProvinceId()))
{
return EVisibility::Visible;
}
return EVisibility::Collapsed;
})
[
SNew(SBorder)
.BorderImage(White)
.BorderBackgroundColor(FLinearColor(0.03f, 0.04f, 0.07f, 0.90f))
.Padding(14.f)
[
SNew(STextBlock)
.AutoWrapText(true)
.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
.Text_Lambda([W]() -> FText
{
const UTGWMapSubsystem* Map = GetMap(W);
if (!Map) { return FText::GetEmpty(); }
const FTGWProvince* P = Map->FindProvince(Map->GetSelectedProvinceId());
if (!P) { return FText::GetEmpty(); }

const FTGWCountry* OwnerCountry = Map->FindCountry(P->OwnerId);
FString Out = FString::Printf(TEXT("%s\nSahibi: %s\nN\u00FCfus: %d bin"),
*P->Name, OwnerCountry ? *OwnerCountry->Name : TEXT("?"), P->PopulationK);

if (const UTGWEconomySubsystem* E = GetEcon(W))
{
Out += FString::Printf(TEXT("\nAyl\u0131k vergi: %.1f"), E->GetProvinceMonthlyTax(*P));
}
return FText::FromString(Out);
})
]
];

// ---------------- Butce penceresi ----------------
TSharedRef<SWidget> BudgetWindow =
SNew(SBox)
.WidthOverride(520.f)
.Visibility_Lambda([this]() -> EVisibility
{
return bBudgetOpen ? EVisibility::Visible : EVisibility::Collapsed;
})
[
SNew(SBorder)
.BorderImage(White)
.BorderBackgroundColor(FLinearColor(0.05f, 0.06f, 0.10f, 0.97f))
.Padding(18.f)
[
SNew(SVerticalBox)
+ SVerticalBox::Slot().AutoHeight()
[
SNew(SHorizontalBox)
+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20))
.ColorAndOpacity(FLinearColor(0.95f, 0.8f, 0.4f))
.Text(FText::FromString(TEXT("Devlet B\u00FCt\u00E7esi")))
]
+ SHorizontalBox::Slot().AutoWidth()
[
SNew(SButton)
.IsFocusable(false)
.ContentPadding(FMargin(12.f, 3.f))
.OnClicked_Lambda([this]() -> FReply
{
bBudgetOpen = false;
return FReply::Handled();
})
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
.Text(FText::FromString(TEXT("Kapat")))
]
]
]
+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f)
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Regular", 15))
.Text_Lambda([W]() -> FText
{
const UTGWEconomySubsystem* E = GetEcon(W);
const UTGWPlayerSubsystem* P = GetPlayer(W);
if (!E || !P) { return FText::GetEmpty(); }
const FTGWCountryEconomy* C = E->GetCountryEconomy(P->GetPlayerCountryId());
if (!C) { return FText::GetEmpty(); }
return FText::FromString(FString::Printf(
TEXT("N\u00FCfus: %d bin\n\nVergi gelirleri: %.1f\nAskeri giderler: %.1f\n\u0130dari giderler: %.1f\nBor\u00E7 faizi: %.1f\n------------------------------\nAyl\u0131k net: %+.1f\n\nHazine: %.0f\nBor\u00E7: %.0f"),
C->PopulationK, C->MonthlyIncome, C->MilitaryExpense, C->AdminExpense, C->InterestExpense,
C->GetNet(), C->Treasury, C->Debt));
})
]
+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)
[
SNew(SHorizontalBox)
+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
.Text_Lambda([W]() -> FText
{
const UTGWEconomySubsystem* E = GetEcon(W);
const UTGWPlayerSubsystem* P = GetPlayer(W);
const FTGWCountryEconomy* C = (E && P) ? E->GetCountryEconomy(P->GetPlayerCountryId()) : nullptr;
const int32 Pct = C ? FMath::RoundToInt(C->TaxRate * 100.f) : 0;
return FText::FromString(FString::Printf(TEXT("Vergi oran\u0131: %%%d"), Pct));
})
]
+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)[ MakeTaxButton(TEXT("-5"), -0.05f) ]
+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)[ MakeTaxButton(TEXT("-1"), -0.01f) ]
+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)[ MakeTaxButton(TEXT("+1"), 0.01f) ]
+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)[ MakeTaxButton(TEXT("+5"), 0.05f) ]
]
+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)
[
SNew(SButton)
.IsFocusable(false)
.HAlign(HAlign_Center)
.ContentPadding(FMargin(12.f, 6.f))
.OnClicked_Lambda([W]() -> FReply
{
UTGWEconomySubsystem* E = GetEcon(W);
UTGWPlayerSubsystem* P = GetPlayer(W);
if (E && P)
{
const FTGWCountryEconomy* C = E->GetCountryEconomy(P->GetPlayerCountryId());
if (C) { E->SetAutomated(P->GetPlayerCountryId(), !C->bAutomated); }
}
return FReply::Handled();
})
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
.Text_Lambda([W]() -> FText
{
const UTGWEconomySubsystem* E = GetEcon(W);
const UTGWPlayerSubsystem* P = GetPlayer(W);
const FTGWCountryEconomy* C = (E && P) ? E->GetCountryEconomy(P->GetPlayerCountryId()) : nullptr;
const bool bOn = C && C->bAutomated;
return FText::FromString(bOn
? TEXT("Ekonomi Bakanl\u0131\u011F\u0131na Devret: A\u00C7IK")
: TEXT("Ekonomi Bakanl\u0131\u011F\u0131na Devret: KAPALI"));
})
]
]
+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
[
SNew(STextBlock)
.AutoWrapText(true)
.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
.ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.7f))
.Text(FText::FromString(TEXT("Devredilince bakanl\u0131k her ay vergiyi 1 puan ayarlayarak b\u00FCt\u00E7eyi dengeler. Hazine biterse devlet otomatik bor\u00E7lan\u0131r.")))
]
]
];

TSharedRef<SWidget> Hint =
SNew(STextBlock)
.Visibility(EVisibility::HitTestInvisible)
.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
.ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.7f))
.Text(FText::FromString(TEXT("Sol t\u0131k: se\u00E7 | S\u00FCr\u00FCkle: kayd\u0131r | Tekerlek: yak\u0131nla\u015F | Sa\u011F t\u0131k: se\u00E7imi kald\u0131r | Bo\u015Fluk: duraklat | B: b\u00FCt\u00E7e | C: kabine | K: kararlar")));

ChildSlot
[
SNew(SOverlay)
.Visibility(EVisibility::SelfHitTestInvisible)
+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Top)
[
TopBar
]
+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(16.f)
[
ProvincePanel
]
+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(16.f)
[
Hint
]
+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
[
BudgetWindow
]
];
}

FReply STGWGameHud::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
// Arayuzun uzerine tiklamak haritaya "gecmesin"
return FReply::Handled();
}