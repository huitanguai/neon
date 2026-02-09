#include "NeonLogSetting.h"
#include "Internationalization/Text.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/Console.h" 
#include "Engine/EngineBaseTypes.h"
#include "Engine/EngineTypes.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Canvas.h" 
#include "Engine/Font.h"
#include "UObject/Package.h"
#include "UObject/Script.h"
#include "UObject/Object.h"
#include "Slate/SceneViewport.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CoreMisc.h"
#include "Misc/ConfigCacheIni.h"
#include "Math/Color.h"
#include "GameFramework/PlayerController.h"
#include "Player/LyraPlayerController.h"
#include "UI/LyraHUD.h"
#include "CanvasTypes.h"
#include "CanvasItem.h"
#include "Character/LyraCharacter.h"
#include "Internationalization/Text.h"
#include "Player/LyraPlayerState.h"

DEFINE_LOG_CATEGORY(LogNeonScript);

DEFINE_LOG_CATEGORY(LogNeonDefault);
DEFINE_LOG_CATEGORY(LogNeonCharacter);
DEFINE_LOG_CATEGORY(LogNeonCharacterAbility);
DEFINE_LOG_CATEGORY(LogNeonCharacterMovement);
DEFINE_LOG_CATEGORY(LogNeonPCG);
DEFINE_LOG_CATEGORY(LogNeonCamera);
DEFINE_LOG_CATEGORY(LogNeonAI);
DEFINE_LOG_CATEGORY(LogNeonAICharacter);
DEFINE_LOG_CATEGORY(LogNeonAIBot);
DEFINE_LOG_CATEGORY(LogNeonAIActor);
DEFINE_LOG_CATEGORY(LogNeonAIMovement);
DEFINE_LOG_CATEGORY(LogNeonAIPathFollow);
DEFINE_LOG_CATEGORY(LogNeonAIBehavior);
DEFINE_LOG_CATEGORY(LogNeonAIState);
DEFINE_LOG_CATEGORY(LogNeonAIStateTree);
DEFINE_LOG_CATEGORY(LogNeonAIHatred);
DEFINE_LOG_CATEGORY(LogNeonAIPerception);
DEFINE_LOG_CATEGORY(LogNeonAISpawn);
DEFINE_LOG_CATEGORY(LogNeonAIDelivery);
DEFINE_LOG_CATEGORY(LogNeonAIInvasion);
DEFINE_LOG_CATEGORY(LogNeonAIData);
DEFINE_LOG_CATEGORY(LogNeonAIEnvironment);
DEFINE_LOG_CATEGORY(LogNeonAIInteraction);
DEFINE_LOG_CATEGORY(LogNeonAIWeapon);
DEFINE_LOG_CATEGORY(LogNeonAIVolume);
DEFINE_LOG_CATEGORY(LogNeonAIDebug);
DEFINE_LOG_CATEGORY(LogNeonAIDismemberment);
DEFINE_LOG_CATEGORY(LogNeonAIPerformance);
DEFINE_LOG_CATEGORY(LogNeonSquad);

DEFINE_LOG_CATEGORY(LogNeonDsLogic);
DEFINE_LOG_CATEGORY(LogNeonUI);
DEFINE_LOG_CATEGORY(LogNeonTools);
DEFINE_LOG_CATEGORY(LogNeonProjectile);
DEFINE_LOG_CATEGORY(LogNeonAudio);
DEFINE_LOG_CATEGORY(LogNeonWeapon);
DEFINE_LOG_CATEGORY(LogNeonEquipment);
DEFINE_LOG_CATEGORY(LogNeonDamage);
DEFINE_LOG_CATEGORY(LogNeonHitReaction);

DEFINE_LOG_CATEGORY(LogNeonVMM);
DEFINE_LOG_CATEGORY(LogNeonHeroVmmJump);
DEFINE_LOG_CATEGORY(LogNeonHeroVmmData);
DEFINE_LOG_CATEGORY(LogNeonHeroVmmAnimLayer);

namespace NeonLog
{
	FNeonLogParams _gNeonLogParams_;


	static TAutoConsoleVariable<bool> CVar_NeonGlobaleLog(TEXT("NeonLog.NeonGlobaleLog"), true, TEXT("true: 开启全局Log(并且指定模块的Log为true才会输出Log), false: 关闭全局Log"));
	static TAutoConsoleVariable<bool> CVar_NeonGlobaleVLog(TEXT("NeonLog.NeonGlobaleVLog"), false, TEXT("true: 开启全局VLog(并且指定模块的Log为true才会输出VLog), false: 关闭全局VLog"));
	static TAutoConsoleVariable<bool> CVar_NeonGlobaleScreen(TEXT("NeonLog.NeonGlobaleScreen"), false, TEXT("true: 开启全局ScreenLog(并且指定模块的ScreenLog为true才会输出ScreenLog), false: 关闭全局ScreenLog"));

	// Script
	static TAutoConsoleVariable<bool> CVar_NeonBlamePrintString(TEXT("NeonLog.NeonBlamePrintString"), false , TEXT("When true, prints the Blueprint Asset and Function that generated calls to Print String. Useful for tracking down screen message spam."));
	static TAutoConsoleVariable<bool> CVar_NeonScreenLogEnable(TEXT("NeonLog.NeonScreenLogEnable"), false, TEXT("")); 


	// Default
	static TAutoConsoleVariable<bool> CVar_NeonDefaultLogLog(TEXT("NeonLog.NeonDefaultLogLog"), false, TEXT(""));
	static TAutoConsoleVariable<bool> CVar_NeonDefaultLogVLog(TEXT("NeonLog.NeonDefaultLogVLog"), false, TEXT(""));
	static TAutoConsoleVariable<bool> CVar_NeonDefaultLogScreen(TEXT("NeonLog.NeonDefaultLogScreen"), false, TEXT(""));
	static TAutoConsoleVariable<bool> CVar_NeonDefaultImportantLog(TEXT("NeonLog.NeonDefaultImportantLog"), false, TEXT(""));

	// NeonCharacter
	static TAutoConsoleVariable<bool> CVar_NeonCharacterLogLog(TEXT("NeonLog.NeonCharacterLogLog"), false, TEXT(""));
	static TAutoConsoleVariable<bool> CVar_NeonCharacterLogVLog(TEXT("NeonLog.NeonCharacterLogVLog"), false, TEXT(""));
	static TAutoConsoleVariable<bool> CVar_NeonCharacterLogScreen(TEXT("NeonLog.NeonCharacterLogScreen"), false, TEXT(""));
	static TAutoConsoleVariable<bool> CVar_NeonCharacterImportantLog(TEXT("NeonLog.NeonCharacterImportantLog"), false, TEXT(""));

	// NeonDamage
	static TAutoConsoleVariable<bool> CVar_NeonDamageLogVerbose(TEXT("NeonLog.NeonDamageLogVerbose"), false, TEXT("true/false: 开启或关闭伤害计算Verbose级别Log"));
	static TAutoConsoleVariable<bool> CVar_NeonDamageLogLog(TEXT("NeonLog.NeonDamageLogLog"), true, TEXT("true/false: 开启或关闭伤害计算Log级别Log"));
	static TAutoConsoleVariable<bool> CVar_NeonDamageLogScreen(TEXT("NeonLog.NeonDamageLogScreen"), false, TEXT("true/false: 开启或关闭伤害计算Screen Log"));
	static TAutoConsoleVariable<bool> CVar_NeonDamageLogImportant(TEXT("NeonLog.NeonDamageLogImportant"), true, TEXT("true/false: 开启或关闭伤害计算Important Log"));

	// NeonHitReaction
	static TAutoConsoleVariable<bool> CVar_NeonHitReactionLogVerbose(TEXT("NeonLog.NeonHitReactionLogVerbose"), false, TEXT("true/false: 开启或关闭受击反馈Verbose级别Log"));
	static TAutoConsoleVariable<bool> CVar_NeonHitReactionLogLog(TEXT("NeonLog.NeonHitReactionLogLog"), true, TEXT("true/false: 开启或关闭受击反馈Log级别Log"));
	static TAutoConsoleVariable<bool> CVar_NeonHitReactionLogScreen(TEXT("NeonLog.NeonHitReactionLogScreen"), false, TEXT("true/false: 开启或关闭受击反馈Screen Log"));
	static TAutoConsoleVariable<bool> CVar_NeonHitReactionLogImportant(TEXT("NeonLog.NeonHitReactionLogImportant"), true, TEXT("true/false: 开启或关闭受击反馈Important Log"));
}

#pragma region LogNeonScript
void UNeonLogSetting::NeonPrintString(const UObject* WorldContextObject, const FString& InString, bool bPrintToScreen, bool bPrintToLog, FLinearColor TextColor, float Duration, const FName Key)
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST) || USE_LOGGING_IN_SHIPPING // Do not Print in Shipping or Test unless explictly enabled.

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	FString Prefix;
	if (World)
	{
		if (World->WorldType == EWorldType::PIE)
		{
			switch (World->GetNetMode())
			{
			case NM_Client:
				// GPlayInEditorID 0 is always the server, so 1 will be first client.
				// You want to keep this logic in sync with GeneratePIEViewportWindowTitle and UpdatePlayInEditorWorldDebugString
				Prefix = FString::Printf(TEXT("Client %d: "), UE::GetPlayInEditorID());
				break;
			case NM_DedicatedServer:
			case NM_ListenServer:
				Prefix = FString::Printf(TEXT("Server: "));
				break;
			case NM_Standalone:
				break;
			}
		}
	}

#if DO_BLUEPRINT_GUARD
	if (NeonLog::CVar_NeonBlamePrintString.GetValueOnGameThread() && !FBlueprintContextTracker::Get().GetCurrentScriptStack().IsEmpty())
	{
		const TArrayView<const FFrame* const> ScriptStack = FBlueprintContextTracker::Get().GetCurrentScriptStack();
		Prefix = FString::Printf(TEXT("Blueprint Object: %s\nBlueprint Function: %s\n%s"),
			*ScriptStack.Last()->Node->GetPackage()->GetPathName(),
			*ScriptStack.Last()->Node->GetName(),
			*Prefix);
	}
#endif

	const FString FinalDisplayString = Prefix + InString;
	FString FinalLogString = FinalDisplayString;

	static const FBoolConfigValueHelper DisplayPrintStringSource(TEXT("Kismet"), TEXT("bLogPrintStringSource"), GEngineIni);
	if (DisplayPrintStringSource)
	{
		const FString SourceObjectPrefix = FString::Printf(TEXT("[%s] "), *GetNameSafe(WorldContextObject));
		FinalLogString = SourceObjectPrefix + FinalLogString;
	}

	if (bPrintToLog)
	{
		UE_LOG(LogNeonScript, Log, TEXT("%s"), *FinalLogString);

		APlayerController* PC = (WorldContextObject ? UGameplayStatics::GetPlayerController(WorldContextObject, 0) : NULL);
		ULocalPlayer* LocalPlayer = (PC ? Cast<ULocalPlayer>(PC->Player) : NULL);
		if (LocalPlayer && LocalPlayer->ViewportClient && LocalPlayer->ViewportClient->ViewportConsole)
		{
			LocalPlayer->ViewportClient->ViewportConsole->OutputText(FinalDisplayString);
		}
	}
	else
	{
		UE_LOG(LogNeonScript, Verbose, TEXT("%s"), *FinalLogString);
	}

	// Also output to the screen, if possible
	if (bPrintToScreen)
	{
		bool bTmpNeonScriptScreenLog = false;
		const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
		if (nullptr != NeonLogSetting)
		{
			bTmpNeonScriptScreenLog = NeonLogSetting->bNeonScriptScreenLog;
		}

		if (NeonLog::CVar_NeonScreenLogEnable.GetValueOnGameThread() || bTmpNeonScriptScreenLog)
		{
			if (GConfig && Duration < 0)
			{
				GConfig->GetFloat(TEXT("Kismet"), TEXT("PrintStringDuration"), Duration, GEngineIni);
			}
			uint64 InnerKey = -1;
			if (Key != NAME_None)
			{
				InnerKey = GetTypeHash(Key);
			}
			GEngine->AddOnScreenDebugMessage(InnerKey, Duration, TextColor.ToFColor(true), FinalDisplayString);
		}
		else
		{
			UE_LOG(LogNeonScript, VeryVerbose, TEXT("Neon Screen messages disabled (!NeonLog::CVar_NeonScreenLogEnable).  Cannot print to screen."));
		}
	}
#endif
}

void UNeonLogSetting::NeonPrintText(const UObject* WorldContextObject, const FText InText, bool bPrintToScreen, bool bPrintToLog, FLinearColor TextColor, float Duration, const FName Key)
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST) || USE_LOGGING_IN_SHIPPING // Do not Print in Shipping or Test unless explictly enabled.
	UNeonLogSetting::NeonPrintString(WorldContextObject, InText.ToString(), bPrintToScreen, bPrintToLog, TextColor, Duration, Key);
#endif
}
#pragma endregion LogNeonScript

#pragma region LogNeonDefault
void UNeonLogSetting::LogNeonDefaultVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonDefaultLogLog.GetValueOnGameThread() || NeonLogSetting->bNeonDefaultLogLog)
		)
	{
		bLogEnable = false;
	}
}

void UNeonLogSetting::LogNeonDefaultLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonDefaultLogLog.GetValueOnGameThread() || NeonLogSetting->bNeonDefaultLogLog)
		)
	{
		bLogEnable = true;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	NeonLogParamsPtr->bLogEnable = bLogEnable;
	NeonLogParamsPtr->bUseCustomLogPrefix = true;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT("Default-> Function:%s, GFrameCounter:%llu, "), *FString(__FUNCTION__), GFrameCounter);

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonDefaultLogVLog.GetValueOnGameThread() || NeonLogSetting->bNeonDefaultLogVLog)
		)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() && 
		(NeonLog::CVar_NeonDefaultLogScreen.GetValueOnGameThread() || NeonLogSetting->bNeonDefaultLogScreen)
		)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonDefaultScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;		
	}
#endif
}

void UNeonLogSetting::LogNeonDefaultDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonDefaultLogLog.GetValueOnGameThread() || NeonLogSetting->bNeonDefaultLogLog)
		)
	{
		bLogEnable = true;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	NeonLogParamsPtr->bLogEnable = bLogEnable;
	NeonLogParamsPtr->bUseCustomLogPrefix = true;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT("Default-> Function:%s, GFrameCounter:%llu, "), *FString(__FUNCTION__), GFrameCounter);

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonDefaultLogVLog.GetValueOnGameThread() || NeonLogSetting->bNeonDefaultLogVLog)
		)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonDefaultLogScreen.GetValueOnGameThread() || NeonLogSetting->bNeonDefaultLogScreen)
		)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonDefaultScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;
	}
#endif
}

void UNeonLogSetting::LogNeonDefaultWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDefaultError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDefaultFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDefaultImportant(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonDefaultImportantLog.GetValueOnGameThread() || NeonLogSetting->bNeonDefaultImportantLog)
		)
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bLogEnable = bLogEnable;
	}
}

void UNeonLogSetting::LogNeonDefaultScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{
	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(NeonLogParamsPtr->Key, NeonLogParamsPtr->TimeToDisplay, NeonLogParamsPtr->DisplayColor, *NeonLogString, NeonLogParamsPtr->bNewerOnTop, NeonLogParamsPtr->TextScale);
}

#pragma endregion LogNeonDefault


#pragma region LogNeonCharacter
void UNeonLogSetting::LogNeonCharacterVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonCharacterLogLog.GetValueOnGameThread() || NeonLogSetting->bNeonCharacterLogLog)
		)
	{
		bLogEnable = false;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}
}

void UNeonLogSetting::LogNeonCharacterLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() && 
		(NeonLog::CVar_NeonCharacterLogLog.GetValueOnGameThread() || NeonLogSetting->bNeonCharacterLogLog)
		)
	{
		bLogEnable = true;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	NeonLogParamsPtr->bLogEnable = bLogEnable;
	NeonLogParamsPtr->bUseCustomLogPrefix = true;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT("NeonCharacter-> Function:%s, GFrameCounter:%llu, "), *FString(__FUNCTION__), GFrameCounter);

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() && 
		(NeonLog::CVar_NeonCharacterLogVLog.GetValueOnGameThread() || NeonLogSetting->bNeonCharacterLogVLog)
		)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() && 
		(NeonLog::CVar_NeonCharacterLogScreen.GetValueOnGameThread() || NeonLogSetting->bNeonCharacterLogScreen)
		)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonCharacterScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;
		NeonLogParamsPtr->bUseCustomScreenFunction = true;
		NeonLogParamsPtr->MessageXY = FVector2D(40, 100);
	}
#endif
}

void UNeonLogSetting::LogNeonCharacterDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonCharacterLogLog.GetValueOnGameThread() || NeonLogSetting->bNeonCharacterLogLog)
		)
	{
		bLogEnable = true;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	NeonLogParamsPtr->bLogEnable = bLogEnable;
	NeonLogParamsPtr->bUseCustomLogPrefix = true;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT("NeonCharacter-> Function:%s, GFrameCounter:%llu, "), *FString(__FUNCTION__), GFrameCounter);

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonCharacterLogVLog.GetValueOnGameThread() || NeonLogSetting->bNeonCharacterLogVLog)
		)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonCharacterLogScreen.GetValueOnGameThread() || NeonLogSetting->bNeonCharacterLogScreen)
		)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonCharacterScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;
		NeonLogParamsPtr->bUseCustomScreenFunction = true;
		NeonLogParamsPtr->MessageXY = FVector2D(40, 100);
	}
#endif
}

void UNeonLogSetting::LogNeonCharacterWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCharacterError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCharacterFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCharacterImportant(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() && 
		(NeonLog::CVar_NeonCharacterImportantLog.GetValueOnGameThread() || NeonLogSetting->bNeonCharacterImportantLog)
		)
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bLogEnable = bLogEnable;
	}
}

void UNeonLogSetting::LogNeonCharacterScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{
	if (!IsValid(NeonLogObject))
	{
		return;
	}
	UWorld* World = NeonLogObject->GetWorld();
	if (nullptr == World)
	{
		return;
	}
	
	ALyraPlayerController* LyraPlayerController = Cast<ALyraPlayerController>(World->GetFirstPlayerController());
	if (nullptr == LyraPlayerController)
	{
		return;
	}

	ALyraHUD* LyraHUD = LyraPlayerController->GetLyraHUD();
	if (nullptr == LyraHUD)
	{
		return;
	}

	NeonLogParamsPtr->TimeToDisplay = -1.f;
	NeonLogParamsPtr->LogTime = World->GetTimeSeconds();
	NeonLogParamsPtr->LogString = NeonLogString;
	LyraHUD->GetNeonLogInfos().Push(*NeonLogParamsPtr);
}

void UNeonLogSetting::LogNeonSkillVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
}
#pragma endregion LogNeonCharacter

#pragma region LogNeonWeapon

void UNeonLogSetting::LogNeonWeaponVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	PreProcessWeaponAndEquipmentNeedLogState(NeonLogObject,NeonLogParamsPtr);
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonWeaponLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() && NeonLogSetting->bNeonWeaponLogLog)
	{
		bLogEnable = true;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	PreProcessWeaponAndEquipmentNeedLogState(NeonLogObject,NeonLogParamsPtr);

	NeonLogParamsPtr->bLogEnable = bLogEnable;
	NeonLogParamsPtr->bUseCustomLogPrefix = true;

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() && NeonLogSetting->bNeonWeaponLogVLog)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}
#endif
}

void UNeonLogSetting::LogNeonWeaponWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	PreProcessWeaponAndEquipmentNeedLogState(NeonLogObject,NeonLogParamsPtr);
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonWeaponError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	PreProcessWeaponAndEquipmentNeedLogState(NeonLogObject,NeonLogParamsPtr);
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonWeaponImportant(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	PreProcessWeaponAndEquipmentNeedLogState(NeonLogObject,NeonLogParamsPtr);

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() && NeonLogSetting->bNeonWeaponImportantLog)
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bLogEnable = bLogEnable;
	}
}

void UNeonLogSetting::LogNeonWeaponScreen(const UObject* NeonLogObject, const FString& NeonLogString,
	FNeonLogParams* NeonLogParamsPtr)
{
}

void UNeonLogSetting::PreProcessWeaponAndEquipmentNeedLogState(const UObject* Object,FNeonLogParams* NeonLogParamsPtr)
{
	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}
	
	if (const ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Object))
	{
		FString PlayerName = TEXT("NoPS");
		int64 PlayerUID = -1;
		if (ALyraPlayerState* PS =Cast<ALyraPlayerState>(LyraCharacter->GetPlayerState()))
		{
			PlayerName = PS->GetPlayerName();
			PlayerUID = PS->GetPlayerUID();
		}
		
		NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT("[PlayerName:%s] [PlayerUID:%lld]"), *PlayerName,PlayerUID);
	}
}


#pragma endregion LogNeonWeapon

#pragma region LogNeonEquipment
void UNeonLogSetting::LogNeonEquipmentVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	PreProcessWeaponAndEquipmentNeedLogState(NeonLogObject,NeonLogParamsPtr);
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonEquipmentLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() && NeonLogSetting->bNeonEquipmentLogLog)
	{
		bLogEnable = true;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	PreProcessWeaponAndEquipmentNeedLogState(NeonLogObject,NeonLogParamsPtr);

	NeonLogParamsPtr->bLogEnable = bLogEnable;
	NeonLogParamsPtr->bUseCustomLogPrefix = true;

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() && NeonLogSetting->bNeonEquipmentLogLog)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}
#endif
}

void UNeonLogSetting::LogNeonEquipmentWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	PreProcessWeaponAndEquipmentNeedLogState(NeonLogObject,NeonLogParamsPtr);
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonEquipmentError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	PreProcessWeaponAndEquipmentNeedLogState(NeonLogObject,NeonLogParamsPtr);
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonEquipmentImportant(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	PreProcessWeaponAndEquipmentNeedLogState(NeonLogObject,NeonLogParamsPtr);

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() && NeonLogSetting->bNeonEquipmentImportantLog)
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bLogEnable = bLogEnable;
	}
}

void UNeonLogSetting::LogNeonEquipmentScreen(const UObject* NeonLogObject, const FString& NeonLogString,
	FNeonLogParams* NeonLogParnWeamsPtr)
{
}


#pragma endregion LogNeonEquipment


#pragma region LogNeonCharacterAbility
void UNeonLogSetting::LogNeonCharacterAbilityVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonCharacterLogLog.GetValueOnGameThread() || NeonLogSetting->bNeonCharacterLogLog)
		)
	{
		bLogEnable = false;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}
}

void UNeonLogSetting::LogNeonCharacterAbilityLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCharacterAbilityDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCharacterAbilityWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCharacterAbilityError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCharacterAbilityFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCharacterAbilityImportant(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCharacterAbilityScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion 

#pragma region LogTemp
void UNeonLogSetting::LogTempVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogTempLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogTempDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogTempWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogTempError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogTempFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogTempScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogTemp


#pragma region LogNeonPCG
void UNeonLogSetting::LogNeonPCGVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonPCGLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonPCGDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonPCGWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonPCGError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonPCGFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonPCGScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonPCG


#pragma region LogNeonCamera
void UNeonLogSetting::LogNeonCameraVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonCameraLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCameraDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCameraWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCameraError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCameraFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonCameraScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonCamera

#pragma region LogNeonAI
void UNeonLogSetting::LogNeonAIVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAILog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAI

#pragma region LogNeonAICharacter
void UNeonLogSetting::LogNeonAICharacterVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAICharacterLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAICharacterDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAICharacterWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAICharacterError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAICharacterFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAICharacterScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAICharacter

#pragma region LogNeonAIBot
void UNeonLogSetting::LogNeonAIBotVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIBotLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIBotDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIBotWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIBotError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIBotFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIBotScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIBot

#pragma region LogNeonAIActor
void UNeonLogSetting::LogNeonAIActorVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIActorLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIActorDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIActorWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIActorError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIActorFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIActorScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIActor

#pragma region LogNeonAIMovement
void UNeonLogSetting::LogNeonAIMovementVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIMovementLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIMovementDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIMovementWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIMovementError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIMovementFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIMovementScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIMovement

#pragma region LogNeonAIPathFollow
void UNeonLogSetting::LogNeonAIPathFollowVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIPathFollowLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPathFollowDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPathFollowWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPathFollowError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPathFollowFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPathFollowScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIPathFollow

#pragma region LogNeonAIBehavior
void UNeonLogSetting::LogNeonAIBehaviorVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIBehaviorLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIBehaviorDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIBehaviorWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIBehaviorError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIBehaviorFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIBehaviorScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIBehavior

#pragma region LogNeonAIState
void UNeonLogSetting::LogNeonAIStateVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIStateLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIStateDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIStateWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIStateError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIStateFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIStateScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIState

#pragma region LogNeonAIStateTree
void UNeonLogSetting::LogNeonAIStateTreeVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIStateTreeLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIStateTreeDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIStateTreeWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIStateTreeError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIStateTreeFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIStateTreeScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIStateTree

#pragma region LogNeonAIHatred
void UNeonLogSetting::LogNeonAIHatredVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIHatredLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIHatredDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIHatredWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIHatredError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIHatredFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIHatredScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIHatred

#pragma region LogNeonAIPerception
void UNeonLogSetting::LogNeonAIPerceptionVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIPerceptionLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPerceptionDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPerceptionWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPerceptionError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPerceptionFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPerceptionScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIPerception

#pragma region LogNeonAISpawn
void UNeonLogSetting::LogNeonAISpawnVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAISpawnLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAISpawnDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAISpawnWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAISpawnError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAISpawnFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAISpawnScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAISpawn

#pragma region LogNeonAIDelivery
void UNeonLogSetting::LogNeonAIDeliveryVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIDeliveryLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDeliveryDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDeliveryWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDeliveryError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDeliveryFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDeliveryScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIDelivery

#pragma region LogNeonAIInvasion
void UNeonLogSetting::LogNeonAIInvasionVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIInvasionLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIInvasionDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIInvasionWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIInvasionError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIInvasionFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIInvasionScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIInvasion

#pragma region LogNeonAIData
void UNeonLogSetting::LogNeonAIDataVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIDataLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDataDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDataWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDataError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDataFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDataScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIData

#pragma region LogNeonAIEnvironment
void UNeonLogSetting::LogNeonAIEnvironmentVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIEnvironmentLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIEnvironmentDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIEnvironmentWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIEnvironmentError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIEnvironmentFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIEnvironmentScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIEnvironment

#pragma region LogNeonAIInteraction
void UNeonLogSetting::LogNeonAIInteractionVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIInteractionLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIInteractionDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIInteractionWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIInteractionError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIInteractionFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIInteractionScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIInteraction

#pragma region LogNeonAIWeapon
void UNeonLogSetting::LogNeonAIWeaponVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIWeaponLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIWeaponDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIWeaponWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIWeaponError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIWeaponFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIWeaponScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIWeapon

#pragma region LogNeonAIVolume
void UNeonLogSetting::LogNeonAIVolumeVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIVolumeLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIVolumeDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIVolumeWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIVolumeError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIVolumeFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIVolumeScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIVolume

#pragma region LogNeonAIDebug
void UNeonLogSetting::LogNeonAIDebugVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIDebugLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDebugDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDebugWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDebugError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDebugFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDebugScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIDebug

#pragma region LogNeonAIDismemberment
void UNeonLogSetting::LogNeonAIDismembermentVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIDismembermentLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDismembermentDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDismembermentWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDismembermentError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDismembermentFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIDismembermentScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIDismemberment

#pragma region LogNeonAIPerformance
void UNeonLogSetting::LogNeonAIPerformanceVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAIPerformanceLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPerformanceDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPerformanceWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPerformanceError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPerformanceFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAIPerformanceScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAIPerformance

#pragma region LogNeonSquad
void UNeonLogSetting::LogNeonSquadVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonSquadLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonSquadDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonSquadWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonSquadError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonSquadFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonSquadScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonSquad

#pragma region LogNeonVMM
void UNeonLogSetting::LogNeonVMMVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = true;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonVMMLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = true;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonVMMDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonVMMWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonVMMError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonVMMFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonVMMScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonVMM

#pragma region LogNeonHeroVmmData
void UNeonLogSetting::LogNeonHeroVmmDataVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmDataLog)
	{
		NeonLogParamsPtr->bLogEnable = true;
	}

	NeonLogParamsPtr->bUseCustomLogPrefix = false;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT("Test %s,Test %llu, "), *FString(__FUNCTION__), GFrameCounter);

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmDataVLog)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmDataScreen)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonCharacterScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;
		NeonLogParamsPtr->bUseCustomScreenFunction = true;
		NeonLogParamsPtr->MessageXY = FVector2D(40, 100);
	}
#endif
}

void UNeonLogSetting::LogNeonHeroVmmDataLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	NeonLogParamsPtr->bUseCustomLogPrefix = false;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT(" %s, %llu, "), *FString(__FUNCTION__), GFrameCounter);
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmDataLog)
	{
		NeonLogParamsPtr->bLogEnable = true;
	}

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmDataVLog)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmDataScreen)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonCharacterScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;
		NeonLogParamsPtr->bUseCustomScreenFunction = true;
		NeonLogParamsPtr->MessageXY = FVector2D(40, 100);
	}
#endif
}

void UNeonLogSetting::LogNeonHeroVmmDataDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	NeonLogParamsPtr->bUseCustomLogPrefix = false;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT("Function:%s, %llu, "), *FString(__FUNCTION__), GFrameCounter);
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmDataLog)
	{
		NeonLogParamsPtr->bLogEnable = true;
	}

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmDataVLog)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmDataScreen)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonCharacterScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;
		NeonLogParamsPtr->bUseCustomScreenFunction = true;
		NeonLogParamsPtr->MessageXY = FVector2D(40, 100);
	}
#endif
}

void UNeonLogSetting::LogNeonHeroVmmDataWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHeroVmmDataError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHeroVmmDataFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHeroVmmDataScreen(const UObject* NeonLogObject, const FString& NeonLogString,
	FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonHeroVmmData

#pragma region LogNeonHeroVmmAnimLayer
void UNeonLogSetting::LogNeonHeroVmmAnimLayerVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmAnimLayerLog)
	{
		NeonLogParamsPtr->bLogEnable = true;
	}

	NeonLogParamsPtr->bUseCustomLogPrefix = false;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT("Test %s,Test %llu, "), *FString(__FUNCTION__), GFrameCounter);

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmAnimLayerVLog)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmAnimLayerScreen)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonCharacterScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;
		NeonLogParamsPtr->bUseCustomScreenFunction = true;
		NeonLogParamsPtr->MessageXY = FVector2D(40, 100);
	}
#endif
}

void UNeonLogSetting::LogNeonHeroVmmAnimLayerLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	NeonLogParamsPtr->bUseCustomLogPrefix = false;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT(" %s, %llu, "), *FString(__FUNCTION__), GFrameCounter);
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmAnimLayerLog)
	{
		NeonLogParamsPtr->bLogEnable = true;
	}

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmAnimLayerVLog)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmAnimLayerScreen)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonCharacterScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;
		NeonLogParamsPtr->bUseCustomScreenFunction = true;
		NeonLogParamsPtr->MessageXY = FVector2D(40, 100);
	}
#endif
}

void UNeonLogSetting::LogNeonHeroVmmAnimLayerDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	NeonLogParamsPtr->bUseCustomLogPrefix = false;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT("Function:%s, %llu, "), *FString(__FUNCTION__), GFrameCounter);
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmAnimLayerLog)
	{
		NeonLogParamsPtr->bLogEnable = true;
	}

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmAnimLayerVLog)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmAnimLayerScreen)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonCharacterScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;
		NeonLogParamsPtr->bUseCustomScreenFunction = true;
		NeonLogParamsPtr->MessageXY = FVector2D(40, 100);
	}
#endif
}

void UNeonLogSetting::LogNeonHeroVmmAnimLayerWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHeroVmmAnimLayerError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHeroVmmAnimLayerFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHeroVmmAnimLayerScreen(const UObject* NeonLogObject, const FString& NeonLogString,
	FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonHeroVmmAnimLayer

#pragma region LogNeonHeroVmmJump
void UNeonLogSetting::LogNeonHeroVmmJumpVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmJumpLog)
	{
		NeonLogParamsPtr->bLogEnable = true;
	}

	NeonLogParamsPtr->bUseCustomLogPrefix = false;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT("Test %s,Test %llu, "), *FString(__FUNCTION__), GFrameCounter);

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmJumpVLog)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmJumpScreen)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonCharacterScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;
		NeonLogParamsPtr->bUseCustomScreenFunction = true;
		NeonLogParamsPtr->MessageXY = FVector2D(40, 100);
	}
#endif
}

void UNeonLogSetting::LogNeonHeroVmmJumpLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	NeonLogParamsPtr->bUseCustomLogPrefix = false;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT(" %s, %llu, "), *FString(__FUNCTION__), GFrameCounter);
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmJumpLog)
	{
		NeonLogParamsPtr->bLogEnable = true;
	}

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmJumpVLog)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmJumpScreen)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonCharacterScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;
		NeonLogParamsPtr->bUseCustomScreenFunction = true;
		NeonLogParamsPtr->MessageXY = FVector2D(40, 100);
	}
#endif
}

void UNeonLogSetting::LogNeonHeroVmmJumpDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (nullptr == NeonLogParamsPtr)
	{
		return;
	}

	NeonLogParamsPtr->bUseCustomLogPrefix = false;
	NeonLogParamsPtr->CustomLogPrefix = FString::Printf(TEXT("Function:%s, %llu, "), *FString(__FUNCTION__), GFrameCounter);
	
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmJumpLog)
	{
		NeonLogParamsPtr->bLogEnable = true;
	}

#if ENABLE_VISUAL_LOG && WITH_EDITOR
	if (NeonLog::CVar_NeonGlobaleVLog.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmJumpVLog)
	{
		NeonLogParamsPtr->bVLogEnable = true;
	}

	if (NeonLog::CVar_NeonGlobaleScreen.GetValueOnGameThread() || NeonLogSetting->bNeonHeroVmmJumpScreen)
	{
		NeonLogParamsPtr->bScreenEnable = true;
		NeonLogParamsPtr->Key = NeonLog::NeonCharacterScreenKey;
		NeonLogParamsPtr->TimeToDisplay = -1.f;
		NeonLogParamsPtr->DisplayColor = FColor::Green;
		NeonLogParamsPtr->bNewerOnTop = true;
		NeonLogParamsPtr->TextScale = FVector2D::UnitVector;
		NeonLogParamsPtr->bUseCustomScreenFunction = true;
		NeonLogParamsPtr->MessageXY = FVector2D(40, 100);
	}
#endif
}

void UNeonLogSetting::LogNeonHeroVmmJumpWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHeroVmmJumpError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHeroVmmJumpFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHeroVmmJumpScreen(const UObject* NeonLogObject, const FString& NeonLogString,
	FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonHeroVmmJump

#pragma region LogNeonDsLogic
void UNeonLogSetting::LogNeonDsLogicVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonDsLogicLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDsLogicDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDsLogicWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDsLogicError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDsLogicFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDsLogicScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonDsLogic

#pragma region LogNeonUI
void UNeonLogSetting::LogNeonUIVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonUILog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonUIDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonUIWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonUIError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonUIFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonUIScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonUI

#pragma region LogNeonTools
void UNeonLogSetting::LogNeonToolsVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonToolsLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonToolsDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonToolsWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonToolsError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonToolsFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonToolsScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonTools

#pragma region LogNeonProjectile
void UNeonLogSetting::LogNeonProjectileVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonProjectileLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonProjectileDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonProjectileWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonProjectileError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonProjectileFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonProjectileScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonProjectile

#pragma region LogNeonAudio
void UNeonLogSetting::LogNeonAudioVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	bLogEnable = false;
}

void UNeonLogSetting::LogNeonAudioLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAudioDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAudioWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAudioError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAudioFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonAudioScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}
#pragma endregion LogNeonAudio

#pragma region LyraLogChannels
void UNeonLogSetting::LogLyraVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}


void UNeonLogSetting::LogLyraLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogLyraExperienceVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraExperienceLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraExperienceDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraExperienceWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraExperienceError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraExperienceFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraExperienceScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogLyraAbilitySystemVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraAbilitySystemLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraAbilitySystemDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraAbilitySystemWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraAbilitySystemError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraAbilitySystemFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraAbilitySystemScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogLyraTeamsVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraTeamsLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraTeamsDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraTeamsWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraTeamsError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraTeamsFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogLyraTeamsScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogNeonSettleStatVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonSettleStatLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonSettleStatDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonSettleStatWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonSettleStatError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonSettleStatFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonSettleStatScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogNeonBaseVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonBaseLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonBaseDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonBaseWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonBaseError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonBaseFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonBaseScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogNeonSkillLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonSkillDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonSkillWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonSkillError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonSkillFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonSkillScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogNeonAbilitySystemVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonAbilitySystemLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonAbilitySystemDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonAbilitySystemWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonAbilitySystemError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonAbilitySystemFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonAbilitySystemScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogNeonGrenadeVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonGrenadeLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonGrenadeDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonGrenadeWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonGrenadeError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonGrenadeFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonGrenadeScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogNeonItemVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonItemLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonItemDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonItemWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonItemError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonItemFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonItemScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogNeonCMCVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonCMCLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonCMCDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonCMCWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonCMCError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonCMCFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonCMCScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogNeonInteractVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonInteractLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonInteractDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonInteractWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonInteractError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonInteractFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonInteractScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogNeonMapVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonMapLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonMapDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonMapWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonMapError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonMapFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonMapScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogNeonToolVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonToolLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonToolDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonToolWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonToolError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonToolFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonToolScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{

}

void UNeonLogSetting::LogNeonMapWeatherVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = false;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonMapWeatherLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonMapWeatherDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonMapWeatherWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonMapWeatherError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonMapWeatherFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bUseCustomLogPrefix = false;
		NeonLogParamsPtr->bVLogEnable = false;
		NeonLogParamsPtr->bScreenEnable = false;
	}
}

void UNeonLogSetting::LogNeonMapWeatherScreen(const UObject* NeonLogObject, const FString& NeonLogString,
	FNeonLogParams* NeonLogParamsPtr)
{
}
#pragma endregion LyraLogChannels

#pragma region LogNeonDamage
void UNeonLogSetting::LogNeonDamageVerbose(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonDamageLogVerbose.GetValueOnGameThread() || NeonLogSetting->bNeonDamageLogVerbose)
		)
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDamageLog(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}
	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonDamageLogLog.GetValueOnGameThread() || NeonLogSetting->bNeonDamageLogLog)
		)
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDamageDisplay(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}
	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonDamageLogLog.GetValueOnGameThread() || NeonLogSetting->bNeonCharacterLogLog)
		)
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDamageWarning(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDamageError(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDamageFatal(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonDamageImportant(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}
	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonDamageLogImportant.GetValueOnGameThread() || NeonLogSetting->bNeonDamageLogImportant)
		)
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bLogEnable = bLogEnable;
	}
}

void UNeonLogSetting::LogNeonDamageScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{
	if (!IsValid(NeonLogObject))
	{
		return;
	}
	UWorld* World = NeonLogObject->GetWorld();
	if (!IsValid(World))
	{
		return;
	}
	ALyraPlayerController* LyraPlayerController = Cast<ALyraPlayerController>(World->GetFirstPlayerController());
	if (!IsValid(LyraPlayerController))
	{
		return;
	}
	ALyraHUD* LyraHUD = LyraPlayerController->GetLyraHUD();
	if (!IsValid(LyraHUD))
	{
		return;
	}
	NeonLogParamsPtr->TimeToDisplay = -1.f;
	NeonLogParamsPtr->LogTime = World->GetTimeSeconds();
	NeonLogParamsPtr->LogString = NeonLogString;
	LyraHUD->GetNeonLogInfos().Push(*NeonLogParamsPtr);
}
#pragma endregion LogNeonDamage

#pragma region LogNeonHitReaction
void UNeonLogSetting::LogNeonHitReactionVerbose(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}

	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonHitReactionLogVerbose.GetValueOnGameThread() || NeonLogSetting->bNeonHitReactionLogVerbose)
		)
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHitReactionLog(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}
	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonHitReactionLogLog.GetValueOnGameThread() || NeonLogSetting->bNeonHitReactionLogLog)
		)
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHitReactionDisplay(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}
	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonHitReactionLogLog.GetValueOnGameThread() || NeonLogSetting->bNeonHitReactionLogLog)
		)
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHitReactionWarning(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHitReactionError(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHitReactionFatal(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread())
	{
		bLogEnable = true;
	}
}

void UNeonLogSetting::LogNeonHitReactionImportant(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr)
{
	const UNeonLogSetting* NeonLogSetting = GetDefault<UNeonLogSetting>();
	if (nullptr == NeonLogSetting)
	{
		return;
	}
	bLogEnable = false;
	if (NeonLog::CVar_NeonGlobaleLog.GetValueOnGameThread() &&
		(NeonLog::CVar_NeonHitReactionLogImportant.GetValueOnGameThread() || NeonLogSetting->bNeonHitReactionLogImportant)
		)
	{
		bLogEnable = true;
	}

	if (nullptr != NeonLogParamsPtr)
	{
		NeonLogParamsPtr->bLogEnable = bLogEnable;
	}
}

void UNeonLogSetting::LogNeonHitReactionScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr)
{
	if (!IsValid(NeonLogObject))
	{
		return;
	}
	UWorld* World = NeonLogObject->GetWorld();
	if (!IsValid(World))
	{
		return;
	}
	ALyraPlayerController* LyraPlayerController = Cast<ALyraPlayerController>(World->GetFirstPlayerController());
	if (!IsValid(LyraPlayerController))
	{
		return;
	}
	ALyraHUD* LyraHUD = LyraPlayerController->GetLyraHUD();
	if (!IsValid(LyraHUD))
	{
		return;
	}
	NeonLogParamsPtr->TimeToDisplay = -1.f;
	NeonLogParamsPtr->LogTime = World->GetTimeSeconds();
	NeonLogParamsPtr->LogString = NeonLogString;
	LyraHUD->GetNeonLogInfos().Push(*NeonLogParamsPtr);
}
#pragma endregion LogNeonHitReaction