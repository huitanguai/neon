// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Navigation/NavLinkProxy.h"
#include "Kismet/GameplayStaticsTypes.h"
#include "CollisionQueryParams.h"
#include "GameplayTagContainer.h"
#include "Animation/AnimMontage.h"
#include "NeonNavLinkProxyBase.generated.h"

// 链接类型定义
UENUM(BlueprintType)
enum class ENeonNavLinkType : uint8
{
	Jump        UMETA(DisplayName = "Jump"),
	GeneralAnimation    UMETA(DisplayName = "General Link Animation"),
	BasicMove   UMETA(DisplayName = "Basic Move"),
	// Add more types here as needed
};

// 通用配置结构体
USTRUCT(BlueprintType)
struct FNeonNavLinkGeneralConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonNavLinkType LinkType = ENeonNavLinkType::Jump;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TraversalDuration = 1.0f;

	// 仅在 LinkType 为 Jump 时使用
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(EditCondition="LinkType == ENeonNavLinkType::Jump", EditConditionHides))
	float Gravity = 980.0f;

	// 如果 Character 未提供，则播放默认蒙太奇
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UAnimMontage> LinkAnimMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AnimPlayRateFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float LinkCooldown = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag LinkTag;
};

/**
 * 
 */
UCLASS(Blueprintable)
class NEONGAME_API ANeonNavLinkProxyBase : public ANavLinkProxy
{
	GENERATED_UCLASS_BODY()
	
protected:
	virtual void BeginPlay() override;
	
	// 监听是否到达NavLink点
	UFUNCTION()
	virtual void OnReceiveSmartLinkReached(AActor* MovingActor, const FVector& DestinationPoint);

	// 如果为 true，则使用下方的旧版配置变量。如果为 false，则使用新的通用配置。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonNavLink")
	bool bUseLegacyConfig = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonNavLink", meta=(EditCondition="!bUseLegacyConfig"))
	FNeonNavLinkGeneralConfig NewConfig;

	// 如果为 true 且存在 2 个有效解，将返回较高的弧线。如果为 false，将倾向于较低的弧线。
	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink")
	//bool bFavorHighArc = false;

	// 投射物的半径（还是球形），用于追踪时检测
	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink")
	//float CollisionRadius = 0.f;

	// 可选的重力覆盖。0 表示“不覆盖”。
	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink")
	//float OverrideGravityZ = 0;

	// 期望的发射速度
	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink")
	
	//float LaunchSpeed = 50.0f;

	// 跳跃时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink", meta=(EditCondition="bUseLegacyConfig", EditConditionHides))
	float JumpDuration = 3.0f;

	// 重力
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink", meta=(EditCondition="bUseLegacyConfig", EditConditionHides))
	float Gravity = 980.0f;

	// 锁定链接时间 (如果 LinkWaitTime <= 0.1f, NavLink 将不会锁定，或者锁定一段时间)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink", meta=(EditCondition="bUseLegacyConfig", EditConditionHides))
	float LinkWaitTime = 0.0f;

	// 跳跃蒙太奇缩放因子
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink", meta = (ClampMin = 0.5f, ClampMax = 2.f, UIMin = 1.5f, UIMax = 2.f, EditCondition="bUseLegacyConfig", EditConditionHides))
	float MontageTimeExtensionFactor = 1.5f;

	// 跳跃蒙太奇
	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink")
	//TSoftObjectPtr<class UAnimMontage> JumpMontageAsset;
protected:
	// 定时器句柄
	FTimerHandle TimerHandle_LockLink;

	void ReleaseLink();
	// 控制是否通过沿计算出的圆弧进行追踪来验证路径畅通
	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink|Advanced")
	//ESuggestProjVelocityTraceOption::Type TraceOption = ESuggestProjVelocityTraceOption::TraceFullPath;

	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink|Advanced")
	//FCollisionResponseParams ResponseParam = FCollisionResponseParams::DefaultResponseParam;

	// 当为 true 时，绘制调试圆弧（红色表示无效圆弧，绿色表示有效圆弧）
	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink|Advanced")
	//bool bDrawDebug = false;

	// 如果目标不可达且没有可能的解，提供一个基于此发射速度尽可能接近目标的速度
	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonNavLink|Advanced")
	//bool bAcceptClosestOnNoSolutions = false;

public:
	UFUNCTION(BlueprintCallable)
	void SetPointLinks(TArray<FNavigationLink>& Links);

	UFUNCTION(BlueprintCallable)
	UNavLinkCustomComponent* K2_GetSmartLinkComp() const;

	UFUNCTION(BlueprintCallable)
	void K2_SetSmartLinkRelevant(bool bEnabled);
};
