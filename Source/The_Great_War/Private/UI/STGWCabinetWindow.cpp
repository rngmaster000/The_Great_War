#include "UI/STGWCabinetWindow.h"
#include "Cabinet/TGWCabinetSubsystem.h"
#include "Core/TGWPlayerSubsystem.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
const FLinearColor ColText(0.92f, 0.92f, 0.92f, 1.f);
const FLinearColor ColDim(0.62f, 0.65f, 0.70f, 1.f);
const FLinearColor ColTitle(1.00f, 0.85f, 0.45f, 1.f);
const FLinearColor ColGood(0.45f, 0.90f, 0.50f, 1.f);
const FLinearColor ColBad(1.00f, 0.45f, 0.40f, 1.f);
const FLinearColor ColPanel(0.11f, 0.12f, 0.15f, 1.f);
const FLinearColor ColPanelSel(0.17f, 0.26f, 0.40f, 1.f);
const FLinearColor ColBtn(0.22f, 0.26f, 0.34f, 1.f);
const FLinearColor ColBtnOn(0.18f, 0.45f, 0.28f, 1.f);
const FLinearColor ColBtnRed(0.50f, 0.20f, 0.20f, 1.f);

const FSlateBrush* WhiteBrush()
{
return FCoreStyle::Get().GetBrush("GenericWhiteBox");
}

TSharedRef<SWidget> MakeText(const FString& S, int32 Size = 13, const FLinearColor& Color = ColText, bool bBold = false, bool bWrap = false)
{
return SNew(STextBlock)
.Text(FText::FromString(S))
.Font(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size))
.ColorAndOpacity(FSlateColor(Color))
.AutoWrapText(bWrap);
}

TSharedRef<SWidget> MakeButtonContent(const TSharedRef<SWidget>& Content, const FOnClicked& OnClicked, bool bEnabled, const FLinearColor& Color, EHorizontalAlignment Align)
{
return SNew(SButton)
.IsFocusable(false)
.IsEnabled(bEnabled)
.HAlign(Align)
.ContentPadding(FMargin(8.f, 4.f))
.ButtonColorAndOpacity(FSlateColor(Color))
.OnClicked(OnClicked)
[
Content
];
}

TSharedRef<SWidget> MakeButton(const FString& Label, const FOnClicked& OnClicked, bool bEnabled, const FLinearColor& Color)
{
return MakeButtonContent(MakeText(Label, 12, ColText, true, false), OnClicked, bEnabled, Color, HAlign_Center);
}

TSharedRef<SWidget> MakePanel(const TSharedRef<SWidget>& Content, const FLinearColor& Color)
{
return SNew(SBorder)
.BorderImage(WhiteBrush())
.BorderBackgroundColor(FSlateColor(Color))
.Padding(FMargin(8.f))
[
Content
];
}
}

void STGWCabinetWindow::Construct(const FArguments& InArgs)
{
World = InArgs._World;

ChildSlot
[
SNew(SBox)
.Visibility(EVisibility::SelfHitTestInvisible)
.HAlign(HAlign_Center)
.VAlign(VAlign_Center)
[
SNew(SBox)
.WidthOverride(1100.f)
.HeightOverride(660.f)
[
SNew(SBorder)
.BorderImage(WhiteBrush())
.BorderBackgroundColor(FSlateColor(FLinearColor(0.05f, 0.05f, 0.07f, 0.97f)))
.Padding(FMargin(12.f))
[
SAssignNew(ContentBox, SBox)
]
]
]
];

SetVisibility(EVisibility::Collapsed);
Rebuild();
}

UTGWCabinetSubsystem* STGWCabinetWindow::GetCabinetSub() const
{
UWorld* W = World.Get();
return W ? W->GetSubsystem<UTGWCabinetSubsystem>() : nullptr;
}

FName STGWCabinetWindow::GetPlayerCountry() const
{
UWorld* W = World.Get();
UTGWPlayerSubsystem* PS = W ? W->GetSubsystem<UTGWPlayerSubsystem>() : nullptr;
return (PS && PS->HasPlayerCountry()) ? PS->GetPlayerCountryId() : NAME_None;
}

int32 STGWCabinetWindow::ComputeKey() const
{
UTGWCabinetSubsystem* Cab = GetCabinetSub();
if (!Cab) { return -1; }
const bool bFin = Cab->IsMinistryAutomated(GetPlayerCountry(), TGWMinistry::Finance());
return Cab->GetRevision() * 2 + (bFin ? 1 : 0);
}

void STGWCabinetWindow::Open()
{
bOpen = true;
bDirty = true;
SetVisibility(EVisibility::SelfHitTestInvisible);
}

void STGWCabinetWindow::Close()
{
bOpen = false;
SetVisibility(EVisibility::Collapsed);
}

void STGWCabinetWindow::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
const int32 Key = ComputeKey();
if (bDirty || Key != LastKey)
{
LastKey = Key;
bDirty = false;
Rebuild();
}
}

// ---------------- Dugme olaylari ----------------

FReply STGWCabinetWindow::OnCloseClicked()
{
Close();
return FReply::Handled();
}

FReply STGWCabinetWindow::OnSelectMinistry(FName MinistryId)
{
SelectedMinistry = MinistryId;
LastMessage.Reset();
bDirty = true;
return FReply::Handled();
}

FReply STGWCabinetWindow::OnToggleAuto(FName MinistryId)
{
if (UTGWCabinetSubsystem* Cab = GetCabinetSub())
{
const FName Country = GetPlayerCountry();
Cab->SetMinistryAutomated(Country, MinistryId, !Cab->IsMinistryAutomated(Country, MinistryId));
}
return FReply::Handled();
}

FReply STGWCabinetWindow::OnAppoint(FName MinistryId, int32 CandidateIndex)
{
if (UTGWCabinetSubsystem* Cab = GetCabinetSub())
{
FString Msg;
Cab->AppointMinister(GetPlayerCountry(), MinistryId, CandidateIndex, Msg);
LastMessage = Msg;
bDirty = true;
}
return FReply::Handled();
}

FReply STGWCabinetWindow::OnPickChoice(int32 AgendaIndex, int32 ChoiceIndex)
{
if (UTGWCabinetSubsystem* Cab = GetCabinetSub())
{
Cab->ResolveAgenda(GetPlayerCountry(), AgendaIndex, ChoiceIndex);
bDirty = true;
}
return FReply::Handled();
}

// ---------------- Icerik ----------------

void STGWCabinetWindow::Rebuild()
{
if (!ContentBox.IsValid()) { return; }

UTGWCabinetSubsystem* Cab = GetCabinetSub();
const FName Country = GetPlayerCountry();
const FTGWCabinet* Cabinet = (Cab && !Country.IsNone()) ? Cab->GetCabinet(Country) : nullptr;
if (!Cab || !Cabinet)
{
FString Msg = TEXT("Kabine verisi yok.");
if (Cab && !Cab->GetLoadError().IsEmpty()) { Msg = Cab->GetLoadError(); }
ContentBox->SetContent(MakeText(Msg, 14, ColBad, false, true));
return;
}

const TArray<FTGWMinistryDef>& Ministries = Cab->GetMinistries();
if (SelectedMinistry.IsNone() && Ministries.Num() > 0) { SelectedMinistry = Ministries[0].Id; }

// ---- Ust bilgi ----
const double NetBonus = Cabinet->LastBonus - Cabinet->LastCorruptionLoss;
TSharedRef<SHorizontalBox> Header = SNew(SHorizontalBox)
+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
[
MakeText(FString::Printf(TEXT("KABİNE  -  %s"), *Cab->GetCountryDisplayName(Country)), 20, ColTitle, true)
]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 16.f, 0.f)
[
MakeText(FString::Printf(TEXT("Uyum: %.0f     Geçen ay: yolsuzluk -%.0f, bakan katkısı %+.0f"),
Cab->GetCohesion(Country), Cabinet->LastCorruptionLoss, Cabinet->LastBonus),
12, NetBonus >= 0.0 ? ColGood : ColBad)
]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
[
MakeButton(TEXT("Kapat (C)"), FOnClicked::CreateSP(this, &STGWCabinetWindow::OnCloseClicked), true, ColBtnRed)
];

// ---- Sol: bakanliklar + kayit ----
TSharedRef<SVerticalBox> LeftBox = SNew(SVerticalBox);
for (const FTGWMinistryDef& Def : Ministries)
{
const FTGWMinistrySlot* Slot = Cabinet->FindSlot(Def.Id);
const FTGWMinister* M = Slot ? Slot->GetIncumbent() : nullptr;
const bool bSel = (Def.Id == SelectedMinistry);
const bool bAuto = Cab->IsMinistryAutomated(Country, Def.Id);

FString Line1 = TEXT("Boş");
FString Line2;
FString Line3;
FLinearColor Line2Col = ColDim;
if (M)
{
Line1 = FString::Printf(TEXT("%s  (%s, %d)"), *M->Name, *M->Ideology.ToString(), M->Age);
Line2 = FString::Printf(TEXT("Yetenek %.1f    Sadakat %.0f    Yolsuzluk %.0f"), Cab->GetEffectiveSkill(*M), M->Loyalty, M->Corruption);
Line3 = Cab->DescribeTraits(*M, false);
if (M->Loyalty < 30.f || M->Corruption > 60.f) { Line2Col = ColBad; }
}

TSharedRef<SVerticalBox> Info = SNew(SVerticalBox)
+ SVerticalBox::Slot().AutoHeight()[ MakeText(Def.Name, 14, ColTitle, true) ]
+ SVerticalBox::Slot().AutoHeight()[ MakeText(Line1, 13, ColText, false, true) ]
+ SVerticalBox::Slot().AutoHeight()[ MakeText(Line2, 11, Line2Col, false, true) ]
+ SVerticalBox::Slot().AutoHeight()[ MakeText(Line3, 11, ColDim, false, true) ];

TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
[
Info
]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.f, 0.f)
[
MakeButton(TEXT("Detay"), FOnClicked::CreateSP(this, &STGWCabinetWindow::OnSelectMinistry, Def.Id), true, ColBtn)
]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
[
MakeButton(bAuto ? TEXT("Devredildi") : TEXT("Elde"),
FOnClicked::CreateSP(this, &STGWCabinetWindow::OnToggleAuto, Def.Id), true, bAuto ? ColBtnOn : ColBtn)
];

LeftBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
[
MakePanel(Row, bSel ? ColPanelSel : ColPanel)
];
}

LeftBox->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 2.f)
[
MakeText(TEXT("Kabine kayıtları"), 15, ColTitle, true)
];
if (Cabinet->Log.Num() == 0)
{
LeftBox->AddSlot().AutoHeight()[ MakeText(TEXT("Henüz kayıt yok."), 12, ColDim) ];
}
const int32 LogStart = FMath::Max(0, Cabinet->Log.Num() - 8);
for (int32 i = Cabinet->Log.Num() - 1; i >= LogStart; --i)
{
LeftBox->AddSlot().AutoHeight().Padding(0.f, 1.f)
[
MakeText(Cabinet->Log[i], 11, ColDim, false, true)
];
}

// ---- Sag: secili bakanlik adaylari + gundem ----
TSharedRef<SVerticalBox> RightBox = SNew(SVerticalBox);

const FTGWMinistryDef* SelDef = Cab->FindMinistry(SelectedMinistry);
const FTGWMinistrySlot* SelSlot = Cabinet->FindSlot(SelectedMinistry);
if (SelDef && SelSlot)
{
RightBox->AddSlot().AutoHeight()[ MakeText(FString::Printf(TEXT("%s - Adaylar"), *SelDef->Name), 16, ColTitle, true) ];
RightBox->AddSlot().AutoHeight()[ MakeText(SelDef->Description, 12, ColDim, false, true) ];
RightBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ MakeText(SelDef->EffectText, 12, ColGood, false, true) ];

if (!LastMessage.IsEmpty())
{
RightBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ MakeText(LastMessage, 12, ColTitle, true, true) ];
}

for (int32 i = 0; i < SelSlot->Candidates.Num(); ++i)
{
const FTGWMinister& C = SelSlot->Candidates[i];
const bool bInc = (i == SelSlot->Incumbent);
const bool bCool = SelSlot->MonthsSinceChange < 3;

FString BtnLabel = TEXT("Ata");
bool bCanAppoint = true;
if (bInc) { BtnLabel = TEXT("Görevde"); bCanAppoint = false; }
else if (bCool) { BtnLabel = FString::Printf(TEXT("Bekle (%d ay)"), 3 - SelSlot->MonthsSinceChange); bCanAppoint = false; }

TSharedRef<SVerticalBox> Info = SNew(SVerticalBox)
+ SVerticalBox::Slot().AutoHeight()[ MakeText(FString::Printf(TEXT("%s  (%s, %d)"), *C.Name, *C.Ideology.ToString(), C.Age), 13, ColText, true, true) ]
+ SVerticalBox::Slot().AutoHeight()[ MakeText(FString::Printf(TEXT("Yetenek %.1f    Sadakat %.0f    Yolsuzluk %.0f"), Cab->GetEffectiveSkill(C), C.Loyalty, C.Corruption), 11, ColDim, false, true) ]
+ SVerticalBox::Slot().AutoHeight()[ MakeText(Cab->DescribeTraits(C, true), 11, ColDim, false, true) ];

TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
[
Info
]
+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
[
MakeButton(BtnLabel, FOnClicked::CreateSP(this, &STGWCabinetWindow::OnAppoint, SelSlot->MinistryId, i), bCanAppoint, ColBtn)
];

RightBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
[
MakePanel(Row, bInc ? ColPanelSel : ColPanel)
];
}
}

RightBox->AddSlot().AutoHeight().Padding(0.f, 10.f, 0.f, 2.f)
[
MakeText(FString::Printf(TEXT("Toplantı gündemi (%d)"), Cabinet->Pending.Num()), 16, ColTitle, true)
];
if (Cabinet->Pending.Num() == 0)
{
RightBox->AddSlot().AutoHeight()
[
MakeText(TEXT("Bekleyen gündem yok. Toplantılar her ayın başında yapılır."), 12, ColDim, false, true)
];
}
for (int32 a = 0; a < Cabinet->Pending.Num(); ++a)
{
const FTGWAgenda& Ag = Cabinet->Pending[a];
FString MinisterName = TEXT("-");
if (const FTGWMinistrySlot* S = Cabinet->FindSlot(Ag.MinistryId))
{
if (const FTGWMinister* M = S->GetIncumbent()) { MinisterName = M->Name; }
}
const FTGWMinistryDef* AgDef = Cab->FindMinistry(Ag.MinistryId);

TSharedRef<SVerticalBox> Choices = SNew(SVerticalBox);
for (int32 c = 0; c < Ag.Choices.Num(); ++c)
{
const FTGWAgendaChoice& Ch = Ag.Choices[c];
TSharedRef<SVerticalBox> Inner = SNew(SVerticalBox)
+ SVerticalBox::Slot().AutoHeight()[ MakeText(Ch.Text, 13, ColText, true, true) ]
+ SVerticalBox::Slot().AutoHeight()[ MakeText(Cab->DescribeChoice(Country, Ch), 11, ColDim, false, true) ];
Choices->AddSlot().AutoHeight().Padding(0.f, 2.f)
[
MakeButtonContent(Inner, FOnClicked::CreateSP(this, &STGWCabinetWindow::OnPickChoice, a, c), true, ColBtn, HAlign_Left)
];
}

TSharedRef<SVerticalBox> Card = SNew(SVerticalBox)
+ SVerticalBox::Slot().AutoHeight()[ MakeText(Ag.Title, 14, ColTitle, true, true) ]
+ SVerticalBox::Slot().AutoHeight()[ MakeText(FString::Printf(TEXT("%s - %s"), AgDef ? *AgDef->Name : TEXT("Bakanlık"), *MinisterName), 11, ColDim, false, true) ]
+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 4.f)[ MakeText(Ag.Description, 12, ColText, false, true) ]
+ SVerticalBox::Slot().AutoHeight()[ Choices ];

RightBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
[
MakePanel(Card, ColPanel)
];
}

// ---- Birlestir ----
TSharedRef<SScrollBox> LeftScroll = SNew(SScrollBox) + SScrollBox::Slot()[ LeftBox ];
TSharedRef<SScrollBox> RightScroll = SNew(SScrollBox) + SScrollBox::Slot()[ RightBox ];

TSharedRef<SHorizontalBox> Body = SNew(SHorizontalBox)
+ SHorizontalBox::Slot().FillWidth(0.46f).Padding(0.f, 0.f, 8.f, 0.f)
[
LeftScroll
]
+ SHorizontalBox::Slot().FillWidth(0.54f)
[
RightScroll
];

TSharedRef<SVerticalBox> Root = SNew(SVerticalBox)
+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
[
Header
]
+ SVerticalBox::Slot().FillHeight(1.f)
[
Body
];

ContentBox->SetContent(Root);
}