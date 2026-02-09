// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SkillMaterialMappingComponent.h"
#include "Components/MeshComponent.h"
#include "Components/ActorComponent.h"
#include "CharacterAppearanceComponent.generated.h"

class UGroomComponent;
enum class ESkillEffectStatus : uint8;
class USkillMaterialMappingComponent;
class UMaterialInstanceDynamic;

UCLASS(Blueprintable, Meta=(BlueprintSpawnableComponent))
class NEONGAME_API UCharacterAppearanceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCharacterAppearanceComponent();

public:
	/** 每次开始替换材质时的准备逻辑 */
	UFUNCTION(BlueprintCallable)
	void InitializeSkillMaterialOverride();

	UFUNCTION(BlueprintCallable)
	void StartFadeOutForSkillEffect(ESkillEffectStatus SkillEffectStatus, float Duration = 1.f);

	UFUNCTION(BlueprintCallable)
	void StartFadeInForSkillEffect(float Duration = 1.f);
	
	/**
	 * 
	 * @param InMeshComponents 当前角色身上所有的MeshComponent, 包括AttachActor身上的MeshComponent
	 */
	void SetOwnedMeshComponents(const TArray<UMeshComponent*>& InMeshComponents)
	{
		for (UMeshComponent* IterMeshComp : InMeshComponents)
		{
			if (!ShouldIgnoreMeshComponentByTags(IterMeshComp, SkillMaterialMappingComponent->GetIgnoreMeshComponentTags()))
			{
				OwnedMeshComponents.AddUnique(IterMeshComp);
			}
		}
	}

	void RestoreAllMaterialOverrides();

	// 在MeshComponent动态附加时调用此接口
	void NotifyMeshAttachedAndApplyMaterial(UMeshComponent* AttachedMeshComponent);

	// 在MeshComponent动态移除时调用此接口  
	void NotifyMeshDetachedAndRestoreMaterial(UMeshComponent* DetachedMeshComponent);

protected:
	virtual void InitializeComponent() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void RegisterMeshForMaterialOverride(ESkillEffectStatus SkillEffectStatus, UMeshComponent* InMeshComponent);
	void UpdateFadeProgress();
	void StartFadeProgressTimer();
	void ClearCacheData();

	bool ShouldIgnoreMeshComponentByTags(const UMeshComponent* MeshComponent, const TArray<FName>& IgnoreTags) const
	{
		if (!MeshComponent)
			return true;

		for (const FName& Tag : MeshComponent->ComponentTags)
		{
			if (IgnoreTags.Contains(Tag))
				return true;
		}

		return false;
	}

	bool ShouldApplySkillMaterialToMesh(UMeshComponent* InMeshComponent, const ESkillEffectStatus SkillEffectStatus);
	bool ShouldRestoreMaterialForMesh(UMeshComponent* InMeshComponent);

	void ApplyMaterialOverrideAndScalarParam(ESkillEffectStatus SkillEffectStatus, UMeshComponent* InMeshComponent);
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Appearance|Fade")
	FName ParameterName = TEXT("ProgressValue");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Appearance|Fade")
	float InitialValue = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Appearance|Fade")
	float FadeOutValue = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Appearance|Fade")
	float FadeInValue = 2.f;
	
private:
	UPROPERTY(Transient)
	TObjectPtr<USkillMaterialMappingComponent> SkillMaterialMappingComponent;

	/**
	 * 存储当前Actor身上所有的SkeletalMeshComponent
	 * 可能是角色的材质也可能是武器的材质
	 */
	UPROPERTY()
	TArray<TObjectPtr<UMeshComponent>> OwnedMeshComponents;

	// 当前需要替换材质的组件
	UPROPERTY()
	TArray<TObjectPtr<UMeshComponent>> MaterialOverriddenMeshComponents;

#pragma region Fade相关参数
	// 是否已经初始化过数据
	bool bHasInitializedData;
	// 当前的技能效果状态
	ESkillEffectStatus CurrentSkillEffectStatus = ESkillEffectStatus::Invisibility;
	// 渐隐/渐显相关状态参数
	float FadeOutDuration;
	float FadeInDuration;
	float CurrentFadeTime;
	float CurrentFadeValue;
	// 从渐隐过渡到渐显时的CurrentFadeValue
	float TransitionValue;
	// 从渐隐过渡到渐显时的CurrentFadeTime
	float TransitionTime;

	// 状态标记
	bool bIsFadingOut;
	bool bIsFadingIn;
	bool bHasFadeOutCompleted;
	bool bHasFadeInCompleted;
	// 当前是否处于Fade状态
	bool bIsInAnyFadeProcess;

	FTimerHandle AllFadesUpdateTimerHandle;
#pragma endregion
};
