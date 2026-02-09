// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Animation/AnimInstance.h"
#include "NeonEquipmentShowActor.generated.h"

class UAnimMontage;
class UAnimationAsset;
class ULyraEquipmentInstance;
class UWidgetComponent;

UCLASS()
class ANeonEquipmentShowActor : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	ANeonEquipmentShowActor();

	void SetEquipmentInstance(ULyraEquipmentInstance* EquipmentInstance);

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<USkeletalMeshComponent> ShowSkeletalMesh;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UWidgetComponent> Widget3D{nullptr};

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void PlayAnimation(UAnimMontage* MontageToPlay, float InPlayRate = 1.f, EMontagePlayReturnType ReturnValueType = EMontagePlayReturnType::MontageLength, float InTimeToStartMontageAt=0.f, bool bStopAllMontages = true);

	UFUNCTION(BlueprintNativeEvent)
	void StopAnimation(float InBlendOutTime,UAnimMontage* MontageToPlay);

	UFUNCTION(BlueprintNativeEvent)
	void StopAllAnimation(float InBlendOutTime);

	virtual void StopAllAnimationInner(float InBlendOutTime);
	
	void AttachToCharacter(USceneComponent* Parent, const FAttachmentTransformRules& AttachmentRules, FName SocketName);

	ULyraEquipmentInstance* GetOwnEquipmentInstance();

	void AttachToCharacter(USceneComponent* InParent, const FAttachmentTransformRules& InRules, FName InSocketName, const FTransform& FinalRelativeTransform, float InDuration = 0.2f);
	
	bool bIsLerpingAttachment = false;
	float CurrentLerpTime = 0.0f;
	float TotalLerpDuration = 0.0f;

	FTransform StartRelativeTransform;
	FTransform TargetRelativeTransform;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<ULyraEquipmentInstance> OwnEquipmentInstance;

	UPROPERTY()
	bool bInitialAttach = false;

	UPROPERTY()
	bool bInitialVisible = false;
	
	virtual void OnRep_AttachmentReplication() override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, BlueprintPure)
	USkeletalMeshComponent* GetShowSkeletalMesh();

	bool GetInitialAttach();
	
	bool GetInitialVisible();

	void SetInitialVisible(bool bVisible);
};
