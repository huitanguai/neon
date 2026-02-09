#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MassEntityHandle.h"
#include "NavigationSystem.h"
#include "AI/NeonAICommon.h"
#include "AI/NeonAILog.h"
#include "Engine/DataAsset.h"
#include "StructUtils/InstancedStruct.h"
#include "VisualLogger/VisualLogger.h"
#include "NeonAIDeliveryTypes.generated.h"

#pragma region [Spawn Param]

class UNeonAIPrimaryDataAsset;
enum class ENeonAISpawnPerformanceModifyFlag : uint8;

USTRUCT(BlueprintType)
struct FNeonAIDeliverySpawnResult
{
	GENERATED_BODY()

	// 生成的类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag Type;

	// 生成的对象
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TWeakObjectPtr<UObject> SpawnedObject;

	// 生成的实体句柄
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FMassEntityHandle EntityHandle;
};

DECLARE_DYNAMIC_DELEGATE_OneParam(FNeonAIDeliverySpawnParamProcessDelegate, const FNeonAIDeliverySpawnResult&, DeliverySpawnResult);

USTRUCT(BlueprintType)
struct FNeonAIDeliverySpawnParam
{
	GENERATED_BODY()

	void SetTransform(const FTransform& InTransform) { Transform = InTransform; }

	void SetAIType(const FGameplayTag& InAIType) { Type = InAIType; }

	UPROPERTY(Transient, BlueprintReadWrite)
	FGameplayTag Type;

	UPROPERTY(Transient, BlueprintReadWrite)
	FTransform Transform;

	UPROPERTY(Transient, BlueprintReadWrite)
	TWeakObjectPtr<UObject> InstigatorObject = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FNeonAIDeliverySpawnParamProcessDelegate PostSpawnDelegate;
};

// 生成AI时的补充参数
USTRUCT(BlueprintType)
struct FNeonAIDeliverySpawnAdditionalParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag BehaviorState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonAISpawnType SpawnType;
	
	// 领地ID
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag TerritoryID;
	
	// AI归属分类状态Tag
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTagContainer AffiliationTags;
	
	// 覆盖的配置资产
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TObjectPtr<UNeonAIPrimaryDataAsset>> OverrideConfigAssets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Level = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonAISpawnPerformanceModifyFlag PerformanceModifyFlag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bAdjustSpawnLocationZOffset = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bSpawnAsEntity = false;
};

#pragma endregion

#pragma region [Transform Generator]

DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(bool, FNeonAITransformProcessDelegate, FInstancedStruct&, InstancedStruct);

USTRUCT(BlueprintType)
struct FNeonAITransformGeneratorParam_AgentParam
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag Type;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FNavAgentProperties AgentProperties;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RequestNum = -1;

	ANavigationData* GetNavData(UWorld* World) const
	{
		if (World)
		{
			if (UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(World))
			{
				return NavSys->GetNavDataForProps(AgentProperties);
			}
		}
		return nullptr;
	}
};

USTRUCT(BlueprintType)
struct FNeonAITransformGeneratorParam
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector Center = FAISystem::InvalidLocation;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MinRadius = 0.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxRadius = 1000.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector InstigatorLocation = FAISystem::InvalidLocation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FNeonAITransformGeneratorParam_AgentParam> AgentParams;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FNeonAITransformProcessDelegate PreTransformProcessDelegate;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FNeonAITransformProcessDelegate PostTransformProcessDelegate;
	
	int32 GetAgentsNum() const
	{
		int32 TotalNum = 0;
		for (int32 i = 0; i < AgentParams.Num(); i++)
		{
			TotalNum += AgentParams[i].RequestNum;
		}
		return TotalNum;
	}
};

USTRUCT(BlueprintType)
struct FNeonAIDeliveryTransformPayloadBase
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	FVector Location = FAISystem::InvalidLocation;

	UPROPERTY(BlueprintReadWrite)
	FRotator Rotation = FAISystem::InvalidRotation;

	UPROPERTY(BlueprintReadWrite)
	FGameplayTag Type;

	FVector GetLocation() const { return Location; }
	FRotator GetRotation() const { return Rotation; }
	void SetTransform(const FTransform& Transform)
	{
		Location = Transform.GetLocation();
		Rotation = Transform.Rotator();
	}
	void SetType(const FGameplayTag& InType) { Type = InType; }

	FTransform GetTransform() const
	{
		return FTransform(Rotation, Location);
	}
	FGameplayTag GetType() const { return Type; }
};

typedef TFunction<void(const FInstancedStruct& Payload)>
FNeonAIDeliveryTransformPayloadProcessDelegate;

UCLASS(Abstract, Blueprintable, EditInlineNew)
class UNeonAIDeliveryTransformGenerator : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	virtual UStruct* GetPayloadType() const  { return FNeonAIDeliveryTransformPayloadBase::StaticStruct(); }
	
	virtual void GenerateTransform(UWorld* World, const FNeonAITransformGeneratorParam& Param, const FNeonAIDeliveryTransformPayloadProcessDelegate& ResultFunc) const {}

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool BP_GenerateTransforms(UWorld* World, const FNeonAITransformGeneratorParam& Param, TArray<FNeonAIDeliverySpawnParam>& OutSpawnParams) const;
	bool BP_GenerateTransforms_Implementation(UWorld* World, const FNeonAITransformGeneratorParam& Param, TArray<FNeonAIDeliverySpawnParam>& OutSpawnParams) const;
	
	UFUNCTION(BlueprintCallable)
	virtual void Reset() { BP_Reset(); }
	
	UFUNCTION(BlueprintImplementableEvent)
	void BP_Reset();
};

#pragma endregion