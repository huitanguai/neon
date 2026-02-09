// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "InvisibleSkillOverrideMaterialData.generated.h"

/**
 * 
 */

struct FGameplayTagContainer;
class UMeshComponent;
class UMaterialInterface;

UENUM(BlueprintType)
enum class ESkillEffectStatus : uint8
{
	Invisibility UMETA(DisplayName = "隐身"),
	Camouflage	 UMETA(DisplayName = "迷彩"),
	Substitute	 UMETA(DisplayName = "替身"),
};

USTRUCT(BlueprintType)
struct FSkillMaterialOverrideEntry
{
	GENERATED_BODY()
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UMaterialInterface> SourceMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UMaterialInterface> OverrideMaterial;
};

USTRUCT(BlueprintType)
struct FSkillMaterialOverrideList
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	ESkillEffectStatus EffectStatus;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FSkillMaterialOverrideEntry> MaterialOverrideList;
};

UCLASS()
class NEONGAME_API UInvisibleSkillOverrideMaterialData : public UDataAsset
{
	GENERATED_BODY()

public:
	FSkillMaterialOverrideList FindOverrideMaterial(const ESkillEffectStatus Status) const
	{
		for (const auto& SkillMaterialOverrideList : SkillMaterialOverrides)
		{
			if (SkillMaterialOverrideList.EffectStatus == Status)
			{
				return SkillMaterialOverrideList;
			}
		}
		return FSkillMaterialOverrideList();
	}

	// 包含下面Tag的MeshComponent都需要忽略
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Appearance|Fade")
	TArray<FName> IgnoreMeshComponentTags;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FSkillMaterialOverrideList> SkillMaterialOverrides;
};
