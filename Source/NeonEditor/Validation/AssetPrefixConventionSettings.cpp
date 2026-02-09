// Fill out your copyright notice in the Description page of Project Settings.


#include "AssetPrefixConventionSettings.h"

#include "Kismet/KismetStringLibrary.h"


void UAssetPrefixConventionSettings::GetAssetPrefixArrayByName(const FName ClassName, TArray<FString>& OutPrefixArr) const
{
	const FString* AssetPrefix = AssetPrefixes.Find(ClassName);
	if (AssetPrefix && !AssetPrefix->IsEmpty())
	{
		OutPrefixArr = UKismetStringLibrary::ParseIntoArray(*AssetPrefix, TEXT(","));
		for (FString& Prefix : OutPrefixArr)
		{
			Prefix.Append(TEXT("_"));
		}
	}
}

TArray<FString>* UAssetPrefixConventionSettings::GetDefaultAssetName(const UClass* AssetClass) const
{
	TArray<FString>* PrefixArray = new TArray<FString>();
	while (AssetClass != nullptr && (!PrefixArray || PrefixArray->IsEmpty()))
	{
		GetAssetPrefixArrayByName(AssetClass->GetFName(), *PrefixArray);
		if (StopParentPrefixTestClasses.Contains(AssetClass->GetFName()))
		{
			break;
		}
		AssetClass = AssetClass->GetSuperClass();
	}
	return PrefixArray;
}

TArray<FString>* UAssetPrefixConventionSettings::GetDefaultAssetNameDirect(const FName AssetName) const
{
	TArray<FString>* PrefixArray = new TArray<FString>();
	GetAssetPrefixArrayByName(AssetName, *PrefixArray);
	return PrefixArray;
}
