// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GroomComponent.h"
#include "AbilitySystem/Abilities/Hero/Hero1003/Bait/InvisibleSkillOverrideMaterialData.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SkillMaterialMappingComponent.generated.h"

class UCharacterAppearanceComponent;
struct FStaticMaterial;
struct FSkeletalMaterial;
class UMeshComponent;
enum class ESkillEffectStatus : uint8;
class UInvisibleSkillOverrideMaterialData;

USTRUCT()
struct FMaterialIndices
{
	GENERATED_BODY()

	FMaterialIndices()
	{
		MaterialIndices.Reserve(10);
	}
	
	// 存放材质索引的数组
	UPROPERTY()
	TArray<int32> MaterialIndices;
};

USTRUCT()
struct FMaterialIndexCache
{
	GENERATED_BODY()
	
	/** 材质的[母材质, 材质IndexArray] 因为一个Mesh上可能有很多材质都是同一个母材质, 所以会对应多个Index */
	UPROPERTY()
	TMap<TObjectPtr<UMaterialInterface>, FMaterialIndices> ParentMaterialInstanceIndexMap;

	/** [材质Index, 原材质] */
	UPROPERTY()
	TMap<int32, TObjectPtr<UMaterialInstance>> OriginalMaterialInstanceIndexMap;

	bool IsValid() const
	{
		return !ParentMaterialInstanceIndexMap.IsEmpty() && !OriginalMaterialInstanceIndexMap.IsEmpty();
	}
};

USTRUCT()
struct FOverrideMaterialInstanceDynamicArray
{
	GENERATED_BODY()

	/** 替换的动态材质实例 */
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MaterialInstanceDynamics;
};

UCLASS(Blueprintable, Meta=(BlueprintSpawnableComponent))
class NEONGAME_API USkillMaterialMappingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	USkillMaterialMappingComponent();
	
	/**
	* 填充 MaterialIndexCacheMap
	*/
	void CacheMaterialIndicesForMeshComponents(TArray<UMeshComponent*> MeshComponents);
	
	/**
	* 通过SkillEffectStatus找到对应的OriginalParentMaterialInstance, 然后拿到MaterialIndex
	*
	* @param SkillEffectStatus 技能效果状态 Invisibility/Camouflage等
	*/
	void ReplaceMaterialAndCopyOverrideParams(UMeshComponent* InMeshComponent, const ESkillEffectStatus SkillEffectStatus);
	
	/**
	* 创建动态材质实例替换原本的材质
	*
	* @param MaterialIndex			材质实例下标
	* @param SkillOverrideMaterial  材质变体实例
	*/
	void ReplaceMaterialAndCopyOverrideParamsInternal(UMeshComponent* InMeshComponent, const int32 MaterialIndex, UMaterialInterface* SkillOverrideMaterial);

	/**
	* 还原材质
	*
	*/
	void RestoreOriginalMaterials(UMeshComponent* InMeshComponent);
	
	void SetScalarParameterOnMaterials(const UMeshComponent* InMeshComponent, FName ParameterName, float ParamValue);
	
	/** Returns the hero component if one exists on the specified actor. */
	static USkillMaterialMappingComponent* FindSkillMaterialMappingComponent(const AActor* Actor) { return (Actor ? Actor->FindComponentByClass<USkillMaterialMappingComponent>() : nullptr); }

	/** 重置缓存数据 */
	void ClearCachedMaterials();

	/**
	 * 填充MaterialInstanceIndexMap
	 */
	void RegisterOriginalMaterialInCache(const UObject* MidOuter, UMeshComponent* MeshComponent, int32 MaterialIndex, UMaterialInterface* OriginalMat);
	void UnRegisterOriginalMaterialInCache(UMeshComponent* MeshComponent);

	void CacheMaterialIndicesForSkeletalMesh(const UObject* MidOuter, UMeshComponent* MeshComponent, TArray<FSkeletalMaterial> InMaterials);
	void CacheMaterialIndicesForStaticMesh(const UObject* MidOuter, UMeshComponent* MeshComponent, TArray<FStaticMaterial> InMaterials);
	
	bool ShouldApplySkillMaterialToMesh(UMeshComponent* InMeshComponent, const ESkillEffectStatus SkillEffectStatus);

	bool ShouldRestoreMaterialForMesh(UMeshComponent* InMeshComponent);

	UInvisibleSkillOverrideMaterialData* GetSkillOverrideMaterialData() const { return SkillMaterialDataAsset; }
	TArray<FName> GetIgnoreMeshComponentTags() const
	{
		return SkillMaterialDataAsset ? SkillMaterialDataAsset->IgnoreMeshComponentTags : TArray<FName>();
	}

private:
	FMaterialIndexCache GetMaterialIndexCache(UMeshComponent* InMeshComponent);

	// 动态获取原材质
	UMaterialInterface* GetGroomOriginalMaterial(UMaterialInterface* Material);

	bool GetSkillMaterialOverrideArray(const ESkillEffectStatus SkillEffectStatus, TArray<FSkillMaterialOverrideEntry>& OutMaterialOverrideList);

	void HandleSpecialComponent(UMeshComponent* InMeshComponent);
	void HandleGroomComponent(UGroomComponent* GroomComp);

	/**
	 * 一直从母材质往上查询知道找到配置的材质, 因为实际上配置的不是母材质, 而是祖先材质
	 * @param TargetAncestorMaterial 祖先材质
	 * @param OutFoundMaterials 返回的祖先材质数组, 因为一个Mesh上可能有很多材质都是同一个祖先材质, 所以会对应多个Index
	 */
	bool FindMaterialsByAncestor(UMeshComponent* InMeshComponent, UMaterialInterface* TargetAncestorMaterial, TArray<TObjectPtr<UMaterialInterface>>& OutFoundMaterials);

	/*
	 * Checks if a given material is derived from a specific ancestor material (or is the material itself).
	 */
	bool IsDerivedFrom(UMaterialInterface* MaterialToCheck, UMaterialInterface* PotentialAncestor);

public:
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = Materials)
	TObjectPtr<UInvisibleSkillOverrideMaterialData> SkillMaterialDataAsset;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Materials)
	FString SkillMaterialDataAssetPath;
	
private:
	/** 存储所有材质组件中材质的[母材质, 材质Index]映射 */
	UPROPERTY()
	TMap<TObjectPtr<UMeshComponent>, FMaterialIndexCache> MaterialIndexCacheMap;
	
	/** 动态替换的材质数组 */
	UPROPERTY()
	TMap<TObjectPtr<UMeshComponent>, FOverrideMaterialInstanceDynamicArray> DynamicMaterialInstanceMap;
};
