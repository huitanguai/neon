// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Character/NeonCharacterDefines.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "Engine/DeveloperSettings.h"
#include "NeonCameraData.generated.h"

class UChooserTable;
class UCameraShakeBase;
class UNeonCameraMode;
class UAbilitySystemComponent;
class UCameraAsset;
class UCameraRigAsset;
class UCameraModifier;
class UCurveFloat;

USTRUCT(BlueprintType)
struct FCameraRigConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Camera")
	FName CameraID;

	UPROPERTY(EditAnywhere, Category = "Camera")
	FGameplayTagContainer RequiredTags;

	UPROPERTY(EditAnywhere, Category = "Camera")
	int32 Priority = 0;

	UPROPERTY(EditAnywhere)
	FString DevComment;
};

UCLASS(BlueprintType)
class NEONGAME_API UNeonCameraStateDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	// 默认镜头
	UPROPERTY(EditAnywhere, Category = "Camera")
	TArray<FCameraRigConfig> DefaultCamera;

	// 特殊逻辑镜头
	UPROPERTY(EditAnywhere, Category = "Camera")
	TArray<FCameraRigConfig> CameraConfigs;

	// 技能镜头
	UPROPERTY(EditAnywhere, Category = "Camera")
	TArray<FCameraRigConfig> SkillCamera;

	FName FindCameraModeForState(const UAbilitySystemComponent* AbilitySystem);
};

USTRUCT(BlueprintType)
struct NEONGAME_API FNeonCameraData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Camera Setup")
	FName CameraID;

	UPROPERTY(EditAnywhere, Category = "Camera Setup")
	TSubclassOf<UNeonCameraMode> CameraInstance;

	UPROPERTY(EditAnywhere, Category = "Development")
	FString DevComment;

	UPROPERTY(EditAnywhere, Category = "Camera Setup")
	FVector TargetOffset = FVector(0.f, 0.f, 100.f);

	UPROPERTY(EditAnywhere, Category = "Camera Setup")
	FVector SocketOffset = FVector(0.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, Category = "Camera Setup")
	float ArmLength = 300.f;

	UPROPERTY(EditAnywhere, Category = "Camera Setup")
	float FOV = 90.f;

	UPROPERTY(EditAnywhere, Category = "Camera Setup")
	FRotator RotationOffset = FRotator(0.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, Category = "Camera Setup")
	FVector CollisionOffset = FVector(0.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, Category = "Mouse Input")
	TObjectPtr<UCurveFloat> MousePitchCurve;

	UPROPERTY(EditAnywhere, Category = "Mouse Input")
	TObjectPtr<UCurveFloat> MouseYawCurve;

	UPROPERTY(EditAnywhere, Category = "Gamepad Input")
	TObjectPtr<UCurveFloat> GamepadPitchCurve;

	UPROPERTY(EditAnywhere, Category = "Gamepad Input")
	TObjectPtr<UCurveFloat> GamepadYawCurve;

	UPROPERTY(EditAnywhere, Category = "Input Clamp")
	FVector2D PivotPitchLimits = FVector2D(-80.f, 80.f);

	UPROPERTY(EditAnywhere, Category = "ArmLength")
	TObjectPtr<UCurveFloat> ArmLengthPitchCurve;

	UPROPERTY(EditAnywhere, Category = "ArmLength")
	TObjectPtr<UCurveFloat> ArmLengthYawCurve;

	UPROPERTY(EditAnywhere, Category = "SocketOffset")
	TObjectPtr<UCurveVector> SocketOffsetPitchCurve;

	UPROPERTY(EditAnywhere, Category = "SocketOffset")
	TObjectPtr<UCurveVector> SocketOffsetYawCurve;

	UPROPERTY(EditAnywhere, Category = "TargetOffset")
	TObjectPtr<UCurveVector> TargetOffsetPitchCurve;

	UPROPERTY(EditAnywhere, Category = "TargetOffset")
	TObjectPtr<UCurveVector> TargetOffsetYawCurve;
};

USTRUCT(BlueprintType)
struct FCameraCollisionOffsetGroup
{
	GENERATED_BODY()

	// 角度偏移值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Collision", Meta = (ClampMin = "0.0"))
	float AngleOffset = 0.0f;

	// 权重
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Collision", Meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Weight = 1.0f;
};

USTRUCT(BlueprintType)
struct FCameraCollisionSettings : public FTableRowBase
{
	GENERATED_BODY()

	// 球体检测半径
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Collision")
	float SphereRadius = 5.0f;

	// 偏移组配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Collision", Meta = (ToolTip = "配置偏移角度和权重，中心点(0度)会自动添加并始终使用权重1"))
	TArray<FCameraCollisionOffsetGroup> OffsetGroups;

	// 显示碰撞球体
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Debug")
	bool bDrawDebugSpheres = false;

	FCameraCollisionSettings()
	{
	}
};

USTRUCT(BlueprintType)
struct FCameraGlobalSettings : public FTableRowBase
{
	GENERATED_BODY()

	// 纵横比
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Common")
	float AspectRatio = 1.778f;

	// 是否启用摄像机位置滞后（平滑移动）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lag")
	bool bEnableCameraLag = false;

	// 是否启用摄像机旋转滞后（平滑旋转）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lag")
	bool bEnableCameraRotationLag = false;

	// 摄像机位置滞后速度，值越大越快跟随，0表示无滞后
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lag", meta = (EditCondition = "bEnableCameraLag", ClampMin = "0.0", ClampMax = "1000.0"))
	float CameraLagSpeed = 10.f;

	// 摄像机旋转滞后速度，值越大越快跟随，0表示无滞后
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lag", meta = (EditCondition = "bEnableCameraRotationLag", ClampMin = "0.0", ClampMax = "1000.0"))
	float CameraRotationLagSpeed = 10.f;

	// 最大滞后距离，超过后位置进行限制，0表示不限制
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lag", meta = (EditCondition = "bEnableCameraLag", ClampMin = "0.0"))
	float CameraLagMaxDistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lag", meta = (EditCondition = "bEnableCameraLag || bEnableCameraRotationLag"))
	bool bUseCameraLagSubstepping = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lag", meta = (EditCondition = "bUseCameraLagSubstepping", ClampMin = "0.005", ClampMax = "0.5"))
	float CameraLagMaxTimeStep = 1.f / 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lag")
	bool bDrawDebugLagMarkers = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lag")
	bool bClampToMaxPhysicsDeltaTime = false;

	FCameraGlobalSettings()
	{
	}
};

USTRUCT()
struct FCameraEditorDebugDrawSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Camera|Editor|DebugDraw")
	bool bDrawCameraTrajectory = false;

	UPROPERTY(EditAnywhere, Category = "Camera|Editor|DebugDraw")
	bool bDrawCharacterAnchor = false;

	UPROPERTY(EditAnywhere, Category = "Camera|Editor|DebugDraw")
	FColor CameraTrajectoryColor = FColor(40, 200, 80);

	UPROPERTY(EditAnywhere, Category = "Camera|Editor|DebugDraw")
	FColor CharacterAnchorColor = FColor(230, 60, 60);

	UPROPERTY(EditAnywhere, Category = "Camera|Editor|DebugDraw", Meta = (ClampMin = "0"))
	int32 CameraDrawEveryNFrames = 1;

	UPROPERTY(EditAnywhere, Category = "Camera|Editor|DebugDraw", Meta = (ClampMin = "0"))
	int32 CharacterDrawEveryNFrames = 1;

	UPROPERTY(EditAnywhere, Category = "Camera|Editor|DebugDraw", Meta = (ClampMin = "0.0"))
	float DebugDrawDurationSeconds = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Camera|Editor|DebugDraw", Meta = (ClampMin = "0.0"))
	float DebugDrawRadius = 4.0f;
};

USTRUCT()
struct FCameraShakeLimits
{
	GENERATED_BODY()

	// 位置限制
	UPROPERTY(EditAnywhere, Category = "Location Limits", meta = (ClampMin = "0"))
	FVector LocationLimits = FVector(100.0f);

	UPROPERTY(EditAnywhere, Category = "Rotation Limits", meta = (ClampMin = "0", Units = "deg"))
	float PitchLimit = 20.0f;

	UPROPERTY(EditAnywhere, Category = "Rotation Limits", meta = (ClampMin = "0", Units = "deg"))
	float YawLimit = 20.0f;

	UPROPERTY(EditAnywhere, Category = "Rotation Limits", meta = (ClampMin = "0", Units = "deg"))
	float RollLimit = 20.0f;
};

UCLASS(config = Game, defaultconfig)
class UNeonCameraSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UNeonCameraSettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Camera");
	}

	UPROPERTY(config, EditAnywhere, Category = "Camera|Collision", meta = (ToolTip = "相机碰撞检测/修正相关配置（球形检测半径、偏移组、是否绘制调试等）"))
	FCameraCollisionSettings CameraCollisionSettings;

	UPROPERTY(config, EditAnywhere, Category = "Camera|Global", meta = (ToolTip = "相机全局通用配置（纵横比、相机滞后等）"))
	FCameraGlobalSettings CameraGlobalSettings;

#if WITH_EDITORONLY_DATA
	UPROPERTY(config, EditAnywhere, Category = "Camera|Editor|Observer|Enable", meta = (ToolTip = "是否启用观察者相机模式（仅编辑器有效）；启用后由小键盘2/4/6/8旋转，7/9缩放"))
	bool bEnableObserverCamera = false;

	UPROPERTY(config, EditAnywhere, Category = "Camera|Editor|Observer|Speed", meta = (ToolTip = "观察者相机绕目标的水平旋转速度（度/秒）；小键盘4/6控制"))
	float ObserverYawSpeedDegPerSec = 200.f;

	UPROPERTY(config, EditAnywhere, Category = "Camera|Editor|Observer|Speed", meta = (ToolTip = "观察者相机绕目标的俯仰旋转速度（度/秒）；小键盘8/2控制"))
	float ObserverPitchSpeedDegPerSec = 200.f;

	UPROPERTY(config, EditAnywhere, Category = "Camera|Editor|Observer|Speed", meta = (ToolTip = "观察者相机缩放速度（厘米/秒）；小键盘7/9控制"))
	float ObserverZoomSpeedCmPerSec = 300.f;

	UPROPERTY(config, EditAnywhere, Category = "Camera|Editor|Observer|Base", meta = (ToolTip = "观察者相机基础位置偏移（本地坐标：X前 Y右 Z上）；最终位置 = Actor中心 + Rotate(TargetOffset)"))
	FVector ObserverTargetOffset = FVector(-200.f, 0.f, 80.f);

	UPROPERTY(config, EditAnywhere, Category = "Camera|Editor|Observer|Limits", meta = (ToolTip = "观察者相机允许的最小距离（厘米）"))
	float ObserverMinDistanceCm = 50.f;

	UPROPERTY(config, EditAnywhere, Category = "Camera|Editor|Observer|Limits", meta = (ToolTip = "观察者相机允许的最大距离（厘米）"))
	float ObserverMaxDistanceCm = 2000.f;

	UPROPERTY(config, EditAnywhere, Category = "Camera|Editor|Observer|View", meta = (ToolTip = "观察者相机的视场角（度）"))
	float ObserverFOV = 90.f;

	UPROPERTY(config, EditAnywhere, Category = "Camera|Editor|Observer|View", meta = (ToolTip = "观察者相机是否沿用玩家相机的后处理（PostProcess）；关闭则清空PP以便纯净观察"))
	bool bObserverUsePlayerPostProcess = true;

	UPROPERTY(config, EditAnywhere, Category = "Camera|Editor|DebugDraw", meta = (ToolTip = "编辑器下绘制摄像机轨迹与角色锚点"))
	FCameraEditorDebugDrawSettings EditorDebugDrawSettings;
#endif

	static const UNeonCameraSettings* Get()
	{
		return GetDefault<UNeonCameraSettings>();
	}

	static UNeonCameraSettings* GetMutable()
	{
		return GetMutableDefault<UNeonCameraSettings>();
	}
};

UCLASS(BlueprintType)
class NEONGAME_API UNeonHitCameraConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	// Camera Shake选择器
	UPROPERTY(EditDefaultsOnly, Category = "Camera Shake")
	TObjectPtr<UChooserTable> CameraShakeChooser;
};
