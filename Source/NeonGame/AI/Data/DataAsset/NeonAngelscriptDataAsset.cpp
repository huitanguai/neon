// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAngelscriptDataAsset.h"

#if WITH_EDITOR
#include "IAssetTools.h"
#include "AssetToolsModule.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Editor.h"
#include "Subsystems/EditorActorSubsystem.h"
#include "Framework/Application/SlateApplication.h"
//#include "Containers/Ticker.h"
#include "Subsystems/AssetEditorSubsystem.h"
#endif //WITH_EDITOR


UNeonAngelscriptDataAsset::UNeonAngelscriptDataAsset()
{
#if WITH_EDITOR
	if (!HasAnyFlags(RF_ClassDefaultObject) && !IsRunningCommandlet() && !IsRunningCookCommandlet())
	{
		if (IsValid(GEditor))
		{
			UAssetEditorSubsystem* AssetEditorSubsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
			if (IsValid(AssetEditorSubsystem))
			{
				DelegateHandle = AssetEditorSubsystem->OnAssetEditorOpened().AddUObject(this, &ThisClass::OnAssetEditorOpened);
			}
		}
	}
#endif //WITH_EDITOR
}

UNeonAngelscriptDataAsset::~UNeonAngelscriptDataAsset()
{
#if WITH_EDITOR
	if (!HasAnyFlags(RF_ClassDefaultObject) && !IsRunningCommandlet() && !IsRunningCookCommandlet())
	{
		if (IsValid(GEditor))
		{
			UAssetEditorSubsystem* AssetEditorSubsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
			if (IsValid(AssetEditorSubsystem))
			{
				AssetEditorSubsystem->OnAssetEditorOpened().Remove(DelegateHandle);
			}
		}
	}
#endif //WITH_EDITOR
}

#if WITH_EDITOR

void UNeonAngelscriptDataAsset::OnAssetEditorOpened(UObject* OpenObject)
{
	OnPostEditChangeProperty();
}

void UNeonAngelscriptDataAsset::K2_OnPostEditChangeProperty_Implementation()
{
}

void UNeonAngelscriptDataAsset::OnPostEditChangeProperty()
{

	if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetActiveTopLevelWindow().IsValid())
	{
		// 引擎和主窗口已加载完毕，可以安全执行逻辑
		if (!HasAnyFlags(RF_ClassDefaultObject))
		{
			K2_OnPostEditChangeProperty();
		}
	}
}

void UNeonAngelscriptDataAsset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	OnPostEditChangeProperty();
}

#endif //WITH_EDITOR