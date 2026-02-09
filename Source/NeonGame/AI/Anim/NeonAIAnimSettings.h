#pragma once

#include "AI/NeonAISettings.h"
#include "NeonAIAnimSettings.generated.h"

UCLASS()
class UNeonAIAnimSettings : public UNeonAIModuleSettings
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static const UNeonAIAnimSettings* Get()
	{
		return GetDefault<UNeonAIAnimSettings>();
	}

private:
	// 姿态标签：休闲
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="Stance")
	FGameplayTag StanceTag_Relax1;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="Stance")
	FGameplayTag StanceTag_Relax2;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="Stance")
	FGameplayTag StanceTag_Relax3;

	// 姿态标签：战斗
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="Stance")
	FGameplayTag StanceTag_Combat1;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="Stance")
	FGameplayTag StanceTag_Combat2;
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="Stance")
	FGameplayTag StanceTag_Combat3;

	// 姿态标签：一级受伤
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="Stance")
	FGameplayTag StanceTag_Injured1;

	// 姿态标签：二级受伤
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="Stance")
	FGameplayTag StanceTag_Injured2;

	// 姿态标签：三级受伤
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="Stance")
	FGameplayTag StanceTag_Injured3;

	// 步态标签：走
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="Gait")
	FGameplayTag GaitTag_Walk;

	// 步态标签：跑
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="Gait")
	FGameplayTag GaitTag_Run;
	
	// 步态标签：冲刺
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="Gait")
	FGameplayTag GaitTag_Sprint;

	// 旋转模式标签：目标
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="RotationMode")
	FGameplayTag RotationModeTag_Targeted;

	// 旋转模式标签：枢轴
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category="RotationMode")
	FGameplayTag RotationModeTag_Pivotal;

public:
	// 获取步态标签
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetGaitTagWalk();
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetGaitTagRun();
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetGaitTagSprint();
	
	// 获取姿态标签
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetStanceTagRelax1();
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetStanceTagRelax2();
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetStanceTagRelax3();
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetStanceTagCombat1();
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetStanceTagCombat2();
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetStanceTagCombat3();
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetStanceTagInjured1();
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetStanceTagInjured2();
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetStanceTagInjured3();
	
	// 获取旋转模式标签
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetRotationModeTagTargeted();
	UFUNCTION(BlueprintCallable)
	static const FGameplayTag& GetRotationModeTagPivotal();

#if WITH_EDITOR
	// Tag组合机制
	UFUNCTION(BlueprintCallable)
	static TArray<FString> GetAllStanceGaitCombinations();
	UFUNCTION(BlueprintCallable)
	static bool ParseStanceGaitCombination(const FString& Combination, FGameplayTag& OutStanceTag, FGameplayTag& OutGaitTag);
	UFUNCTION(BlueprintCallable)
	static FString CreateStanceGaitCombination(const FGameplayTag& StanceTag, const FGameplayTag& GaitTag);
#endif
};
