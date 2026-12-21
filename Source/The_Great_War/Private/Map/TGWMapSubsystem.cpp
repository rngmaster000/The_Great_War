#include "Map/TGWMapSubsystem.h"

#include "Engine/World.h"

bool UTGWMapSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTGWMapSubsystem::AddCountry(const TCHAR* Id, const TCHAR* Name, FColor Color)
{
FTGWCountry Country;
Country.Id = FName(Id);
Country.Name = Name;
Country.Color = Color;
Countries.Add(Country.Id, Country);
}

void UTGWMapSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
Super::Initialize(Collection);

AddCountry(TEXT("OTT"), TEXT("Osmanli Imparatorlugu"), FColor(190, 40, 40));
AddCountry(TEXT("BUL"), TEXT("Bulgaristan"), FColor(40, 150, 60));
AddCountry(TEXT("SRB"), TEXT("Sirbistan"), FColor(40, 80, 190));
AddCountry(TEXT("GRE"), TEXT("Yunanistan"), FColor(90, 170, 230));
AddCountry(TEXT("ROM"), TEXT("Romanya"), FColor(230, 200, 40));
AddCountry(TEXT("MNE"), TEXT("Karadag"), FColor(150, 60, 170));

struct FRaw { const TCHAR* Name; const TCHAR* Owner; };
static const FRaw Layout[Columns * Rows] =
{
{TEXT("Eflak"), TEXT("ROM")},    {TEXT("Bukres"), TEXT("ROM")},    {TEXT("Dobruca"), TEXT("ROM")},
{TEXT("Rusçuk"), TEXT("BUL")},   {TEXT("Varna"), TEXT("BUL")},     {TEXT("Sumnu"), TEXT("BUL")},

{TEXT("Belgrad"), TEXT("SRB")},  {TEXT("Nis"), TEXT("SRB")},       {TEXT("Vidin"), TEXT("BUL")},
{TEXT("Sofya"), TEXT("BUL")},    {TEXT("Filibe"), TEXT("BUL")},    {TEXT("Burgaz"), TEXT("BUL")},

{TEXT("Podgorica"), TEXT("MNE")},{TEXT("Pristine"), TEXT("OTT")},  {TEXT("Uskup"), TEXT("OTT")},
{TEXT("Manastir"), TEXT("OTT")}, {TEXT("Selanik"), TEXT("OTT")},   {TEXT("Edirne"), TEXT("OTT")},

{TEXT("Yanya"), TEXT("GRE")},    {TEXT("Larissa"), TEXT("GRE")},   {TEXT("Atina"), TEXT("GRE")},
{TEXT("Mora"), TEXT("GRE")},     {TEXT("Gelibolu"), TEXT("OTT")},  {TEXT("Istanbul"), TEXT("OTT")},
};

Provinces.Reserve(Columns * Rows);
for (int32 i = 0; i < Columns * Rows; ++i)
{
const int32 Row = i / Columns;
const int32 Col = i % Columns;

FTGWProvince P;
P.Id = i;
P.Name = Layout[i].Name;
P.OwnerId = FName(Layout[i].Owner);
// Row 0 is the north (highest X), columns grow toward +Y.
P.Center.X = (Rows * 0.5f - Row - 0.5f) * ProvinceSize;
P.Center.Y = (Col - Columns * 0.5f + 0.5f) * ProvinceSize;
Provinces.Add(P);
}
}

const FTGWProvince* UTGWMapSubsystem::GetProvince(int32 Id) const
{
return Provinces.IsValidIndex(Id) ? &Provinces[Id] : nullptr;
}

const FTGWCountry* UTGWMapSubsystem::FindCountry(FName Id) const
{
return Countries.Find(Id);
}

int32 UTGWMapSubsystem::FindProvinceAt(const FVector2D& WorldXY) const
{
const int32 Row = FMath::FloorToInt((Rows * 0.5f * ProvinceSize - WorldXY.X) / ProvinceSize);
const int32 Col = FMath::FloorToInt((WorldXY.Y + Columns * 0.5f * ProvinceSize) / ProvinceSize);

if (Row < 0 || Row >= Rows || Col < 0 || Col >= Columns)
{
return INDEX_NONE;
}
return Row * Columns + Col;
}
