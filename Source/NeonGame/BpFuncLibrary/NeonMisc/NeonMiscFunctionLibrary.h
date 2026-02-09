
#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Engine/GameInstance.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Internationalization/StringTableRegistry.h"
#include "NeonMiscFunctionLibrary.generated.h"


class UUserWidget;
class UWidgetAnimation;
/**
 * Neon常用蓝图函数封装
 */
UCLASS(Blueprintable)
class NEONGAME_API UNeonMiscFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Neon|Misc")
	static int32 GetStrUtf8CharLen(const FString &TargetStr);

	// 加载所有增量更新补丁
	UFUNCTION(BlueprintCallable, Category = "Neon|Misc")
	static bool LoadAllPatchPaks();

	// 当前是否为包体环境
	UFUNCTION(BlueprintCallable, Category = "Neon|Misc")
	static bool IsPackagedEnv();

	// 测试用，强行触发crash。PS: 内网测试用，shipping及test环境下无效!
	UFUNCTION(BlueprintCallable, Category = "Neon|Misc")
	static void DebugMakeCrashForTest(const FString &DebugTag);

	/**
	 * 使用自定义的键值对映射表来可视化文本
	 * 示例：
	 * FormatPattern = "获得 {ItemName} x {Amount}"
	 * Arguments = { {"ItemName", "金币"}, {"Amount", "100"} }
	 * 返回结果 = "获得 金币 x100"
	 */
	UFUNCTION(BlueprintCallable, Category = "Neon|Misc")
	static FText FormatWithCustomKeys(const FText& FormatPattern, const TMap<FString, FText>& Arguments);
	
	// 获取umg动画
	UFUNCTION(BlueprintCallable, Category = "Neon|Misc")
	static UWidgetAnimation* GetWidgetAnimByName(const UUserWidget* Widget, const FName& Name);

	UFUNCTION(BlueprintCallable, Category = "Neon|Misc")
	static bool IsGMPanelEnableAtFirst();
};
