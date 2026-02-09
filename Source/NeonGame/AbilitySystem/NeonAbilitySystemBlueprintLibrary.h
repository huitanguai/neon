// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LyraAbilitySystemComponent.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/EngineTypes.h"
#include "NeonAbilitySystemBlueprintLibrary.generated.h"

class UNeonAbilityTask_WaitDelayWithParam;
struct FGenericTeamId;
struct FBeaconConfig;
struct FGameplayTag;
class ULyraAbilitySystemComponent;
struct FHitResult;
class ALyraCharacter;
class ANeonControllableCharacter;
class UNeonGameplayAbility;
class UNeonGameplayAbility_Shin_TacticalAbility;
class ANeonCharacterBase;
class UGameplayAbility;
class UInputMappingContext;
class ALyraPlayerController;
class UAbilitySystemComponent;
struct FGameplayCueParameters;
struct FWaitDelayParams;

USTRUCT(BlueprintType)
struct FNeonSkillTraceResult
{
	GENERATED_BODY();

	// 正常射线检测
	UPROPERTY(BlueprintReadOnly)
	bool bHasBlockingHit = false;

	// 可能包括备用射线检测
	UPROPERTY(BlueprintReadOnly)
	bool bHitLegal = false;

	// 是否路径上有Pawn
	UPROPERTY(BlueprintReadOnly)
	bool bPawnBlockingPath = false;

	UPROPERTY(BlueprintReadOnly)
	FHitResult Hit;
};


/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonAbilitySystemBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Ability|TargetData")
	static FRotator GetPreplaceDataFormTargetData(const FGameplayAbilityTargetDataHandle& TargetData, int32 Index, FHitResult& HitResult);

	/**
	 * 创建InstancedStruct的GameplayAbilityTargetData
	 * @return FGameplayAbilityTargetDataHandle 返回目标数据的句柄
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|TargetData")
	static FGameplayAbilityTargetDataHandle MakeInstancedStructFormTargetData(const FInstancedStruct& InstancedStruct);

	/**
	 * 获取InstancedStruct通过GameplayAbilityTargetData来获取
	 * @return FInstancedStruct 返回InstancedStruct
	 */
	UFUNCTION(BlueprintPure, Category = "Ability|TargetData")
	static FInstancedStruct GetInstancedStructFormTargetData(const FGameplayAbilityTargetDataHandle& TargetData, int32 Index = 0);
	
	UFUNCTION(BlueprintCallable, Category = "Ability|AbilitySystem")
	static void ClearAbilitiesEffectsAttributesFromASC(UAbilitySystemComponent* LyraASC);

	UFUNCTION(BlueprintCallable, Category = "Ability|AbilitySystem")
	static void ClearAbilitiesEffectsFromASC(UAbilitySystemComponent* LyraASC);

	UFUNCTION(BlueprintCallable, Category = "Ability|AbilitySystem")
	static void RemoveInputMappingForController(const APlayerController* PlayerController, UInputMappingContext* InputMapping);

	UFUNCTION(BlueprintCallable, Category="Ability|AbilitySystem")
	static bool HasAbility(UAbilitySystemComponent* LyraASC, TSubclassOf<UGameplayAbility> AbilityClass);

	UFUNCTION(BlueprintPure, Category = "Ability|AbilitySystem")
	static bool IsAbilityActiveByTags(UAbilitySystemComponent* LyraASC,const FGameplayTagContainer& AbilityTags);

	UFUNCTION(BlueprintCallable, Category="Ability|AbilitySystem")
	static bool IsAbilityActiveByClass(UAbilitySystemComponent* LyraASC, TSubclassOf<UNeonGameplayAbility> AbilityClass);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Ability|AbilitySystem", meta = (ToolTip = "诱饵生成时间"))
	static bool HasDetonationReachedMinTime(UAbilitySystemComponent* LyraASC, TSubclassOf<UNeonGameplayAbility_Shin_TacticalAbility> AbilityClass, float DetonationTime);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Ability|AbilitySystem")
	static ANeonAIBotCharacterBase* GetBaitFromAbilityInstance(UAbilitySystemComponent* LyraASC, TSubclassOf<UNeonGameplayAbility_Shin_TacticalAbility> AbilityClass);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Ability|AbilitySystem")
	static bool GetCameraPositionAndDirection(ALyraCharacter* Character, FVector& Pos, FVector& Dir);

	/** 
	 * 获取屏幕准星位置的世界坐标
	 * @return HitResult 命中数据
	 */
	UFUNCTION(BlueprintCallable, Category="Ability|AbilitySystem")
	static bool FindReticleTarget(ALyraCharacter* Character, FDataRegistryId RegistryId, FHitResult& HitResult);

	/** 
	 * 通用屏幕准星位置的世界坐标 TODO: 通过 FNeonSkillTraceResult返回值
	 * @return bool 点是否符合要求
	 */
	UFUNCTION(BlueprintCallable, Category="Ability|AbilitySystem")
	static bool PerformTrace(FHitResult& OutHit, const FNeonSkillTraceConfig& TraceConfig, const UWorld* World, const FVector& TraceStart,
	                         const FVector& TraceDir, const TArray<AActor*>& IgnoreActor, ECollisionChannel TraceChannel);

	// TODO Trace Config Extracted as input parameter
	UFUNCTION(BlueprintCallable)
	static bool GetAimHitLocation(AActor* Owner, FVector& OutLocation, float MaxRange = 10000.f);
	
	UFUNCTION(BlueprintCallable, Category="Ability|AbilitySystem")
	static bool GetAimHitResult(AActor* Owner, FHitResult& OutHit, float MaxRange = 10000.f);

	/** 
	 * 判断屏幕准星位置能否放置信标 TODO: 通过 FNeonSkillTraceResult返回值
	 * @return bool 准星位置是否存在碰撞
	 * @return ImpartPoint 命中点坐标
	 * @return bHitLegal 命中点是否合法
	 * @return bHitPawn 是否存在Pawn遮挡
	*/
	UFUNCTION(BlueprintCallable, Category = "Ability|AbilitySystem")
	static bool CheckReticleTarget(ALyraCharacter* Character, FDataRegistryId RegistryId, FVector& ImpartPoint, bool& bHitLegal, bool& bHitPawn);

	UFUNCTION(BlueprintCallable)
	static EObjectTypeQuery ConvertToObjectType(ECollisionChannel CollisionChannel);

	UFUNCTION(BlueprintCallable)
	static ETraceTypeQuery ConvertToTraceType(ECollisionChannel CollisionChannel);

	/** 是否启用无限冷却和充能 */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	static bool IsInfiniteCooldownAndChargesEnabled(const ULyraAbilitySystemComponent* LyraASC);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	static void SetInvincible(ULyraAbilitySystemComponent* LyraASC, bool bInvincible);

	/**
	 * 减少指定技能Tag的冷却时间
	 * 
	 * @param PlayerController	玩家控制器
	 * @param AbilityTag		技能Tag
	 * @param ReductionValue	冷却减少值
	 * @param ReductionType		冷却减少类型
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|AbilitySystem")
	static void ReduceCooldownWithMatchingTag(ALyraPlayerController* PlayerController, const FGameplayTag AbilityTag, const FGameplayTag CooldownTag, const float ReductionValue, EGameplayCooldownReductionType ReductionType);

	UFUNCTION(BlueprintCallable, Category = "Ability|AbilitySystem")
	static void SetTargetedRotationMode(AActor* AvatarActor);

	UFUNCTION(BlueprintCallable, Category = "Ability|AbilitySystem")
	static void SetPivotalRotationMode(AActor* AvatarActor);

	UFUNCTION(BlueprintCallable, Category = "Ability|AbilitySystem")
	static float GetTimerRemaining(UObject* WorldContextObject, FTimerHandle Handle);

	/** 
	 * 获取 GhostTrigger 配置
	 * @param AlertSuppressionDistance  仇恨播报抑制距离
	 * @param ThreatImmunityDistance	伤害仇恨免疫距离
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|AbilitySystem")
	static void GetGhostTriggerConfig(const UAbilitySystemComponent* ASC, float& AlertSuppressionDistance, float& ThreatImmunityDistance);

	UFUNCTION(BlueprintCallable, Category = "Ability|AbilitySystem")
	static FVector GetRemoteAimingLocation(FVector Direction, FVector Location, AActor* OwnerActor,
	                                       float Distance = 5000.f);

	// 得到当前ASC是否有Tags
	UFUNCTION(BlueprintCallable, Category = "Ability|AbilitySystem")
	static bool HasMatchingTags(AActor* Actor, FGameplayTag Tag);

	// 得到当前ILyraTeamAgentInterface 的Team ID
	UFUNCTION(BlueprintPure, Category = "Ability|Team")
	static FGenericTeamId GetTeamIDFromActor(AActor* Actor);

	// 得到当前ILyraTeamAgentInterface 的Team ID
	UFUNCTION(BlueprintPure, Category = "Ability|Team")
	static bool IsTeamIdEqual(FGenericTeamId TeamId1, FGenericTeamId TeamId2);

	UFUNCTION(BlueprintCallable, Category="Ability|Tasks")
	static UNeonAbilityTask_WaitDelayWithParam* AngelScriptCreateWaitDelay(UGameplayAbility* OwningAbility, float Time,FInstancedStruct Params);
	
	UFUNCTION(BlueprintPure, Category = "Ability|AbilitySystem")
	static FBeaconConfig GetBeaconConfigByRegistryId(FDataRegistryId RegistryId);
};
