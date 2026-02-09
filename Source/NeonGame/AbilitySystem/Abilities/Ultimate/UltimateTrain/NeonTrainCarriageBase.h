// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonTrainBase.h"
#include "GameFramework/Actor.h"
#include "Task/NeonTaskItemActorBase.h"
#include "NeonTrainCarriageBase.generated.h"

UCLASS()
class NEONGAME_API ANeonTrainCarriageBase : public ANeonTaskItemActorBase
{
	GENERATED_BODY()
protected:
	 virtual void BeginPlay() override;
public:
	ANeonTrainCarriageBase();

	/**
	 * 获取导弹发射位置
	 * @param Index 发射位置索引 用于获取对应的SocketLocation
	 */
	UFUNCTION(BlueprintImplementableEvent)
	FTransform GetLaunchTransform(int32 Index);
	
	/** 获取车厢SKM */
	UFUNCTION(BlueprintNativeEvent)
	USceneComponent* GetSKMComp();
	
	UFUNCTION(BlueprintCallable)
	void SetCarriagePlayerUID(const int64 PlayerUID)
	{
		CarriagePlayerUID = PlayerUID;
	}

	UFUNCTION(BlueprintCallable)
	void UpdateTrainCarriageData(const int64 PlayerUID,int32 NewUltimateSkillID)
	{
		CarriagePlayerUID = PlayerUID;
		UltimateSkillID = NewUltimateSkillID;
		OnUpdateTrainCarriageData(PlayerUID,NewUltimateSkillID);
	}
	UFUNCTION(BlueprintNativeEvent)
	void OnUpdateTrainCarriageData(const int64 PlayerUID,int32 NewUltimateSkillID);
	
	UFUNCTION(BlueprintPure)
	int64 GetCarriagePlayerUID() const { return CarriagePlayerUID; }
	
	
	UFUNCTION(BlueprintPure)
	UUltimateTrainCameraConfig* GetCarriageAnimDataConfig() const;
	
	UFUNCTION()
	virtual void OnReadyForLaunch(const FTrainLaunchPolicyInstanceHandle& NewPolicyInstanceHandle);
	
	UFUNCTION()
	virtual void OnInstanceLaunch(AUltimateLaunchInstanceBase* Instance,int32 LaunchIndex);
	
	UFUNCTION()
	virtual void OnLaunchEnd();
protected:
	UFUNCTION(BlueprintNativeEvent)
	void BP_OnReadyForLaunch();
	
	UFUNCTION(BlueprintNativeEvent)
	void BP_OnInstanceLaunch(AUltimateLaunchInstanceBase* Instance,int32 LaunchIndex);
	
	UFUNCTION(BlueprintNativeEvent)
	void BP_OnLaunchEnd();
	
	UFUNCTION(BlueprintPure)
	UNeonUltimateLaunchPolicyBase* GetCurrentPolicyInstance() const;
protected:
	UPROPERTY(BlueprintReadWrite,EditDefaultsOnly,Category="TrainCarriageBase | CameraAnim")
	TObjectPtr<UUltimateTrainCameraConfig> CameraAnimConfig;
	UPROPERTY(BlueprintReadonly)
	int32 UltimateSkillID;
private:
	// 该车厢的PlayerIndex
	int64 CarriagePlayerUID;
	FTrainLaunchPolicyInstanceHandle PolicyInstanceHandle;
};
