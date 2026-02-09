// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "NeonBeaconData.h"
#include "NeonStageMissileDataAsset.generated.h"


class UNiagaraSystem;
class UAkAudioEvent;
class UAnimationAsset;


/**
 * 多阶段导弹配置表
 */
UCLASS(BlueprintType, Blueprintable, Category = "Neon|StageMissile")
class  UNeonStageMissileDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** 导弹载荷类型 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Base")
	EEmitPayload MissileType = EEmitPayload::ElecTower;

	/** 导弹发射事件Tag */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	FGameplayTag LaunchEventTag;

	/** 发射持续时间 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|Launch")
	float LaunchDuration = 0.2f;

	/** 发射速度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|Launch")
	float LaunchdSpeed = 1000.0f;
	
	/** 起飞持续时间 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|Ascend")
	float AscendDuration = 2.0f;

	/** 起飞速度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|Ascend")
	float AscendSpeed = 800.0f;

	/** 起飞角度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly,Category="Missile|Ascend")
	float AscendAngle = 30.0f;

	/** 起飞阶段追踪力度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Missile|Ascend")
	float AscendeHomingMagnitude = 30.0f;

	/** 巡航速度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|Cruise")
	float CruiseSpeed = 1200.0f;

	/** 巡航追踪力度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|Cruise")
	float CruiseHomingMagnitude = 1000.0f;
	
	/** 转向点P0 水平距离系数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|Cruise")
	float CruiseRatio = 0.9f;

	/** 转向速度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|ToDive")
	float ToDiveSpeed = 500.0f;

	/** 转向追踪力度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|ToDive")
	float ToDiveHomingMagnitude = 3000.0f;

	/** 转向点P3 垂直距离系数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|ToDive")
	float ToDiveRatio = 0.8f;

	/** 路径跟随前瞻距离 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Missile|ToDive", meta=(ClampMin="0.0"))
	float LookAheadDistance = 1000.0f;

	/** 降落速度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|Descend")
	float DescendSpeed = 500.0f;

	/** 降落追踪力度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|Descend")
	float DescendHomingMagnitude = 500.0f;

	/** 降落速度增益系数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|Descend")
	FRuntimeFloatCurve DescendSpeedCurve;

	/** 缓降速度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|ToComplete")
	float ToCompletedSpeed = 500.0f;

	/** 缓降追踪力度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|ToComplete")
	float ToCompleteHomingMagnitude = 500.0f;

	/** 缓降阶段高度阈值 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Missile|ToComplete")
	float DistanceToTarget = 5000.0f;

	/** 升空加速度, 单位为g */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Missile|Recycle")
	float RecycleAcceleration = 1.0f;

	/** 回收阶段最大速度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Missile|Recycle")
	float RecycleMaxSpeed = 5000.0f;

	/** 消失高度 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Missile|Recycle")
	float RecycleHeight = 30000.0f;

	/** 飞行推进尾焰 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Effect|Fight")
	TSoftObjectPtr<UNiagaraSystem> TrailNiagara;

	/** 降落反推尾焰 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect|Landing")
	TSoftObjectPtr<UNiagaraSystem> LandingNiagara;

	/** 降落地面烟雾 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect|Landing")
	TSoftObjectPtr<UNiagaraSystem> SmokeNiagara;

	/** 车厢相机插槽 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Attach")
	FName CarriageSocket = FName(TEXT("Camera"));

	/** 发射相机序列 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Animation")
	FSoftObjectPath LaunchCameraAnimation;

	/** 起飞相机序列 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Animation")
	FSoftObjectPath AscendCameraAnimation;

	/** 巡航相机序列 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Animation")
	FSoftObjectPath CruiseCameraAnimation;

	/** 过渡相机序列 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Animation")
	FSoftObjectPath ToDiveCameraAnimation;

	/** 降落相机序列 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Animation")
	FSoftObjectPath DescendCameraAnimation;

	/** 降落相机序列 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Animation")
	FSoftObjectPath ToCompleteCameraAnimation;

	/** 发射音效 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aduio|Launch")
	TSoftObjectPtr<UAkAudioEvent> LaunchAudio;

	/** 变轨音效 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aduio|Cruise")
	TSoftObjectPtr<UAkAudioEvent> ToDiveAudio;

	/** 降落反推音效 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aduio|Landing")
	TSoftObjectPtr<UAkAudioEvent> LandingAudio;

	/** 临近落地时碰撞音效 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aduio|Landed")
	TSoftObjectPtr<UAkAudioEvent> LandedAudio;

	/** 导弹临近落地的进度阈值, 用于控制落地音效的播放 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aduio|Landed")
	float LandedThreshold = 0.9f;

	/** 导弹回收音效 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aduio|Recycle")
	TSoftObjectPtr<UAkAudioEvent> RecycleAudio;

	/** 是否显示废弃参数 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	bool bShowDepreParams = false;

	//导弹展开动画
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AnimSequence")
	TSoftObjectPtr<UAnimationAsset> MissileOpenAnimSeq;

	//导弹回收动画
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AnimSequence")
	TSoftObjectPtr<UAnimationAsset> MissileCloseAnimSeq;

#pragma region Deprecated params
	/** 贝塞尔曲线: P1水平控制点拉伸量 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Missile|ToDive", meta=(EditCondition="bShowDepreParams", EditConditionHides))
	float HoriStretchRatio = 0.5f;

	/** 贝塞尔曲线: P2垂直控制点拉伸量*/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Missile|ToDive", meta=(EditCondition="bShowDepreParams", EditConditionHides))
	float VertStretchRatio = 0.4f;

	/** 转向阶段总时长 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Missile|ToDive", meta=(EditCondition="bShowDepreParams", EditConditionHides))
	float TotalDiveTime = 5.0f;
#pragma endregion
};
