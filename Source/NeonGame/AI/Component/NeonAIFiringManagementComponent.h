// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NeonAIFiringManagementComponent.generated.h"


class UNeonAIAbilityBase;
class UAnimMontage;

UENUM(BlueprintType)
enum class ENeonAIFiringStopType : uint8
{
	/** 立即停止开火 */
	Immediately,
	/** 等待这一轮循环结束停止开火 */
	WaitLoop,
};

/** AI开火配置 */
USTRUCT(BlueprintType)
struct FNeonAIFiringConfig
{
	GENERATED_BODY()

	FNeonAIFiringConfig()
	{
		FiringInterval = 0.5f;
		NumberOfShots = 5;
		bEnableCycling = false;
		FiringCycleInterval = 1.f;
		bForceFire = false;
	}

	/** 开火间隔 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FiringInterval;
	/** 开火次数 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 NumberOfShots;
	/** 启用循环开火 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bEnableCycling;
	/** 开火循环间隔 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FiringCycleInterval;
	/** 强制开火，不管能不能攻击到目标 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bForceFire;
};

/** 触发停止开火的通知 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNeonAIFiringStopDelegate, ENeonAIFiringStopType, StopType);

/**
 * AI开火管理组件
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Abstract)
class NEONGAME_API UNeonAIFiringManagementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UNeonAIFiringManagementComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** 开始枪开火 */
	UFUNCTION(BlueprintCallable)
	void StartFire(const FNeonAIFiringConfig& FiringConfig);
	/** 停止抢开火 */
	UFUNCTION(BlueprintCallable)
	void StopFire(ENeonAIFiringStopType StopType);

	UFUNCTION(BlueprintImplementableEvent)
	void OnStartFire(const FNeonAIFiringConfig& FiringConfig);
	UFUNCTION(BlueprintImplementableEvent)
	void OnStopFire(ENeonAIFiringStopType StopType);

	UFUNCTION(BlueprintPure)
	ENeonAIFiringStopType GetCurrentFiringStopType() const { return CurrentFiringStopType; }
	UFUNCTION(BlueprintPure)
	FNeonAIFiringConfig GetCurrentFiringConfig() const { return CurrentFiringConfig; }

protected:
	/** 开火使用的GA类 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	TSoftClassPtr<UNeonAIAbilityBase> FireAbilityClass;

public:
	/** 触发停止开火的通知 */
	UPROPERTY(BlueprintAssignable)
	FNeonAIFiringStopDelegate OnAIFiringStop;
	
protected:
	/** 当前使用的开火配置 */
	FNeonAIFiringConfig CurrentFiringConfig;

	/** 当前停止开火的方式 */
	ENeonAIFiringStopType CurrentFiringStopType;
};
