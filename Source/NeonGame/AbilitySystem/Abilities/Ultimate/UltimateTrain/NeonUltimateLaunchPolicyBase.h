// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "NeonUltimateTrainDataType.h"
#include "Engine/NetSerialization.h"
#include "NeonUltimateLaunchPolicyBase.generated.h"

/**
 * 
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnUltimateLaunchPolicyStateChange,FUltimateLaunchPolicyStateEventData,NewStateData);

UCLASS(BlueprintType, Blueprintable,Abstract)
class NEONGAME_API UNeonUltimateLaunchPolicyBase : public UObject
{
	GENERATED_BODY()
	friend class ANeonTrainBase;
	friend struct FTrainLaunchPolicyContainer;
public:
	//Unreal
	virtual bool IsSupportedForNetworking() const override;
	virtual UWorld* GetWorld() const override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	//Policy
	virtual void Init(ANeonTrainBase* InTrainBase,int64 PlayerID,int32 NewSkillID);
	virtual void ReadyToLaunch(const TArray<FVector> InTargetPoint = {});
	virtual void Tick(float DeltaTime);
	virtual void EndPolicy();
	virtual void LaunchInstance(AUltimateLaunchInstanceBase* Instance,int32 Index);
	bool CanTick()const{return TickOnBegin;}
	
	//Data
	UFUNCTION(BlueprintPure)
	EUltimateLaunchPolicyStateType GetCurrentPolicyState()const; 
	
	UFUNCTION(BlueprintPure)
	TArray<FVector> GetLaunchTargetPoint()const;
	
	UFUNCTION(BlueprintPure)
	int64 GetPlayerID()const{return PlayerID;}
	
	UFUNCTION(BlueprintPure)
	int32 GetSkillID()const{return SkillID;}
	
	UFUNCTION(BlueprintPure)
	int32 GetTrianCarrierIndex()const{return TrianCarriageIndex;}
	
	UFUNCTION(BlueprintPure)
	ANeonTrainBase* GetTrainBase()const;
	
	UFUNCTION(BlueprintPure)
	ALyraCharacter* GetCurrentUserCharacter() const;
	
	UFUNCTION(BlueprintCallable)
	void SetTrainBase(ANeonTrainBase* NewTrainBase);
	
	UFUNCTION(BlueprintPure)
	bool IsReplicate()const;
	
	UFUNCTION(BlueprintPure)
	bool HasAuthority()const;
	
	UFUNCTION(BlueprintCallable)
	FTransform GetLaunchTransform(int32 LaunchInstanceIndex) const;
	
	UFUNCTION(BlueprintCallable)
	TArray<AUltimateLaunchInstanceBase*> GetAllLaunchInstance() const;
	
	UFUNCTION(BlueprintCallable)
	int32 GetActiveCount()const{return ActiveCount;}
	
	UFUNCTION(BlueprintCallable)
	void CacheLaunchInstance(AUltimateLaunchInstanceBase* NewInstance,int32 Index);
	
	UFUNCTION(BlueprintCallable)
	FTrainLaunchPolicyInstanceHandle GetPolicyInstanceHandle()const;
	
	UFUNCTION(BlueprintCallable)
	ANeonTrainCarriageBase* GetTrainCarrier()const;
	
	UFUNCTION()
	void AddNewLaunchInstance(AUltimateLaunchInstanceBase* NewInstance,int32 Index);

	UFUNCTION()
	void SetActiveCount(int32 NewCount);
protected:
	UFUNCTION(BlueprintNativeEvent)
	void OnReadyToLaunch();
	
	UFUNCTION(BlueprintNativeEvent)
	void OnPolicyTick(float DeltaTime);
	
	UFUNCTION(BlueprintNativeEvent)
	void OnPolicyEnd();
	
	UFUNCTION(BlueprintNativeEvent)
	void OnLaunchInstance(AUltimateLaunchInstanceBase* Instance,int32 Index);
	
	UFUNCTION(BlueprintNativeEvent)
	void OnPolicyStateChange(EUltimateLaunchPolicyStateType NewState);
	
	UFUNCTION(BlueprintCallable,BlueprintAuthorityOnly)
	void PushNewPolicyState(EUltimateLaunchPolicyStateType NewState);
	
	UFUNCTION(BlueprintCallable,BlueprintAuthorityOnly)
	void CallEndPolicy();
	
	UFUNCTION()
	void SetDynamicID(uint8 NewID);
	UFUNCTION()
	uint8 GetDynamicID()const{return DynamicID;}
private:
	UFUNCTION()
	void OnRep_CurrentStateType();
	UFUNCTION()
	void OnRep_StateTypeQueue();
	
	UFUNCTION()
	void ClearAllPolicyData();
	
	UFUNCTION()
	void SetNewState(EUltimateLaunchPolicyStateType NewState);
public:
	UPROPERTY(BlueprintAssignable)
	FOnUltimateLaunchPolicyStateChange OnLaunchPolicyStateChange;
	
protected:
	UPROPERTY(EditDefaultsOnly, Category = "Policy|Replicate")
	bool bIsReplicate = true;
	UPROPERTY(EditDefaultsOnly, Category = "Policy|Base")
	bool TickOnBegin = false;

	//
	UPROPERTY(Replicated)
	int32 ActiveCount = 0;
private:
	UPROPERTY(Replicated,Transient)
	TArray<FVector_NetQuantize> TargetPoint;
	UPROPERTY(Replicated,Transient)
	int64 PlayerID;
	UPROPERTY(Replicated,Transient)
	TWeakObjectPtr<ANeonTrainBase> TrainBase;
	UPROPERTY(Replicated,Transient)
	uint8 DynamicID;
	
	// placed
	UPROPERTY(ReplicatedUsing = OnRep_StateTypeQueue,Transient)
	TArray<EUltimateLaunchPolicyStateType> StateTypeQueue;
	
	UPROPERTY(Transient)
	TArray<TObjectPtr<AUltimateLaunchInstanceBase>> LaunchInstanceCache;
	UPROPERTY(Transient)
	int32 SkillID;
	UPROPERTY(Transient)
	int32 TrianCarriageIndex;
	
	UPROPERTY(Transient)
	int32 CurrentStateQueueTypeIndex = -1;
};
