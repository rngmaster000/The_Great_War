#include "Map/TGWMapSubsystem.h"

void UTGWMapSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
Super::Initialize(Collection);
BuildTestData();
}

void UTGWMapSubsystem::BuildTestData()
{
Countries.Reset();
Provinces.Reset();

auto AddCountry = [this](const TCHAR* Id, const TCHAR* Name, const TCHAR* Difficulty, const TCHAR* Description, FColor Color)
{
FTGWCountry C;
C.Id = FName(Id);
C.Name = Name;
C.Difficulty = Difficulty;
C.Description = Description;
C.Color = Color;
Countries.Add(C);
};

AddCountry(TEXT("OTT"), TEXT("Osmanl\u0131 \u0130mparatorlu\u011Fu"), TEXT("Zor"),
TEXT("Geni\u015F ama zay\u0131flayan bir imparatorluk. Balkanlar'da toprak kaybetme tehlikesiyle kar\u015F\u0131 kar\u015F\u0131ya."),
FColor(200, 40, 40));
AddCountry(TEXT("BUL"), TEXT("Bulgaristan"), TEXT("Orta"),
TEXT("H\u0131zla b\u00FCy\u00FCyen Balkan g\u00FCc\u00FC. Ordusu g\u00FC\u00E7l\u00FC; hedefi Makedonya ve Trakya."),
FColor(40, 160, 60));
AddCountry(TEXT("SRB"), TEXT("S\u0131rbistan"), TEXT("Orta"),
TEXT("K\u00FC\u00E7\u00FCk ama h\u0131rsl\u0131 bir krall\u0131k. Avusturya-Macaristan'\u0131n g\u00F6lgesinde b\u00FCy\u00FCmek istiyor."),
FColor(50, 80, 200));
AddCountry(TEXT("GRE"), TEXT("Yunanistan"), TEXT("Orta"),
TEXT("Denizcilikte g\u00FC\u00E7l\u00FC, megali idea pe\u015Finde bir krall\u0131k. Ege'deki adalar ve Makedonya hedefte."),
FColor(90, 180, 230));
AddCountry(TEXT("ROM"), TEXT("Romanya"), TEXT("Kolay"),
TEXT("Tah\u0131l zengini ve g\u00FCvenli bir ba\u015Flang\u0131\u00E7. Kime kat\u0131laca\u011F\u0131 b\u00FCy\u00FCk soru."),
FColor(230, 200, 40));
AddCountry(TEXT("MNE"), TEXT("Karada\u011F"), TEXT("\u00C7ok Zor"),
TEXT("Minik bir da\u011F krall\u0131\u011F\u0131. Kaynaklar\u0131 \u00E7ok k\u0131t, ama kahramanl\u0131k gelene\u011Fi var."),
FColor(150, 60, 180));

struct FLayoutEntry { const TCHAR* Owner; const TCHAR* Name; };
static const FLayoutEntry Layout[24] =
{
// Satir 0 (kuzey)
{ TEXT("SRB"), TEXT("Belgrad") }, { TEXT("SRB"), TEXT("Kragujevac") }, { TEXT("ROM"), TEXT("Craiova") },
{ TEXT("ROM"), TEXT("Bukres") },  { TEXT("ROM"), TEXT("Konstanca") },  { TEXT("ROM"), TEXT("Galati") },
// Satir 1
{ TEXT("MNE"), TEXT("Cetine") },  { TEXT("SRB"), TEXT("Nis") },        { TEXT("BUL"), TEXT("Sofya") },
{ TEXT("BUL"), TEXT("Pleven") },  { TEXT("BUL"), TEXT("Ruse") },       { TEXT("BUL"), TEXT("Varna") },
// Satir 2
{ TEXT("OTT"), TEXT("Manastir") },{ TEXT("OTT"), TEXT("Uskup") },      { TEXT("BUL"), TEXT("Plovdiv") },
{ TEXT("BUL"), TEXT("Burgaz") },  { TEXT("OTT"), TEXT("Edirne") },     { TEXT("OTT"), TEXT("Istanbul") },
// Satir 3 (guney)
{ TEXT("GRE"), TEXT("Atina") },   { TEXT("GRE"), TEXT("Larisa") },     { TEXT("OTT"), TEXT("Selanik") },
{ TEXT("OTT"), TEXT("Dedeagac") },{ TEXT("OTT"), TEXT("Gelibolu") },   { TEXT("OTT"), TEXT("Bursa") },
};

const int32 NumCols = 6;
const int32 NumRows = 4;
for (int32 Row = 0; Row < NumRows; ++Row)
{
for (int32 Col = 0; Col < NumCols; ++Col)
{
const int32 Index = Row * NumCols + Col;
FTGWProvince P;
P.Id = FName(*FString::Printf(TEXT("P%02d"), Index));
P.Name = Layout[Index].Name;
P.OwnerId = FName(Layout[Index].Owner);
P.Center = FVector(((NumRows - 1) * 0.5f - Row) * ProvinceSize,
                   (Col - (NumCols - 1) * 0.5f) * ProvinceSize,
                   MapZ);
Provinces.Add(P);
}
}
}

const FTGWCountry* UTGWMapSubsystem::FindCountry(FName CountryId) const
{
return Countries.FindByPredicate([CountryId](const FTGWCountry& C) { return C.Id == CountryId; });
}

const FTGWProvince* UTGWMapSubsystem::FindProvince(FName ProvinceId) const
{
if (ProvinceId.IsNone()) { return nullptr; }
return Provinces.FindByPredicate([ProvinceId](const FTGWProvince& P) { return P.Id == ProvinceId; });
}

const FTGWProvince* UTGWMapSubsystem::FindProvinceAt(const FVector& WorldPos) const
{
const float Half = ProvinceSize * 0.5f;
for (const FTGWProvince& P : Provinces)
{
if (FMath::Abs(WorldPos.X - P.Center.X) <= Half && FMath::Abs(WorldPos.Y - P.Center.Y) <= Half)
{
return &P;
}
}
return nullptr;
}

int32 UTGWMapSubsystem::CountProvincesOf(FName CountryId) const
{
int32 Count = 0;
for (const FTGWProvince& P : Provinces)
{
if (P.OwnerId == CountryId) { ++Count; }
}
return Count;
}

FVector UTGWMapSubsystem::GetCountryCenter(FName CountryId) const
{
FVector Sum = FVector::ZeroVector;
int32 Count = 0;
for (const FTGWProvince& P : Provinces)
{
if (P.OwnerId == CountryId) { Sum += P.Center; ++Count; }
}
return Count > 0 ? Sum / Count : FVector::ZeroVector;
}

FColor UTGWMapSubsystem::GetCountryColor(FName CountryId) const
{
if (const FTGWCountry* C = FindCountry(CountryId)) { return C->Color; }
return FColor(90, 90, 90);
}