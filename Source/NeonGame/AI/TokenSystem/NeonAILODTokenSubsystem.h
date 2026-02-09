// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "NeonAILODTokenSubsystem.generated.h"


USTRUCT(BlueprintType)
struct FNeonAITokenInfo
{
	GENERATED_BODY()

	// 占用Token的LOD等级
	int32 LODLevel = 0;
	// Token类型
	FGameplayTag TokenTag;
	// 占用Token的Actor
	TWeakObjectPtr<AActor> OwnerActor;
};

/**
 * 支持AI的Token分级LOD功能的子系统
 */
UCLASS()
class NEONGAME_API UNeonAILODTokenSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void OnWorldEndPlay(UWorld& InWorld) override;
	
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	static UNeonAILODTokenSubsystem* Get(const UObject* WorldObject);

	void PrintDebug(float DeltaTime);
	
    /**c
     * 占用Token
     * @param TokenTag Token类型
     * @param OwnerActor Token所有者
     * @param CurrentLOD 当前LOD级别
     * @return 是否成功占用
     */
    UFUNCTION(BlueprintCallable, Category = "AI Token System")
    bool OccupyToken(const FGameplayTag& TokenTag, AActor* OwnerActor, int32 CurrentLOD = 0);

    /**
     * 移除占用的Token
     * @param OwnerActor Token所有者
     * @param TokenTag 要移除的Token类型（如果为None则移除该Actor的所有Token）
     */
    UFUNCTION(BlueprintCallable, Category = "AI Token System")
    void ReleaseTokenByActor(AActor* OwnerActor, const FGameplayTag& TokenTag);

	/**
	 * 移除所有占用的Token
	 */
	UFUNCTION(BlueprintCallable, Category = "AI Token System")
	void ReleaseAllTokensByActor(AActor* OwnerActor);

	/**
	 * 可以占用Token
	 * @param TokenTag Token类型
	 * @param OwnerActor Token所有者
	 * @param CurrentLOD 当前LOD级别
	 * @return 是否成功占用
	 */
	UFUNCTION(BlueprintCallable, Category = "AI Token System")
	bool CanOccupyToken(const FGameplayTag& TokenTag, AActor* OwnerActor, int32 CurrentLOD = 0) const;
	
private:
	bool CanOccupyTokenInternal(const FGameplayTag& TokenTag, AActor* OwnerActor, int32 CurrentLOD = 0, bool bPrintLog = false) const;
public:
	
    /**
     * 获取可用的Token数量
     * @param TokenTag Token类型
     * @param CurrentLOD 当前LOD级别
     * @return 可用数量
     */
    UFUNCTION(BlueprintCallable, Category = "AI Token System")
    int32 GetAvailableTokens(const FGameplayTag& TokenTag, int32 CurrentLOD = 0) const;
	
    /**
     * 获取特定Actor占用的所有Token
     */
    UFUNCTION(BlueprintCallable, Category = "AI Token System")
    TArray<FGameplayTag> GetOccupiedTokensByActor(AActor* OwnerActor) const;

    /**
     * 强制释放所有Token（用于清理）
     */
    UFUNCTION(BlueprintCallable, Category = "AI Token System")
    void ReleaseAllTokens();

private:
    // 获取特定LOD的最大Token数量
    int32 GetMaxTokensForLOD(const FGameplayTag& TokenTag, int32 LODLevel) const;

    // 获取已占用的Token数量
    int32 GetOccupiedTokenCount(const FGameplayTag& TokenTag, int32 LODLevel) const;

    // 查找Token信息
    FNeonAITokenInfo* FindTokenInfo(AActor* OwnerActor, const FGameplayTag& TokenTag);
    const FNeonAITokenInfo* FindTokenInfo(AActor* OwnerActor, const FGameplayTag& TokenTag) const;

	// 当前占用的Token
	TArray<FNeonAITokenInfo> OccupiedTokens;
};


 
