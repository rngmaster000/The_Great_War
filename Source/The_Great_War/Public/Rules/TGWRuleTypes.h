#pragma once
#include "CoreMinimal.h"

// Kosul ve etki dugumu (JSON'dan okunur). Ayni yapi hem kosul hem etki icin kullanilir.
struct FTGWRuleNode
{
FString Type;
double Value = 0.0;
FString Id;
FString Ministry;
FString Desc;
TArray<FTGWRuleNode> Children;
};