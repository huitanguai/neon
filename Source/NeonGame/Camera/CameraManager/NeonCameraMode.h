// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Camera/PlayerCameraManager.h"
#include "CineCameraComponent.h"
#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"

#include "NeonCameraMode.generated.h"

struct FNeonCameraData;
class ANeonPlayerController;
class ANeonPlayerCameraManager;
class UCameraShakeBase;

UCLASS()
class NEONGAME_API UNeonPostProcessDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Post process settings to use for this camera. Don't forget to check the properties you want to override */
	UPROPERTY(Interp, BlueprintReadWrite, meta=(ShowOnlyInnerProperties))
	struct FPostProcessSettings PostProcessSettings;
};


UENUM(BlueprintType)
enum class ECustomBlendFunction : uint8
{
    Linear      UMETA(DisplayName = "Linear"),
    Cubic       UMETA(DisplayName = "Cubic"),
    EaseInOut   UMETA(DisplayName = "Ease In Out"),
    EaseIn      UMETA(DisplayName = "Ease In"),
    EaseOut     UMETA(DisplayName = "Ease Out"),
    Custom      UMETA(DisplayName = "Custom Curve")
};

//改变相机效果的类型
UENUM(BlueprintType)
enum class ECameraEffectType : uint8
{
	ECET_None = 0,
	ECET_FOV,
	ECET_ArmLength,
	ECET_SocketOffset,
	ECET_TargetOffset,
	ECET_RotationOffset
};

USTRUCT(BlueprintType)
struct FCustomTransitionParams
{
    GENERATED_USTRUCT_BODY()

    // 是否使用混出
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend Out")
    bool bUseBlendOut = false;

    // 混出设置 - 只在启用混出时显示，否则完全隐藏
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend Out",
        meta = (EditCondition = "bUseBlendOut", EditConditionHides))
    float BlendOutTime = 0.15f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend Out",
        meta = (EditCondition = "bUseBlendOut", EditConditionHides))
    ECustomBlendFunction BlendOutFunction = ECustomBlendFunction::Cubic;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend Out",
        meta = (EditCondition = "bUseBlendOut && (BlendOutFunction == ECustomBlendFunction::EaseIn || BlendOutFunction == ECustomBlendFunction::EaseOut || BlendOutFunction == ECustomBlendFunction::EaseInOut)", 
              EditConditionHides))
    float BlendOutExponent = 2.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend Out",
        meta = (EditCondition = "bUseBlendOut && BlendOutFunction == ECustomBlendFunction::Custom", 
              EditConditionHides))
    TObjectPtr<UCurveFloat> BlendOutCurve = nullptr;

    // 混入设置
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend In")
    float BlendInTime = 0.15f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend In")
    ECustomBlendFunction BlendInFunction = ECustomBlendFunction::Cubic;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend In",
        meta = (EditCondition = "BlendInFunction == ECustomBlendFunction::EaseIn || BlendInFunction == ECustomBlendFunction::EaseOut || BlendInFunction == ECustomBlendFunction::EaseInOut", 
              EditConditionHides))
    float BlendInExponent = 2.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blend In",
        meta = (EditCondition = "BlendInFunction == ECustomBlendFunction::Custom", 
              EditConditionHides))
    TObjectPtr<UCurveFloat> BlendInCurve = nullptr;
	
    // 是否锁定正在离开的视角
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Common")
    bool bLockOutgoing = false;
	FCustomTransitionParams() {}

	// 获取混入混合系数
	float GetBlendInAlpha(const float TimePct) const
	{
		const float ClampedPct = FMath::Clamp(TimePct, 0.f, 1.f);
		return GetBlendAlpha(ClampedPct, BlendInFunction, BlendInExponent, BlendInCurve);
	}

	// 获取混出混合系数
	float GetBlendOutAlpha(const float TimePct) const
	{
		const float ClampedPct = FMath::Clamp(TimePct, 0.f, 1.f);
		return GetBlendAlpha(ClampedPct, BlendOutFunction, BlendOutExponent, BlendOutCurve);
	}

private:
	// 通用混合计算函数
	float GetBlendAlpha(const float ClampedPct, ECustomBlendFunction BlendFunc, float Exponent, UCurveFloat* CustomCurve) const
	{
		switch (BlendFunc)
		{
		case ECustomBlendFunction::Linear:
			return FMath::Lerp(0.f, 1.f, ClampedPct);

		case ECustomBlendFunction::Cubic:
			return FMath::CubicInterp(0.f, 0.f, 1.f, 0.f, ClampedPct);

		case ECustomBlendFunction::EaseInOut:
			return FMath::InterpEaseInOut(0.f, 1.f, ClampedPct, Exponent);

		case ECustomBlendFunction::EaseIn:
			return FMath::Lerp(0.f, 1.f, FMath::Pow(ClampedPct, Exponent));

		case ECustomBlendFunction::EaseOut:
			return FMath::Lerp(0.f, 1.f, FMath::Pow(ClampedPct, 
				(FMath::IsNearlyZero(Exponent) ? 1.f : (1.f / Exponent))));

		case ECustomBlendFunction::Custom:
			if (CustomCurve)
			{
				return CustomCurve->GetFloatValue(ClampedPct);
			}
			return ClampedPct;

		default:
			return 1.f;
		}
	}

public:
	// 获取混入速率
	float GetBlendInRate() const
	{
		return BlendInTime > 0.f ? 1.f / BlendInTime : 1.f;
	}

	// 获取混出速率
	float GetBlendOutRate() const
	{
		return BlendOutTime > 0.f ? 1.f / BlendOutTime : 1.f;
	}

	// 检查是否有混出设置
	bool HasBlendOut() const
	{
		return bUseBlendOut;
	}
};

/**
 * Base class for Camera Mode implementations. Has functions and settings for camera activation, updating, and whether or not to use cine cam properties
 */
UCLASS(Blueprintable)
class NEONGAME_API UNeonCameraMode : public UObject
{
	GENERATED_BODY()

public:
	UNeonCameraMode();

	virtual FString  DisplayDebug();
	
	virtual void UpdateCameraModeData(const FNeonCameraData* InCameraData);
	
	/** Skips interpolation steps for the current camera mode to cleanly handle specific situations depending on the camera mode */
	virtual void SkipNextInterpolation();

	/** Notify camera that it "active", i.e. the primary camera. */
	virtual void OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode);

	/** Notify camera that it is no longer the primary camera.  Might still be processing as it blends out. */
	virtual void OnBecomeInactive(AActor* ViewTarget, UNeonCameraMode* NewActiveMode);

	/** Notify camera Mode created */
	virtual void OnCreated();
	
	/** Called by the CitySampleCameraManager in UpdateViewTarget, camera mode implementations can use this to tailor their update logic as needed*/
	virtual void UpdateCamera(class AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime, struct FTViewTarget& OutVT);

	/** Called when this mode is fully blended out and removed from the stack, as in it has no more influence */
	virtual void OnRemovedFromStack() {};
	
	/** Camera actor this mode is bound to */
	UPROPERTY(transient)
	TObjectPtr<ANeonPlayerCameraManager> PlayerCamera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition")
	FCustomTransitionParams TransitionParams;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PostProcess")
	TSoftObjectPtr<UNeonPostProcessDataAsset> PostProcessData;
	
	/** Desired FOV.  Full angle, in degrees (e.g. 90.f) */
	UPROPERTY()
	float FOV = 75.f;
	
	/** List for tracking actors that block the camera */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> BlockingActors;
	
	/** 
	 * returns true if this mode should stop simulating while transitioning out, and blend hold its last POV while active 
	 * returns false to keep simulating while transitioning out
	 */
	virtual bool ShouldLockOutgoingPOV() const;
	
	/**
	 *	相机效果通知
	 *
	 *	通过清理TimerHandle来控制相机抖动结束
	 *
	 * */
	UFUNCTION(BlueprintCallable)
	virtual void CameraShakeNotify(FTimerHandle& TimerHandle,ECameraEffectType EffectType,UCurveBase* Curve,float TimeStamp);

protected:

	/** Flag to keep track of whether the current camera mode is active */
	bool bIsActive = false;
	
	/** Attempts to cast and return the camera modes's owning CitySample Player Controller */
	ANeonPlayerController* GetOwningNeonPC() const;
	
	/** When true, camera modes will reset certain interpolators. Useful for hard cuts or unique camera situations */
	bool bSkipNextInterpolation = false;

	/** Camera to world transform that is cached and can be used when something wants to easily access the camera's transform */
	FTransform LastCameraToWorld;
};
