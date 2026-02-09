// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NiagaraMeshRendererProperties.h"
#include "Engine/DataAsset.h"
#include "Kismet/KismetMathLibrary.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/NeonUltimateTrainDataType.h"
#include "UltimateTrainCamerData.generated.h"

class UCustomUltimateTrainCameraLogicBase;
class UCameraAnimationSequence;
/**
 * 
 */
#define ULTIMATECAMERABLENDINTAG ("Event.Skill.Ultimate.CameraBlendIn")
#define ULTIMATECAMERABLENDOUTTAG ("Event.Skill.Ultimate.CameraBlendOut")

UENUM(BlueprintType)
enum class UltimateTrainCameraFocusType : uint8
{
	OwnerTrainCarriage UMETA(DisplayName = "对应车厢"),
	FistMissileInstance UMETA(DisplayName = "第一个运载实例"),
	LastMissileInstance UMETA(DisplayName = "最后一个运载实例"),
	CustomMissileInstanceIndex UMETA(DisplayName = "自定义运载实例Index"),
	CustomLogicTransform  UMETA(DisplayName = "自定义计算"),
};

USTRUCT(BlueprintType)
struct FUltimateTrainCameraBlendEventData
{
	GENERATED_BODY()
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Other")
	float BlendTime = 0.f;
};



USTRUCT(BlueprintType)
struct FUltimateTrainCameraSectionData
{
	GENERATED_BODY()
	FORCEINLINE bool operator==(const FUltimateTrainCameraSectionData& Other) const
	{
		return StartTime == Other.StartTime && CameraAnimation == Other.CameraAnimation;
	}

public:
	//开始时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Other")
	float StartTime = 0.f;
	/** 相机焦点目标Type */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Animation")
	UltimateTrainCameraFocusType FocusType;
	/** 运载实例Index */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Animation",meta = (EditCondition = "FocusType == UltimateTrainCameraFocusType::CustomMissileInstanceIndex",EditConditionHides))
	int32 CustomIndex = 0;
	/** 车厢相机插槽 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Attach",meta = (EditCondition = "FocusType == UltimateTrainCameraFocusType::OwnerTrainCarriage",EditConditionHides))
	FName CarriageSocket = FName(TEXT("Camera"));
	/** 相机动画 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Animation",meta = (AllowedClasses = "/Script/TemplateSequence.CameraAnimationSequence"))
	FSoftObjectPath CameraAnimation;
	
	//材质变化或其他过渡效果预留
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Other")
	float BlendInTime = 0.2f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Other")
	float BlendOutTime = 0.2f;
};

UCLASS(BlueprintType, Blueprintable, Category="NeonTrainLaser")
class UUltimateTrainCameraConfig : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Preview")
	FString UITitle;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Preview")
	TSubclassOf<UUserWidget> UIContentWidgetClass;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Base")
	EUltimateLaunchPolicyStateType StartState = EUltimateLaunchPolicyStateType::OnLaunch;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Base")
	EUltimateLaunchPolicyStateType StopState = EUltimateLaunchPolicyStateType::Completed;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Animation")
	TArray<FUltimateTrainCameraSectionData> CameraAnimSection;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Animation")
	TSubclassOf<UCustomUltimateTrainCameraLogicBase> CustomLogicClass;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Animation")
	float DelayDisableTime = 1.f;
	
	FUltimateTrainCameraSectionData GetSectionByTime(float CurrentTime) const
	{
		for (auto it = CameraAnimSection.CreateConstIterator(); it; ++it)
		{
			float CurrentSectionTime = it->StartTime;
			float NextSectionTime = CameraAnimSection.IsValidIndex(it.GetIndex() + 1)? CameraAnimSection[it.GetIndex() + 1].StartTime : 99.f;
			if (UKismetMathLibrary::InRange_FloatFloat(CurrentTime,CurrentSectionTime,NextSectionTime,true,false))
			{
				return *it;
			}
		}
		return {};
	}
	bool GetNexSectionData(const FUltimateTrainCameraSectionData& CurrentSectionData,FUltimateTrainCameraSectionData& NextSectionData)
	{
		int32 CurrentIndex = CameraAnimSection.Find(CurrentSectionData);
		if (CameraAnimSection.IsValidIndex(CurrentIndex + 1))
		{
			NextSectionData = CameraAnimSection[CurrentIndex + 1];
			return true;
		}
		return false;
	}
};
