#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Logging/LogMacros.h"
#include "Engine/Engine.h"
#include "VisualLogger/VisualLogger.h"
#include "Math/Color.h"
#include "LyraLogChannels.h"

#include "NeonLogSetting.generated.h"

/*
	未来考虑废弃LyraLogChannels.h, NeonBaseGameLogChannels.h, 统一由NeonLogSetting.h定义
	LyraLogChannels.h
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogLyra, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogLyraExperience, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogLyraAbilitySystem, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogLyraTeams, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonSettleStat, Log, All);

	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonBase, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonSkill, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAbilitySystem, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonGrenade, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonItem, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonCMC, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonInteract, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonMap, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonLogPath, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogUltimateSkil, Log, All);
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonTool, Log, All);

	NeonBaseGameLogChannels.h
	NEONBASEGAMERUNTIME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonBaseGame, Log, All);
*/


// 脚本的Category, 还没想好这个怎么分类
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonScript, Log, All);

// 默认的Category, 提供了一个完整的自定义实现模板, 可供其他模块参考
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonDefault, Log, All);
// 角色的Category, 提供了一个完整的自定义实现模板, 可供其他模块参考
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonCharacter, Log, All);
// 角色能力的Category, 
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonCharacterAbility, Log, All);
// 角色移动的Category, 和LogNeonCMC重复了, 可以考虑去掉一个
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonCharacterMovement, Log, All);
// PCG的Category
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonPCG, Log, All);
// 相机的Category
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonCamera, Log, All);
// AI日志Category
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAI, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAICharacter, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIBot, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIActor, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIMovement, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIPathFollow, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIBehavior, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIState, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIStateTree, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIHatred, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIPerception, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAISpawn, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIDelivery, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIInvasion, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIData, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIEnvironment, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIInteraction, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIWeapon, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIVolume, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIDebug, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIDismemberment, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAIPerformance, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonSquad, Log, All);
// VMM的日志Category, 目前所有的VMM統一, 如果要细分, 可自行定义
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonVMM, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonHeroVmmData, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonHeroVmmAnimLayer, Log, All);
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonHeroVmmJump, Log, All);
// DS -> DS的Category
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonDsLogic, Log, All);
// UI的标签
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonUI, Log, All);
// 工具或者工具类的Category
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonTools, Log, All);
// 抛体的Category
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonProjectile, Log, All);
// 音频的Category
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonAudio, Log, All);
// 武器的Category
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonWeapon, Log, All);
//装备的Category
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonEquipment, Log, All);

// 伤害计算Category
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonDamage, Log, All);

// 受击反馈Category
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonHitReaction, Log, All);


// NeonLog日志参数
struct FNeonLogParams
{
	// Log是否启用
	bool bLogEnable = false;
	// VLog是否启用
	bool bVLogEnable = false; 
	// Screen日志是否启用
	bool bScreenEnable = false; 
	// 是否使用自定义日志前缀
	bool bUseCustomLogPrefix = false;
	// 自定义日志前缀
	FString CustomLogPrefix;
	// 是否启用自定义屏幕输出函数
	bool bUseCustomScreenFunction = false;
	// 下面参数参考: AddOnScreenDebugMessage
	int32 Key = 1;
	float TimeToDisplay = -1.f;
	double LogTime = 0.f;
	FColor DisplayColor = FColor::Green;
	bool bNewerOnTop = true;
	FVector2D TextScale = FVector2D::UnitVector;
	FVector2D MessageXY;
	FString LogString;

	FNeonLogParams()
	{
		MessageXY.X = 100;
		MessageXY.Y = 40;
	}
};

namespace NeonLog
{
	extern FNeonLogParams _gNeonLogParams_;

	const int32 NeonDefaultScreenKey = 101;
	const int32 NeonCharacterScreenKey = 102;
}

/* 
日志模块的功能:

1.在尝试收敛, Log, VLog, Screen到本模块, 接管所有的日志, 并且可以定制日志前缀，定制屏幕日志;
 
2.期望可以使用全局配置/GM命令/编辑器Setting动态的开关日志, 包括Log, VLog, Screen, 收敛这些日志的开关配置, 可以动态控制;
 
3.定义每一种分类LogNeonCharacter/LogNeonCharacterAbility/LogNeonCharacterMovement等, 明确知道模块日志;
 
4.日志级别：支持和UE一样级别的日志;
 
5.条件日志：新增Important级别(可以取名叫其他任意的名字, 使用NEON_UE_CLOG宏打印);

6.单独的UNeonLogSetting::NeonPrintString/UNeonLogSetting::NeonPrintText日志, 可以控制是否输出到屏幕;
*/
//////////////////////////////////////////////////////////////////////////
/* 
使用方法：
步骤1:
	定义日志分类->
	NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonDefault, Log, All);
步骤2:
	实现日志条件方法->
	方法的名字(日志分类 + 日志级别), 一般实现Log和Error级别即可;
	具体实现参考已经实现的函数即可;
	static void LogNeonDefaultLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDefaultError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDefaultFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);

	注：所有的日志条件必须, CVar_NeonGlobaleLog是并且的关系, 方便后续开启和关闭日志
步骤3:
	实现屏幕打印函数->
	方法的名字(日志分类 + Screen), 不能取其他名字, 可以是空实现;
	static void LogNeonDefaultScreen(UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
步骤4：
	自定义日志条件方法->
	方法的名字(日志分类 + 自定义名字), 此条件方法只能用NEON_UE_CLOG输出, 默认是Log级别;
	此方法建议用于一些关键流程的日志追踪, 单独定义条件;
	static void LogNeonDefaultImportant(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
步骤5:
	使用方法->
	比原生的UE_LOG多传入一个参数就是UObject, 此参数可以为nullptr;

	#define NEON_UE_LOG(_NeonLog_UObject_, _NeonLog_Category_, _NeonLog_Level_, _NeonLog_Format_, ...)
	#define NEON_UE_CLOG(_NeonLog_UObject_, _NeonLog_Category_, _NeonLog_Level_, _NeonLog_Format_, ...)
	参数含义:
	_NeonLog_UObject_: 比如下面使用, LyraCharacter为继承UObject的类对象, 如果在不存在UObject对象, 传入nullptr
	_NeonLog_Category_: UE日志的Category
	_NeonLog_Level_: 类似UE的Log, Error
	_NeonLog_Format_: 等同于UE日志的格式化方式

	NEON_UE_LOG(this, LogNeonDefault, Log, TEXT("%d, %s, %f"), 12345, *FString("AAAAAAAAAABC"), 56789.123);

	NEON_UE_CLOG和NEON_UE_LOG的区别：
	NEON_UE_CLOG, C的意思就是条件Condition, 可以自定义条件输出;
	新增加自定义_NeonLog_Level_的日志, 可以自定义_NeonLog_Level_的名字, 底层本质使用的是Log;
	比如: NEON_UE_CLOG(this, LogNeonDefault, Important, TEXT("%d, %s, %f"), 12345, *FString("AAAAAAAAAABC"), 56789.123);
	_NeonLog_Level_ = Important, 使用的条件函数是
	static void LogNeonCharacterImportant(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	主要是用于自定义一些关键路径日志, 但是又不想和原生的条件一致;

*/

UCLASS(MinimalAPI, Config=Game, DefaultConfig, meta=(DisplayName="Neon Log Settings"))
class UNeonLogSetting : public UDeveloperSettings
{
	GENERATED_BODY()

	// 这两个函数期望只是脚本使用, C++禁止
#pragma region LogNeonScript
public:
	// 参考UKismetSystemLibrary::PrintString的注释
	UFUNCTION(BlueprintCallable, meta = (WorldContext = "WorldContextObject", CallableWithoutWorldContext, Keywords = "neonlog print", AdvancedDisplay = "2", DevelopmentOnly), Category = "NeonScript | Screen")
	static void NeonPrintString(const UObject* WorldContextObject, const FString& InString = FString(TEXT("NeonLog, Hello!")), bool bPrintToScreen = true, bool bPrintToLog = true, FLinearColor TextColor = FLinearColor(0.0f, 0.66f, 1.0f), float Duration = 2.f, const FName Key = NAME_None);

	// 参考UKismetSystemLibrary::PrintText的注释
	UFUNCTION(BlueprintCallable, meta = (WorldContext = "WorldContextObject", CallableWithoutWorldContext, Keywords = "netlog", AdvancedDisplay = "2", DevelopmentOnly), Category = "NeonScript | Screen")
	static void NeonPrintText(const UObject* WorldContextObject, const FText InText = INVTEXT("NeonLog, Hello!"), bool bPrintToScreen = true, bool bPrintToLog = true, FLinearColor TextColor = FLinearColor(0.0f, 0.66f, 1.0f), float Duration = 2.f, const FName Key = NAME_None);

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonScript | Screen")
	bool bNeonScriptScreenLog = false;
#pragma endregion LogNeonScript

#pragma region LogNeonDefault
public:
	static void LogNeonDefaultVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDefaultLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDefaultDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDefaultWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDefaultError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDefaultFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDefaultImportant(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDefaultScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonDefault | Log")
	bool bNeonDefaultLogLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonDefault | Log")
	bool bNeonDefaultLogVLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonDefault | Log")
	bool bNeonDefaultLogScreen = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonDefault | Important")
	bool bNeonDefaultImportantLog = true;
#pragma endregion LogNeonDefault

#pragma region LogNeonCharacter
public:
	static void LogNeonCharacterVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterImportant(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonCharacter | Log")
	bool bNeonCharacterLogLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonCharacter | Log")
	bool bNeonCharacterLogVLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonCharacter | Log")
	bool bNeonCharacterLogScreen = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonCharacter | Important")
	bool bNeonCharacterImportantLog = true;
#pragma endregion LogNeonCharacter

#pragma region LogNeonWeapon
	static void LogNeonWeaponVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonWeaponLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonWeaponWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonWeaponError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonWeaponImportant(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonWeaponScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	static void PreProcessWeaponAndEquipmentNeedLogState(const UObject* Object, FNeonLogParams* NeonLogParamsPtr = nullptr);

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonWeapon | Log")
	bool bNeonWeaponLogLog = true;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonWeapon | Log")
	bool bNeonWeaponLogVLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonWeapon | Important")
	bool bNeonWeaponImportantLog = true;
#pragma endregion LogNeonWeapon
	
#pragma region LogNeonEquipment
	static void LogNeonEquipmentVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonEquipmentLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonEquipmentWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonEquipmentError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonEquipmentImportant(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonEquipmentScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
	
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonEquipment | Log")
	bool bNeonEquipmentLogLog = true;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonEquipment | Log")
	bool bNeonEquipmentLogVLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonEquipment | Important")
	bool bNeonEquipmentImportantLog = true;

#pragma endregion LogNeonEquipment
	
#pragma region LogNeonCharacterAbility
public:
	static void LogNeonCharacterAbilityVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterAbilityLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterAbilityDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterAbilityWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterAbilityError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterAbilityFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterAbilityImportant(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCharacterAbilityScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonCharacterAbility

#pragma region LogTemp
public:
	static void LogTempVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogTempLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogTempDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogTempWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogTempError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogTempFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogTempScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogTemp

#pragma region LogNeonPCG
public:
	static void LogNeonPCGVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonPCGLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonPCGDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonPCGWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonPCGError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonPCGFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonPCGScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonPCG

#pragma region LogNeonCamera
public:
	static void LogNeonCameraVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCameraLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCameraDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCameraWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCameraError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCameraFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCameraScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonCamera

#pragma region LogNeonAI
public:
	static void LogNeonAIVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAILog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAI

#pragma region LogNeonAICharacter
public:
	static void LogNeonAICharacterVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAICharacterLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAICharacterDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAICharacterWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAICharacterError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAICharacterFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAICharacterScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAICharacter

#pragma region LogNeonAIBot
public:
	static void LogNeonAIBotVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIBotLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIBotDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIBotWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIBotError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIBotFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIBotScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIBot

#pragma region LogNeonAIActor
public:
	static void LogNeonAIActorVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIActorLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIActorDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIActorWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIActorError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIActorFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIActorScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIActor

#pragma region LogNeonAIMovement
public:
	static void LogNeonAIMovementVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIMovementLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIMovementDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIMovementWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIMovementError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIMovementFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIMovementScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIMovement

#pragma region LogNeonAIPathFollow
public:
	static void LogNeonAIPathFollowVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPathFollowLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPathFollowDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPathFollowWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPathFollowError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPathFollowFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPathFollowScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIPathFollow

#pragma region LogNeonAIBehavior
public:
	static void LogNeonAIBehaviorVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIBehaviorLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIBehaviorDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIBehaviorWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIBehaviorError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIBehaviorFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIBehaviorScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIBehavior

#pragma region LogNeonAIState
public:
	static void LogNeonAIStateVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIStateLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIStateDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIStateWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIStateError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIStateFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIStateScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIState

#pragma region LogNeonAIStateTree
public:
	static void LogNeonAIStateTreeVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIStateTreeLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIStateTreeDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIStateTreeWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIStateTreeError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIStateTreeFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIStateTreeScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIStateTree

#pragma region LogNeonAIHatred
public:
	static void LogNeonAIHatredVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIHatredLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIHatredDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIHatredWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIHatredError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIHatredFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIHatredScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIHatred

#pragma region LogNeonAIPerception
public:
	static void LogNeonAIPerceptionVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPerceptionLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPerceptionDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPerceptionWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPerceptionError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPerceptionFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPerceptionScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIPerception

#pragma region LogNeonAISpawn
public:
	static void LogNeonAISpawnVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAISpawnLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAISpawnDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAISpawnWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAISpawnError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAISpawnFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAISpawnScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAISpawn

#pragma region LogNeonAIDelivery
public:
	static void LogNeonAIDeliveryVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDeliveryLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDeliveryDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDeliveryWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDeliveryError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDeliveryFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDeliveryScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIDelivery

#pragma region LogNeonAIInvasion
public:
	static void LogNeonAIInvasionVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIInvasionLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIInvasionDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIInvasionWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIInvasionError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIInvasionFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIInvasionScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIInvasion

#pragma region LogNeonAIData
public:
	static void LogNeonAIDataVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDataLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDataDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDataWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDataError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDataFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDataScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIData

#pragma region LogNeonAIEnvironment
public:
	static void LogNeonAIEnvironmentVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIEnvironmentLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIEnvironmentDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIEnvironmentWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIEnvironmentError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIEnvironmentFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIEnvironmentScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIEnvironment

#pragma region LogNeonAIInteraction
public:
	static void LogNeonAIInteractionVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIInteractionLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIInteractionDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIInteractionWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIInteractionError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIInteractionFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIInteractionScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIInteraction

#pragma region LogNeonAIWeapon
public:
	static void LogNeonAIWeaponVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIWeaponLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIWeaponDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIWeaponWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIWeaponError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIWeaponFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIWeaponScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIWeapon

#pragma region LogNeonAIVolume
public:
	static void LogNeonAIVolumeVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIVolumeLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIVolumeDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIVolumeWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIVolumeError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIVolumeFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIVolumeScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIVolume

#pragma region LogNeonAIDebug
public:
	static void LogNeonAIDebugVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDebugLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDebugDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDebugWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDebugError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDebugFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDebugScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIDebug

#pragma region LogNeonAIDismemberment
public:
	static void LogNeonAIDismembermentVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDismembermentLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDismembermentDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDismembermentWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDismembermentError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDismembermentFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIDismembermentScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIDismemberment

#pragma region LogNeonAIPerformance
public:
	static void LogNeonAIPerformanceVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPerformanceLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPerformanceDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPerformanceWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPerformanceError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPerformanceFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAIPerformanceScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAIPerformance

#pragma region LogNeonSquad
public:
	static void LogNeonSquadVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSquadLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSquadDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSquadWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSquadError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSquadFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSquadScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonSquad

#pragma region LogNeonVMM
public:
	static void LogNeonVMMVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonVMMLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonVMMDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonVMMWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonVMMError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonVMMFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonVMMScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonVMM

	#pragma region LogNeonHeroVmmData
public:
	static void LogNeonHeroVmmDataVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmDataLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmDataDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmDataWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmDataError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmDataFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmDataScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHeroVmm | Data")
	bool bNeonHeroVmmDataLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHeroVmm | Data")
	bool bNeonHeroVmmDataVLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHeroVmm | Data")
	bool bNeonHeroVmmDataScreen = false;
	
#pragma endregion LogNeonHeroVmmAnimLayer

#pragma region LogNeonHeroVmmAnimLayer
public:
	static void LogNeonHeroVmmAnimLayerVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmAnimLayerLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmAnimLayerDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmAnimLayerWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmAnimLayerError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmAnimLayerFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmAnimLayerScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHeroVmm | AnimLayer")
	bool bNeonHeroVmmAnimLayerLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHeroVmm | AnimLayer")
	bool bNeonHeroVmmAnimLayerVLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHeroVmm | AnimLayer")
	bool bNeonHeroVmmAnimLayerScreen = false;
	
#pragma endregion LogNeonHeroVmmAnimLayer

#pragma region LogNeonHeroVmmJump
public:
	static void LogNeonHeroVmmJumpVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmJumpLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmJumpDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmJumpWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmJumpError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmJumpFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHeroVmmJumpScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHeroVmm | Jump")
	bool bNeonHeroVmmJumpLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHeroVmm | Jump")
	bool bNeonHeroVmmJumpVLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHeroVmm | Jump")
	bool bNeonHeroVmmJumpScreen = false;
	
#pragma endregion LogNeonHeroVmmJump

#pragma region LogNeonDsLogic
public:
	static void LogNeonDsLogicVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDsLogicLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDsLogicDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDsLogicWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDsLogicError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDsLogicFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDsLogicScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonDsLogic

#pragma region LogNeonUI
public:
	static void LogNeonUIVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonUILog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonUIDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonUIWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonUIError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonUIFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonUIScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonUI
	
#pragma region LogNeonTools
public:
	static void LogNeonToolsVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonToolsLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonToolsDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonToolsWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonToolsError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonToolsFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonToolsScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonTools

#pragma region LogNeonProjectile
public:
	static void LogNeonProjectileVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonProjectileLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonProjectileDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonProjectileWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonProjectileError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonProjectileFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonProjectileScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonProjectile

#pragma region LogNeonAudio
public:
	static void LogNeonAudioVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAudioLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAudioDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAudioWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAudioError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAudioFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAudioScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LogNeonAudio

#pragma region LyraLogChannels
public:
	// LogLyra
	static void LogLyraVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogLyraExperience
	static void LogLyraExperienceVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraExperienceLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraExperienceDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraExperienceWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraExperienceError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraExperienceFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraExperienceScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogLyraAbilitySystem
	static void LogLyraAbilitySystemVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraAbilitySystemLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraAbilitySystemDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraAbilitySystemWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraAbilitySystemError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraAbilitySystemFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraAbilitySystemScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogLyraTeams
	static void LogLyraTeamsVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraTeamsLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraTeamsDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraTeamsWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraTeamsError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraTeamsFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogLyraTeamsScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogNeonSettleStat
	static void LogNeonSettleStatVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSettleStatLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSettleStatDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSettleStatWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSettleStatError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSettleStatFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSettleStatScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogNeonBase
	static void LogNeonBaseVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonBaseLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonBaseDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonBaseWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonBaseError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonBaseFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonBaseScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogNeonSkill
	static void LogNeonSkillVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSkillLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSkillDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSkillWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSkillError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSkillFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonSkillScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogNeonAbilitySystem
	static void LogNeonAbilitySystemVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAbilitySystemLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAbilitySystemDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAbilitySystemWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAbilitySystemError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAbilitySystemFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonAbilitySystemScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogNeonGrenade
	static void LogNeonGrenadeVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonGrenadeLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonGrenadeDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonGrenadeWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonGrenadeError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonGrenadeFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonGrenadeScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogNeonItem
	static void LogNeonItemVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonItemLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonItemDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonItemWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonItemError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonItemFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonItemScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogNeonCMC
	static void LogNeonCMCVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCMCLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCMCDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCMCWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCMCError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCMCFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonCMCScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogNeonInteract
	static void LogNeonInteractVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonInteractLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonInteractDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonInteractWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonInteractError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonInteractFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonInteractScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogNeonMap
	static void LogNeonMapVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonMapLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonMapDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonMapWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonMapError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonMapFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonMapScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	// LogNeonTool
	static void LogNeonToolVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonToolLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonToolDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonToolWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonToolError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonToolFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonToolScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
	
	// LogNeonMapWeather
	static void LogNeonMapWeatherVerbose(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonMapWeatherLog(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonMapWeatherDisplay(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonMapWeatherWarning(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonMapWeatherError(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonMapWeatherFatal(const UObject* NeonLogObject,bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonMapWeatherScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);
#pragma endregion LyraLogChannels

#pragma region LogNeonDamage
public:
	static void LogNeonDamageVerbose(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDamageLog(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDamageDisplay(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDamageWarning(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDamageError(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDamageFatal(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDamageImportant(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonDamageScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonDamage|Log")
	bool bNeonDamageLogVerbose = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonDamage|Log")
	bool bNeonDamageLogLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonDamage|Log")
	bool bNeonDamageLogScreen = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonDamage|Log")
	bool bNeonDamageLogImportant = false;
#pragma endregion LogNeonDamage

#pragma region LogNeonHitReaction
public:
	static void LogNeonHitReactionVerbose(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHitReactionLog(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHitReactionDisplay(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHitReactionWarning(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHitReactionError(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHitReactionFatal(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHitReactionImportant(const UObject* NeonLogObject, bool& bLogEnable, FNeonLogParams* NeonLogParamsPtr = nullptr);
	static void LogNeonHitReactionScreen(const UObject* NeonLogObject, const FString& NeonLogString, FNeonLogParams* NeonLogParamsPtr = nullptr);

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHitReaction|Log")
	bool bNeonHitReactionLogVerbose = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHitReaction|Log")
	bool bNeonHitReactionLogLog = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHitReaction|Log")
	bool bNeonHitReactionLogScreen = false;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "NeonHitReaction|Log")
	bool bNeonHitReactionLogImportant = true;
#pragma endregion LogNeonHitReaction
};




#if ENABLE_VISUAL_LOG && WITH_EDITOR
// Editor 环境：支持 Log, VLog, Screen
#define NEON_UE_LOG(_NeonLog_UObject_, _NeonLog_Category_, _NeonLog_Level_, _NeonLog_Format_, ...) \
	do \
	{ \
		if (!IsInGameThread()) \
		{ \
			UE_LOG(_NeonLog_Category_, _NeonLog_Level_, _NeonLog_Format_, ## __VA_ARGS__); \
		} \
		else \
		{ \
			bool _bLogEnable_ = false; \
			FNeonLogParams& _NeonLogParams_ = NeonLog::_gNeonLogParams_; \
			/* 核心改动：将 _NeonLog_UObject_ 传给判断函数 */ \
			UNeonLogSetting::_NeonLog_Category_##_NeonLog_Level_(_NeonLog_UObject_, _bLogEnable_, &_NeonLogParams_); \
			if (_bLogEnable_ || _NeonLogParams_.bVLogEnable || _NeonLogParams_.bScreenEnable) \
			{ \
				FString _NeonLogString_; \
				if (_NeonLogParams_.bUseCustomLogPrefix) \
				{ \
					_NeonLogString_ += FString::Printf(TEXT("%s, ") _NeonLog_Format_, *_NeonLogParams_.CustomLogPrefix, ## __VA_ARGS__); \
				} \
				else \
				{ \
					_NeonLogString_ += FString::Printf(TEXT("Function:%s, GFrameCounter:%llu, ") _NeonLog_Format_, *FString(__FUNCTION__), GFrameCounter, ## __VA_ARGS__); \
				} \
				if (_bLogEnable_) \
				{ \
					UE_LOG(_NeonLog_Category_, _NeonLog_Level_, TEXT("%s"), *_NeonLogString_); \
				} \
				if (_NeonLogParams_.bVLogEnable && _NeonLog_UObject_) \
				{ \
					UE_VLOG(_NeonLog_UObject_, _NeonLog_Category_, _NeonLog_Level_, TEXT("%s"), *_NeonLogString_); \
				}\
				if (_NeonLogParams_.bScreenEnable) \
				{ \
					if (_NeonLogParams_.bUseCustomScreenFunction) \
					{ \
						UNeonLogSetting::_NeonLog_Category_##Screen(_NeonLog_UObject_, _NeonLogString_, &_NeonLogParams_); \
					} \
					else \
					{ \
						GEngine->AddOnScreenDebugMessage(_NeonLogParams_.Key, _NeonLogParams_.TimeToDisplay, _NeonLogParams_.DisplayColor, *_NeonLogString_, _NeonLogParams_.bNewerOnTop, _NeonLogParams_.TextScale); \
					} \
				} \
			} \
		} \
	} while (0);
#else
// 非 Editor 环境：仅支持 Log, Screen
#define NEON_UE_LOG(_NeonLog_UObject_, _NeonLog_Category_, _NeonLog_Level_, _NeonLog_Format_, ...) \
	do \
	{ \
		if (!IsInGameThread()) \
		{ \
			UE_LOG(_NeonLog_Category_, _NeonLog_Level_, _NeonLog_Format_, ## __VA_ARGS__); \
		} \
		else \
		{ \
			bool _bLogEnable_ = false; \
			FNeonLogParams& _NeonLogParams_ = NeonLog::_gNeonLogParams_; \
			UNeonLogSetting::_NeonLog_Category_##_NeonLog_Level_(_NeonLog_UObject_, _bLogEnable_, &_NeonLogParams_); \
			if (_bLogEnable_ || _NeonLogParams_.bScreenEnable) \
			{ \
				FString _NeonLogString_; \
				if (_NeonLogParams_.bUseCustomLogPrefix) \
				{ \
					_NeonLogString_ += FString::Printf(TEXT("%s, ") _NeonLog_Format_, *_NeonLogParams_.CustomLogPrefix, ## __VA_ARGS__); \
				} \
				else \
				{ \
					_NeonLogString_ += FString::Printf(TEXT("Function:%s, GFrameCounter:%llu, ") _NeonLog_Format_, *FString(__FUNCTION__), GFrameCounter, ## __VA_ARGS__); \
				} \
				if (_bLogEnable_) \
				{ \
					UE_LOG(_NeonLog_Category_, _NeonLog_Level_, TEXT("%s"), *_NeonLogString_); \
				} \
				if (_NeonLogParams_.bScreenEnable) \
				{ \
					if (_NeonLogParams_.bUseCustomScreenFunction) \
					{ \
						UNeonLogSetting::_NeonLog_Category_##Screen(_NeonLog_UObject_, _NeonLogString_, &_NeonLogParams_); \
					} \
					else \
					{ \
						GEngine->AddOnScreenDebugMessage(_NeonLogParams_.Key, _NeonLogParams_.TimeToDisplay, _NeonLogParams_.DisplayColor, *_NeonLogString_, _NeonLogParams_.bNewerOnTop, _NeonLogParams_.TextScale); \
					} \
				} \
			} \
		} \
	} while(0);
#endif


//////////////////////////////////////////////////////////////////////////
// NEON_UE_CLOG 宏定义 (Condition Log, 自定义条件级别)

#if ENABLE_VISUAL_LOG && WITH_EDITOR
#define NEON_UE_CLOG(_NeonLog_UObject_, _NeonLog_Category_, _NeonLog_Level_, _NeonLog_Format_, ...) \
	do \
	{ \
		if (!IsInGameThread()) \
		{ \
		} \
		else \
		{ \
			bool _bLogEnable_ = false; \
			FNeonLogParams& _NeonLogParams_ = NeonLog::_gNeonLogParams_; \
			/* 使用自定义 Level 对应的条件函数判断，但底层输出固定为 Log 级别 */ \
			UNeonLogSetting::_NeonLog_Category_##_NeonLog_Level_(_NeonLog_UObject_, _bLogEnable_, &_NeonLogParams_); \
			if (_bLogEnable_ || _NeonLogParams_.bVLogEnable || _NeonLogParams_.bScreenEnable) \
			{ \
				FString _NeonLogString_; \
				if (_NeonLogParams_.bUseCustomLogPrefix) \
				{ \
					_NeonLogString_ += FString::Printf(TEXT("%s, ") _NeonLog_Format_, *_NeonLogParams_.CustomLogPrefix, ## __VA_ARGS__); \
				} \
				else \
				{ \
					_NeonLogString_ += FString::Printf(TEXT("Function:%s, GFrameCounter:%llu, ") _NeonLog_Format_, *FString(__FUNCTION__), GFrameCounter, ## __VA_ARGS__); \
				} \
				if (_bLogEnable_) \
				{ \
					UE_LOG(_NeonLog_Category_, Log, TEXT("%s"), *_NeonLogString_); \
				} \
				if (_NeonLogParams_.bVLogEnable && _NeonLog_UObject_) \
				{ \
					UE_VLOG(_NeonLog_UObject_, _NeonLog_Category_, Log, TEXT("%s"), *_NeonLogString_); \
				}\
				if (_NeonLogParams_.bScreenEnable) \
				{ \
					if (_NeonLogParams_.bUseCustomScreenFunction) \
					{ \
						UNeonLogSetting::_NeonLog_Category_##Screen(_NeonLog_UObject_, _NeonLogString_, &_NeonLogParams_); \
					} \
					else \
					{ \
						GEngine->AddOnScreenDebugMessage(_NeonLogParams_.Key, _NeonLogParams_.TimeToDisplay, _NeonLogParams_.DisplayColor, *_NeonLogString_, _NeonLogParams_.bNewerOnTop, _NeonLogParams_.TextScale); \
					} \
				} \
			} \
		} \
	} while (0);
#else
#define NEON_UE_CLOG(_NeonLog_UObject_, _NeonLog_Category_, _NeonLog_Level_, _NeonLog_Format_, ...) \
	do \
	{ \
		if (!IsInGameThread()) \
		{ \
		} \
		else \
		{ \
			bool _bLogEnable_ = false; \
			FNeonLogParams& _NeonLogParams_ = NeonLog::_gNeonLogParams_; \
			UNeonLogSetting::_NeonLog_Category_##_NeonLog_Level_(_NeonLog_UObject_, _bLogEnable_, &_NeonLogParams_); \
			if (_bLogEnable_ || _NeonLogParams_.bScreenEnable) \
			{ \
				FString _NeonLogString_; \
				if (_NeonLogParams_.bUseCustomLogPrefix) \
				{ \
					_NeonLogString_ += FString::Printf(TEXT("%s, ") _NeonLog_Format_, *_NeonLogParams_.CustomLogPrefix, ## __VA_ARGS__); \
				} \
				else \
				{ \
					_NeonLogString_ += FString::Printf(TEXT("Function:%s, GFrameCounter:%llu, ") _NeonLog_Format_, *FString(__FUNCTION__), GFrameCounter, ## __VA_ARGS__); \
				} \
				if (_bLogEnable_) \
				{ \
					UE_LOG(_NeonLog_Category_, Log, TEXT("%s"), *_NeonLogString_); \
				} \
				if (_NeonLogParams_.bScreenEnable) \
				{ \
					if (_NeonLogParams_.bUseCustomScreenFunction) \
					{ \
						UNeonLogSetting::_NeonLog_Category_##Screen(_NeonLog_UObject_, _NeonLogString_, &_NeonLogParams_); \
					} \
					else \
					{ \
						GEngine->AddOnScreenDebugMessage(_NeonLogParams_.Key, _NeonLogParams_.TimeToDisplay, _NeonLogParams_.DisplayColor, *_NeonLogString_, _NeonLogParams_.bNewerOnTop, _NeonLogParams_.TextScale); \
					} \
				} \
			} \
		} \
	} while(0);
#endif
