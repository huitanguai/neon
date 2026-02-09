// Fill out your copyright notice in the Description page of Project Settings.

#include "NeonL10NFunctionLibrary.h"

#include "UObject/Object.h"
#include "Engine/Console.h"
#include "Engine/GameViewportClient.h"
#include "Misc/Paths.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"


FText UNeonL10NFunctionLibrary::GetCodeText(const FString& TextID)
{
	static const FName FixedStringTableId("/Game/Gameplay/DataTable/ST_NeonGame.ST_NeonGame");
	FText FoundText = FStringTableRegistry::Get().Internal_FindLocTableEntry(FixedStringTableId, TextID, EStringTableLoadingPolicy::FindOrLoad);

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	static const FText MissingTag = FText::AsCultureInvariant(TEXT("<MISSING STRING TABLE ENTRY>"));
	if (FoundText.EqualTo(MissingTag, ETextComparisonLevel::Default))
	{
		UE_LOG(LogTemp, Warning, TEXT("查找词条失败: 无法从StringTable('%s')中根据ID(key:'%s')找到对应的词条!"), *FixedStringTableId.ToString(), *TextID);// Upgrade UE5.7 TODO: fixme
	}
#endif

	return FoundText;
}

