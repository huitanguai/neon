// Fill out your copyright notice in the Description page of Project Settings.

#include "GroomComponent.h"
#include "CharacterAppearanceComponent.h"
#include "SkillMaterialMappingComponent.h"
#include "TimerManager.h"
#include "AbilitySystem/Abilities/Hero/Hero1003/Bait/InvisibleSkillOverrideMaterialData.h"
#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"


UCharacterAppearanceComponent::UCharacterAppearanceComponent()
	: bHasInitializedData(false)
	, FadeOutDuration(0.f)
	, FadeInDuration(0.f)
	, CurrentFadeTime(0.f)
	, CurrentFadeValue(0.f)
	, TransitionValue(0.f)
	, TransitionTime(0.f)
	, bIsFadingOut(false)
	, bIsFadingIn(false)
	, bHasFadeOutCompleted(false)
	, bHasFadeInCompleted(false)
	, bIsInAnyFadeProcess(false)
{
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	bWantsInitializeComponent = true;
}

void UCharacterAppearanceComponent::InitializeSkillMaterialOverride()
{
	// 每次替换材质前, 为避免上一次材质替换没有完全FadeIn, 所以需要先尝试还原所有材质
	RestoreAllMaterialOverrides();
	// 然后再清除缓存数据
	SkillMaterialMappingComponent->ClearCachedMaterials();
	if (!bHasInitializedData)
	{
		TArray<UMeshComponent*> MeshComponents;
		UNeonBlueprintFunctionLibrary::GetAllMeshComponentsIncludeAttachedActorByClass(GetOwner(), MeshComponents);
		SkillMaterialMappingComponent->CacheMaterialIndicesForMeshComponents(MeshComponents);
		SetOwnedMeshComponents(MeshComponents);
		bHasInitializedData = true;
	}
}

void UCharacterAppearanceComponent::RegisterMeshForMaterialOverride(ESkillEffectStatus SkillEffectStatus, UMeshComponent* InMeshComponent)
{
	MaterialOverriddenMeshComponents.AddUnique(InMeshComponent);

	if (bIsInAnyFadeProcess)
	{
		// 替换并立即应用初始材质值
		ApplyMaterialOverrideAndScalarParam(SkillEffectStatus, InMeshComponent);
	}
}

void UCharacterAppearanceComponent::StartFadeOutForSkillEffect(ESkillEffectStatus SkillEffectStatus, float Duration)
{
	if (OwnedMeshComponents.Num() == 0)
		return;

	FadeOutDuration = Duration;
	CurrentFadeTime = 0.f;
	CurrentFadeValue = 0.f;
	bIsFadingOut = true;
	bIsFadingIn = false;
	bIsInAnyFadeProcess = true;
	CurrentSkillEffectStatus = SkillEffectStatus;

	for (UMeshComponent* InMeshComponent : OwnedMeshComponents)
	{
		if (ShouldApplySkillMaterialToMesh(InMeshComponent, SkillEffectStatus))
		{
			RegisterMeshForMaterialOverride(SkillEffectStatus, InMeshComponent);
		}
	}

	// 启动统一的更新定时器，如果尚未启动
	StartFadeProgressTimer();
}

void UCharacterAppearanceComponent::StartFadeInForSkillEffect(float Duration)
{
	if (OwnedMeshComponents.Num() == 0)
		return;

	FadeInDuration = Duration;
	bIsFadingIn = true;
	bIsFadingOut = false;
	TransitionValue = CurrentFadeValue;
	TransitionTime = CurrentFadeTime;

	// 启动统一的更新定时器，如果尚未启动
	StartFadeProgressTimer();
}

void UCharacterAppearanceComponent::RestoreAllMaterialOverrides()
{
	// 还原之前的材质
	if (MaterialOverriddenMeshComponents.Num() > 0)
	{
		for (auto& MeshComponentIter : MaterialOverriddenMeshComponents)
		{
			SkillMaterialMappingComponent->RestoreOriginalMaterials(MeshComponentIter);
		}
	}

	ClearCacheData();
}

void UCharacterAppearanceComponent::NotifyMeshAttachedAndApplyMaterial(UMeshComponent* AttachedMeshComponent)
{
	// OnChildAttached首次调用时InitializeComponent还没有调用, OnRep_AttachmentReplication调用时InitializeComponent已经调用
	if (!SkillMaterialMappingComponent)
		return;
	
	// 如果Mesh已经被添加到MaterialOverriddenMeshComponents中, 则不需要再次添加
	if (MaterialOverriddenMeshComponents.Contains(AttachedMeshComponent))
		return;
    
	// 根据SkillMaterialDataAsset忽略掉指定Tag的Mesh
	if (ShouldIgnoreMeshComponentByTags(AttachedMeshComponent, SkillMaterialMappingComponent->GetIgnoreMeshComponentTags()))
		return;

	OwnedMeshComponents.AddUnique(AttachedMeshComponent);
	// 缓存此Mesh组件材质数据 (仅单个Mesh组件调用)
	TArray<UMeshComponent*> MeshListToFill { AttachedMeshComponent };
	SkillMaterialMappingComponent->CacheMaterialIndicesForMeshComponents(MeshListToFill);

	if (ShouldApplySkillMaterialToMesh(AttachedMeshComponent, CurrentSkillEffectStatus))
	{
		// 将该Mesh组件添加到MaterialOverriddenMeshComponents中
		RegisterMeshForMaterialOverride(CurrentSkillEffectStatus, AttachedMeshComponent);
	}
}

void UCharacterAppearanceComponent::NotifyMeshDetachedAndRestoreMaterial(UMeshComponent* DetachedMeshComponent)
{
	if (!SkillMaterialMappingComponent)
		return;
	
	OwnedMeshComponents.Remove(DetachedMeshComponent);
	
	if (!MaterialOverriddenMeshComponents.Contains(DetachedMeshComponent))
		return;
	
	MaterialOverriddenMeshComponents.Remove(DetachedMeshComponent);
	SkillMaterialMappingComponent->UnRegisterOriginalMaterialInCache(DetachedMeshComponent);
}

void UCharacterAppearanceComponent::InitializeComponent()
{
	Super::InitializeComponent();
	if (const ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner()))
	{
		SkillMaterialMappingComponent = USkillMaterialMappingComponent::FindSkillMaterialMappingComponent(OwnerCharacter);
		ensureMsgf(SkillMaterialMappingComponent, TEXT("SkillMaterialMappingComponent is null!"));
	}
}

void UCharacterAppearanceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	ClearCacheData();
}

void UCharacterAppearanceComponent::ClearCacheData()
{
	CurrentFadeTime = 0.f;
	CurrentFadeValue = 0.f;
	TransitionValue = 0.f;
	TransitionTime = 0.f;
	bIsFadingOut = false;
	bIsFadingIn = false;
	bHasFadeInCompleted = false;
	bHasFadeOutCompleted = false;
	bIsInAnyFadeProcess = false;
	MaterialOverriddenMeshComponents.Empty();
	GetWorld()->GetTimerManager().ClearTimer(AllFadesUpdateTimerHandle);
}

bool UCharacterAppearanceComponent::ShouldApplySkillMaterialToMesh(UMeshComponent* InMeshComponent, const ESkillEffectStatus SkillEffectStatus)
{
	if (!InMeshComponent->IsValidLowLevel())
		return false;

	if (!SkillMaterialMappingComponent->ShouldApplySkillMaterialToMesh(InMeshComponent, SkillEffectStatus))
		return false;

	return true;
}

bool UCharacterAppearanceComponent::ShouldRestoreMaterialForMesh(UMeshComponent* InMeshComponent)
{
	if (!InMeshComponent->IsValidLowLevel())
		return false;

	if (!SkillMaterialMappingComponent->ShouldRestoreMaterialForMesh(InMeshComponent))
		return false;

	return true;
}

void UCharacterAppearanceComponent::ApplyMaterialOverrideAndScalarParam(ESkillEffectStatus SkillEffectStatus, UMeshComponent* InMeshComponent)
{
	SkillMaterialMappingComponent->ReplaceMaterialAndCopyOverrideParams(InMeshComponent, SkillEffectStatus);
	SkillMaterialMappingComponent->SetScalarParameterOnMaterials(InMeshComponent, ParameterName, CurrentFadeValue);
}

void UCharacterAppearanceComponent::UpdateFadeProgress()
{
	const float DeltaTime = 0.01f;

	if (bIsFadingOut && !bHasFadeOutCompleted)
	{
		CurrentFadeTime = FMath::Clamp(CurrentFadeTime + DeltaTime, InitialValue, FadeOutDuration);
		// CurrentFadeValue是CurrentFadeTime从(0, FadeData.FadeOutDuration)到(0, FadeOutValue)的映射
		CurrentFadeValue = FMath::GetMappedRangeValueClamped(TRange<float>(0.f, FadeOutDuration), TRange<float>(0.f, FadeOutValue), CurrentFadeTime);
		
		if (CurrentFadeValue >= 1.f)
			bHasFadeOutCompleted = true;
	}
	else if (bIsFadingIn && !bHasFadeInCompleted)
	{
		// 因为是从0~2, 所以整个渐显渐隐的时间应该是FadeData.FadeInDuration + FadeData.FadeOutDuration
		CurrentFadeTime = FMath::Clamp(CurrentFadeTime + DeltaTime, InitialValue, FadeInDuration + FadeOutDuration);
		// CurrentFadeValue是CurrentFadeTime从(TransitionTime, FadeData.FadeInDuration + FadeData.FadeOutDuration)到(TransitionValue, FadeInValue)的映射
		CurrentFadeValue = FMath::GetMappedRangeValueClamped(TRange<float>(TransitionTime, FadeInDuration + FadeOutDuration), TRange<float>(TransitionValue, FadeInValue), CurrentFadeTime);
		
		// TransitionValue~2是渐显的过程
		if (CurrentFadeValue >= 2.f)
		{
			bHasFadeInCompleted = true;
		}
	}

	for (TObjectPtr<UMeshComponent>& MeshComponentIter : MaterialOverriddenMeshComponents)
	{
		if (!MeshComponentIter) 
			continue;

		if (!bHasFadeOutCompleted || !bHasFadeInCompleted)
		{
			SkillMaterialMappingComponent->SetScalarParameterOnMaterials(MeshComponentIter, ParameterName, CurrentFadeValue);
		}

		if (bHasFadeInCompleted)
		{
			SkillMaterialMappingComponent->RestoreOriginalMaterials(MeshComponentIter);
		}
	}

	// 如果没有需要Fade的了，关闭计时器
	if (bHasFadeInCompleted)
	{
		ClearCacheData();
	}
}

void UCharacterAppearanceComponent::StartFadeProgressTimer()
{
	if (!GetWorld()->GetTimerManager().IsTimerActive(AllFadesUpdateTimerHandle))
	{
		GetWorld()->GetTimerManager().SetTimer(
			AllFadesUpdateTimerHandle, 
			this, 
			&UCharacterAppearanceComponent::UpdateFadeProgress, 
			0.01f, 
			true
		);
	}
}
