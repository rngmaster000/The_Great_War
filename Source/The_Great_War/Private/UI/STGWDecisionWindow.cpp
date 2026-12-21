#include "UI/STGWDecisionWindow.h"
#include "Core/TGWPlayerSubsystem.h"
#include "Decisions/TGWDecisionSubsystem.h"
#include "Rules/TGWRuleSubsystem.h"
#include "Economy/TGWEconomySubsystem.h"
#include "Time/TGWTimeSubsystem.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"

void STGWDecisionWindow::Construct(const FArguments& InArgs)
{
World = InArgs._World;
const TWeakObjectPtr<UWorld> W = World;
SetVisibility(EVisibility::Collapsed);
const FSlateBrush* White = FCoreStyle::Get().GetBrush("GenericWhiteBox");

ChildSlot
[
SNew(SBorder)
.BorderImage(White)
.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.45f))
.HAlign(HAlign_Center)
.VAlign(VAlign_Center)
[
SNew(SBox).WidthOverride(980.f).HeightOverride(640.f)
[
SNew(SBorder)
.BorderImage(White)
.BorderBackgroundColor(FLinearColor(0.05f, 0.06f, 0.10f, 0.98f))
.Padding(16.f)
[
SNew(SVerticalBox)
+ SVerticalBox::Slot().AutoHeight()
[
SNew(SHorizontalBox)
+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
[
SNew(STextBlock)
.Font(FCoreStyle::GetDefaultFontStyle("Bold", 22))
.ColorAndOpacity(FLinearColor(0.95f, 0.8f, 0.4f))
.Text(FText::FromString(TEXT("Kararlar")))
]
+ SHorizontalBox::Slot().AutoWidth()
[
SNew(SButton)
.IsFocusable(false)
.ContentPadding(FMargin(14.f, 4.f))
.OnClicked_Lambda([this]() -> FReply { Close(); return FReply::Handled(); })
[
SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).Text(FText::FromString(TEXT("Kapat (K)")))
]
]
]
+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f)
[
SAssignNew(CategoryBar, SHorizontalBox)
]
+ SVerticalBox::Slot().FillHeight(1.f)
[
SNew(SScrollBox)
+ SScrollBox::Slot()
[
SAssignNew(List, SVerticalBox)
]
]
+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
[
SNew(STextBlock)
.AutoWrapText(true)
.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
.ColorAndOpacity(FLinearColor(0.7f, 0.8f, 0.7f))
.Text_Lambda([W]() -> FText
{
const UWorld* Wd = W.Get();
const UTGWRuleSubsystem* R = Wd ? Wd->GetSubsystem<UTGWRuleSubsystem>() : nullptr;
const UTGWPlayerSubsystem* P = Wd ? Wd->GetSubsystem<UTGWPlayerSubsystem>() : nullptr;
if (!R || !P) { return FText::GetEmpty(); }
const TArray<FString>& N = R->GetNews(P->GetPlayerCountryId());
FString Out = TEXT("Son geli\u015Fmeler:");
for (int32 i = N.Num() - 1; i >= 0 && i >= N.Num() - 4; --i) { Out += TEXT("\n") + N[i]; }
return FText::FromString(Out);
})
]
]
]
]
];
}

void STGWDecisionWindow::Open() { bOpen = true; bDirty = true; SetVisibility(EVisibility::Visible); }
void STGWDecisionWindow::Close() { bOpen = false; SetVisibility(EVisibility::Collapsed); }

int64 STGWDecisionWindow::ComputeKey() const
{
const UWorld* Wd = World.Get();
if (!Wd) { return 0; }
uint32 H = 7;
if (const UTGWDecisionSubsystem* D = Wd->GetSubsystem<UTGWDecisionSubsystem>()) { H = HashCombine(H, GetTypeHash(D->GetRevision())); }
if (const UTGWRuleSubsystem* R = Wd->GetSubsystem<UTGWRuleSubsystem>()) { H = HashCombine(H, GetTypeHash(R->GetRevision())); }
if (const UTGWTimeSubsystem* T = Wd->GetSubsystem<UTGWTimeSubsystem>()) { H = HashCombine(H, GetTypeHash(static_cast<int64>(T->GetCurrentDate().GetTicks() / ETimespan::TicksPerDay))); }
const UTGWEconomySubsystem* Econ = Wd->GetSubsystem<UTGWEconomySubsystem>();
const UTGWPlayerSubsystem* P = Wd->GetSubsystem<UTGWPlayerSubsystem>();
if (Econ && P)
{
if (const FTGWCountryEconomy* E = Econ->GetCountryEconomy(P->GetPlayerCountryId()))
{
H = HashCombine(H, GetTypeHash(static_cast<int64>(E->Treasury)));
H = HashCombine(H, GetTypeHash(FMath::RoundToInt(E->TaxRate * 100.f)));
}
}
return static_cast<int64>(H);
}

void STGWDecisionWindow::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
if (!bOpen) { return; }
const int64 Key = ComputeKey();
if (bDirty || Key != LastKey)
{
LastKey = Key;
bDirty = false;
Rebuild();
}
}

void STGWDecisionWindow::Rebuild()
{
if (!List.IsValid() || !CategoryBar.IsValid()) { return; }
List->ClearChildren();
CategoryBar->ClearChildren();

UWorld* Wd = World.Get();
UTGWDecisionSubsystem* Dec = Wd ? Wd->GetSubsystem<UTGWDecisionSubsystem>() : nullptr;
UTGWRuleSubsystem* Rule = Wd ? Wd->GetSubsystem<UTGWRuleSubsystem>() : nullptr;
UTGWPlayerSubsystem* PS = Wd ? Wd->GetSubsystem<UTGWPlayerSubsystem>() : nullptr;
if (!Dec || !Rule || !PS)
{
List->AddSlot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(TEXT("Karar sistemi haz\u0131r de\u011Fil."))) ];
return;
}
if (Dec->GetDecisions().Num() == 0)
{
List->AddSlot().AutoHeight()[ SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Karar yok. Data/Decisions/decisions.json okunamad\u0131: ") + Dec->GetLoadError())) ];
return;
}

const FSlateBrush* White = FCoreStyle::Get().GetBrush("GenericWhiteBox");
const FName Player = PS->GetPlayerCountryId();
const TWeakObjectPtr<UWorld> WeakW = World;

const TArray<FTGWDecisionCategory>& Cats = Dec->GetCategories();
if (SelectedCategory.IsNone() && Cats.Num() > 0) { SelectedCategory = Cats[0].Id; }

for (const FTGWDecisionCategory& Cat : Cats)
{
int32 Count = 0;
for (const FTGWDecision& D : Dec->GetDecisions()) { if (D.Category == Cat.Id && Dec->IsVisible(Player, D)) { ++Count; } }
const FName CatId = Cat.Id;
const FString Label = (CatId == SelectedCategory)
? FString::Printf(TEXT("[ %s (%d) ]"), *Cat.Name, Count)
: FString::Printf(TEXT("%s (%d)"), *Cat.Name, Count);
CategoryBar->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)
[
SNew(SButton)
.IsFocusable(false)
.ContentPadding(FMargin(14.f, 4.f))
.OnClicked_Lambda([this, CatId]() -> FReply { SelectedCategory = CatId; bDirty = true; return FReply::Handled(); })
[
SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).Text(FText::FromString(Label))
]
];
}

int32 Shown = 0;
for (const FTGWDecision& D : Dec->GetDecisions())
{
if (D.Category != SelectedCategory || !Dec->IsVisible(Player, D)) { continue; }
++Shown;
FString Why;
const bool bAvail = Dec->IsAvailable(Player, D, Why);
const double Cost = Dec->GetCost(Player, D);
const int32 Cd = Dec->GetCooldownDaysLeft(Player, D);

FString Meta;
if (Cost > 0.0) { Meta += FString::Printf(TEXT("Maliyet: %.0f   "), Cost); }
if (D.CooldownDays > 0) { Meta += FString::Printf(TEXT("Bekleme: %d g\u00FCn   "), D.CooldownDays); }
if (D.bOnce) { Meta += TEXT("(Tek seferlik)   "); }
if (Cd > 0) { Meta += FString::Printf(TEXT("[Kalan: %d g\u00FCn]"), Cd); }
const FString Effects = Rule->DescribeEffects(Player, D.Effects);
const FString Conds = Rule->DescribeConditions(Player, D.Available);
const FName DId = D.Id;

List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
[
SNew(SBorder)
.BorderImage(White)
.BorderBackgroundColor(bAvail ? FLinearColor(0.10f, 0.14f, 0.22f, 1.f) : FLinearColor(0.09f, 0.09f, 0.10f, 1.f))
.Padding(12.f)
[
SNew(SHorizontalBox)
+ SHorizontalBox::Slot().FillWidth(1.f)
[
SNew(SVerticalBox)
+ SVerticalBox::Slot().AutoHeight()
[
SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 17)).Text(FText::FromString(D.Title))
]
+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f)
[
SNew(STextBlock).AutoWrapText(true).Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
.ColorAndOpacity(FLinearColor(0.8f, 0.8f, 0.8f)).Text(FText::FromString(D.Description))
]
+ SVerticalBox::Slot().AutoHeight()
[
SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
.ColorAndOpacity(FLinearColor(0.95f, 0.8f, 0.4f)).Text(FText::FromString(Meta))
]
+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
[
SNew(STextBlock).AutoWrapText(true).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
.ColorAndOpacity(FLinearColor(0.5f, 0.95f, 0.6f)).Text(FText::FromString(Effects))
]
+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
[
SNew(STextBlock).AutoWrapText(true).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
.ColorAndOpacity(FLinearColor(0.75f, 0.75f, 0.9f)).Text(FText::FromString(Conds))
]
]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f)
[
SNew(SButton)
.IsEnabled(bAvail)
.IsFocusable(false)
.ContentPadding(FMargin(18.f, 8.f))
.OnClicked_Lambda([WeakW, Player, DId]() -> FReply
{
if (UWorld* Wd2 = WeakW.Get())
{
if (UTGWDecisionSubsystem* Ds = Wd2->GetSubsystem<UTGWDecisionSubsystem>())
{
FString Msg;
Ds->TakeDecision(Player, DId, Msg);
}
}
return FReply::Handled();
})
[
SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).Text(FText::FromString(TEXT("Uygula")))
]
]
]
];
}
if (Shown == 0)
{
List->AddSlot().AutoHeight()[ SNew(STextBlock).Text(FText::FromString(TEXT("Bu kategoride \u015Fu an karar yok."))) ];
}
}