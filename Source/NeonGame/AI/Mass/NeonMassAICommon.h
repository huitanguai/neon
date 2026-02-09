// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityElementTypes.h"
#include "MassExternalSubsystemTraits.h"
#include "MassRepresentationActorManagement.h"
#include "AI/NeonAICommon.h"
#include "AI/Spawn/NeonAISpawnDefines.h"
#include "AI/StateManage/NeonAIStateDefine.h"
#include "NeonMassAICommon.generated.h"

class UNeonMassAgentComponent;
class UMassActorSpawnerSubsystem;
class UNeonMassAIClientActorSpawnerSubsystem;
class UNeonMassAIServerActorSpawnerSubsystem;
NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonMassAI, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonMassAIActorSpawnedDelegate, FMassEntityHandle, AgentHandle, AActor*, SpawnedActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonMassAIActorDespawnedDelegate, FMassEntityHandle, AgentHandle, AActor*, DespawnedActor);

/**
 * 存放一些公共的Mass Fragment, Function等
 */


USTRUCT()
struct FNeonAITag : public FMassTag
{
	GENERATED_BODY()
	
};

// TODO:Mass ActorPool适配（主要是客户端，因为客户端Entity与Actor强绑定）
USTRUCT()
struct FNeonAIPooledTag : public FMassTag
{
	GENERATED_BODY()
	
};

USTRUCT()
struct FNeonAIDeadTag : public FMassTag
{
	GENERATED_BODY()
	
};

USTRUCT()
struct FNeonAICharacterFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere)
	float Health = 0.0f;

	UPROPERTY(VisibleAnywhere)
	uint8 bIsDead : 1 = false;

	UPROPERTY(VisibleAnywhere)
	FNeonAIHandle AIHandle;

	// UPROPERTY(VisibleAnywhere)
	// uint8 bInvalid : 1 = false;
};

USTRUCT()
struct FNeonAISpawnFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Transient)
	FGameplayTag Type;
	
	UPROPERTY(VisibleAnywhere, Transient)
	FGameplayTag BehaviorTag;
	
	UPROPERTY(VisibleAnywhere, Transient)
	ENeonAISpawnType SpawnType;
	
	UPROPERTY(VisibleAnywhere, Transient)
	TArray<TObjectPtr<UNeonAIPrimaryDataAsset>> OverrideConfigAssets;

	UPROPERTY(VisibleAnywhere, Transient)
	int32 Level = 0;
	
	// 归属领地ID
	UPROPERTY(VisibleAnywhere, Transient)
	FGameplayTag TerritoryID;
	
	// AI归属分类状态Tag
	UPROPERTY(VisibleAnywhere, Transient)
	FGameplayTagContainer AffiliationTags;
};

template<>
struct TMassFragmentTraits<FNeonAISpawnFragment> final
{
	enum
	{
		AuthorAcceptsItsNotTriviallyCopyable = true
	};
};

USTRUCT()
struct FNeonMassAgentComponentWrapperFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere)
	TWeakObjectPtr<UNeonMassAgentComponent> AgentComponent = nullptr;
};

USTRUCT()
struct FNeonMassISMFragment : public FMassFragment
{
	GENERATED_BODY()
};

USTRUCT()
struct FNeonMassAnimationFragment : public FMassFragment
{
	GENERATED_BODY()
	
	//TWeakObjectPtr<UAnimToTextureDataAsset> AnimToTextureData;
	UPROPERTY(VisibleAnywhere)
	float GlobalStartTime = 0.0f;

	UPROPERTY(VisibleAnywhere)
	float PlayRate = 1.0f;

	UPROPERTY(VisibleAnywhere)
	int32 AnimationStateIndex = 0;

	UPROPERTY(VisibleAnywhere)
	bool bSwappedThisFrame = false;
};

USTRUCT(BlueprintType)
struct FNeonMassAISpawnResult
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FMassEntityHandle EntityHandle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool bSpawnSuccess = false;
};

namespace UE::NeonMassAI
{
	TSubclassOf<UMassActorSpawnerSubsystem> DetermineActorSpawnerSubsystemClass(const UWorld& World);
	UNeonMassAIServerActorSpawnerSubsystem* GetServerActorsSpawnerSubsystem(const UWorld& World);
	UNeonMassAIClientActorSpawnerSubsystem* GetClientActorsSpawnerSubsystem(const UWorld& World);
	/**
	 * Calls either GetServerActorsSpawnerSubsystem or GetClientActorsSpawnerSubsystem, depending on 
	 * given UWorld's net mode.
	 */
	UMassActorSpawnerSubsystem* GetActorSpawnerSubsystem(const UWorld& World);

	const FName CharacterDeadFinishSignal = FName(TEXT("CharacterDeadFinish"));

	const FName CharacterDeadStartSignal = FName(TEXT("CharacterDeadStart"));
}

UCLASS()
class UNeonMassAIBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static bool IsValidEntityHandle(FMassEntityHandle Handle);

	UFUNCTION(BlueprintCallable)
	static FString GetEntityHandleDebugString(FMassEntityHandle Handle);

	UFUNCTION(BlueprintCallable)
	static bool IsEntityHandleEqual(const FMassEntityHandle& Handle1, const FMassEntityHandle& Handle2);
};
