
#include "NeonMiscFunctionLibrary.h"

#include "IPlatformFilePak.h"
#include "Animation/WidgetAnimation.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/AssetRegistryState.h"
#include "Blueprint/UserWidget.h"
#include "UObject/Object.h"
#include "Engine/Console.h"
#include "Engine/GameViewportClient.h"
#include "Misc/Paths.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "UObject/UnrealTypePrivate.h"


static TAutoConsoleVariable<bool> CVarGMPanelEnableAtFirst(TEXT("GMPanel.EnableAtFirst"), false, TEXT("Enable GMPanel At First"), ECVF_Default);


int32 UNeonMiscFunctionLibrary::GetStrUtf8CharLen(const FString& TargetStr)
{
	int32 TotalLength = 0;
	// 遍历字符串中每个字符
	for (const TCHAR& Char : TargetStr)
	{
		const uint32 Unicode = static_cast<uint32>(Char);

		// 判断是否为中文/日文（计2字符）
		// 中文：基本区0x4E00-0x9FFF + 扩展A区0x3400-0x4DBF
		// 日文：平假名0x3040-0x309F、片假名0x30A0-0x30FF、日文符号0x31F0-0x31FF
		bool bIsCNJP = (Unicode >= 0x4E00 && Unicode <= 0x9FFF) ||
			(Unicode >= 0x3400 && Unicode <= 0x4DBF) ||
			(Unicode >= 0x3040 && Unicode <= 0x30FF) ||
			(Unicode >= 0x31F0 && Unicode <= 0x31FF);

		if (bIsCNJP)
		{
			TotalLength += 2;
		}
		// 英文/数字/半角下划线（计1字符）
		else if ((Unicode >= 0x41 && Unicode <= 0x5A) ||  // 大写字母A-Z
			(Unicode >= 0x61 && Unicode <= 0x7A) ||  // 小写字母a-z
			(Unicode >= 0x30 && Unicode <= 0x39) ||  // 数字0-9
			(Unicode == 0x5F))                       // 半角下划线_
		{
			TotalLength += 1;
		}
		// 其他字符（如特殊符号/空格，按游戏规则默认计1字符，可根据需求调整）
		else
		{
			TotalLength += 1;
		}
	}
	return TotalLength;
}

bool UNeonMiscFunctionLibrary::LoadAllPatchPaks()
{
	FPakPlatformFile* PakPlatform = (FPakPlatformFile*)(FPlatformFileManager::Get().FindPlatformFile(TEXT("PakFile")));
	if (PakPlatform != nullptr)
	{
		TArray<FString> PakFolders;
		PakPlatform->GetPakFolders(FCommandLine::Get(), PakFolders);
		return FCoreDelegates::OnMountAllPakFiles.Execute(PakFolders) > 0;

		/*if (FCoreDelegates::OnMountAllPakFiles.Execute(PakFolders) > 0)
		{
			// 重新加载AssetRegistry.bin
			FAssetRegistryLoadOptions Options;
			const int32 ThreadReduction = 2; // This thread + main thread already has work to do 
			int32 MaxWorkers = FPlatformProcess::SupportsMultithreading() && FTaskGraphInterface::IsRunning() ? FPlatformMisc::NumberOfCoresIncludingHyperthreads() - ThreadReduction : 0;
			Options.ParallelWorkers = FMath::Clamp(MaxWorkers, 0, 16);
			FString ARPath = FPaths::Combine(FPaths::ProjectDir(), TEXT("AssetRegistry.bin"));
			FAssetRegistryState Payload;
			bool bLoadSucceeded = IFileManager::Get().FileExists(*ARPath) && FAssetRegistryState::LoadFromDisk(*ARPath, Options, Payload);
			if (bLoadSucceeded)
			{
				// 刷新AssetRegistry
				IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
				AssetRegistry.AppendState(Payload);
				return true;
			}
		}*/
	}

	return false;
}

bool UNeonMiscFunctionLibrary::IsPackagedEnv()
{
#if WITH_EDITOR
	return false;
#else
	return true;
#endif
}

void UNeonMiscFunctionLibrary::DebugMakeCrashForTest(const FString &DebugTag)
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	UE_LOG(LogTemp, Warning, TEXT("%hs, 注意：业务层主动触发崩溃, DebugTag:%s!"), __FUNCTION__, *DebugTag);
	GLog->FlushThreadedLogs();
	GLog->Flush();
	
	check(false); // 业务层主动触发了crash,测试用!
#endif
}

FText UNeonMiscFunctionLibrary::FormatWithCustomKeys(const FText& FormatPattern, const TMap<FString, FText>& Arguments)
{
	FFormatNamedArguments FormatArguments;
	for (const auto& Argument : Arguments)
	{
		FormatArguments.Add(Argument.Key, Argument.Value);
	}
	return FText::Format(FormatPattern, FormatArguments);
}

UWidgetAnimation* UNeonMiscFunctionLibrary::GetWidgetAnimByName(const UUserWidget* Widget, const FName& Name)
{
	if (IsValid(Widget))
	{
		if (FProperty* Prop = Widget->GetClass()->FindPropertyByName(Name))
		{
			if (const FObjectProperty* ObjProp = CastField<FObjectProperty>(Prop))
			{
				if (ObjProp->PropertyClass->IsChildOf(UWidgetAnimation::StaticClass()))
				{
					UObject* Obj = ObjProp->GetObjectPropertyValue_InContainer(Widget);
					return Cast<UWidgetAnimation>(Obj);
				}
				UE_LOG(LogTemp, Warning, TEXT("[%s] Failed: Property '%s' in '%s' exists but is NOT a WidgetAnimation. (Actual Class: %s)"), 
						*FString(__FUNCTION__), *Name.ToString(), *Widget->GetName(), *ObjProp->PropertyClass.GetName());
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[%s] Failed: Property '%s' not found in Widget '%s'"), *FString(__FUNCTION__), *Name.ToString(), *Widget->GetName());
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[%s] Failed: Widget is Null or Invalid. (Target Anim: %s)"), *FString(__FUNCTION__), *Name.ToString());
	}
	return nullptr;
}

bool UNeonMiscFunctionLibrary::IsGMPanelEnableAtFirst()
{
	bool bEnable = CVarGMPanelEnableAtFirst.GetValueOnGameThread();
	return bEnable;
}
