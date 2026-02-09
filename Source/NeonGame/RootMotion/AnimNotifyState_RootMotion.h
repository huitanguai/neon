// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Animation/AnimNotifyQueue.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_RootMotion.generated.h"

class UAnimSequenceBase;
class USkeletalMeshComponent;

/**
 * 
 */
UCLASS()
class NEONGAME_API UAnimNotifyStatePredict : public UAnimNotifyState
{
	GENERATED_BODY()

public:

	virtual bool OnMontagePredict(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
	const FAnimNotifyEventReference& EventReference);
	virtual bool OnMontagePredictFailed(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
	const FAnimNotifyEventReference& EventReference);
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;	
};

UCLASS(editinlinenew, Const, hideCategories = Object, collapseCategories, MinimalAPI, Meta = (DisplayName = "Disable Aim Offset Input"))
class UAnimNotifyState_DisableAimOffsetInput : public UAnimNotifyStatePredict
{
	GENERATED_BODY()

public:

	UAnimNotifyState_DisableAimOffsetInput();
		
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TObjectPtr<class UAnimSequence> DynamicBasePose;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TObjectPtr<class UBlendSpace> DynamicAimOffset;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TMap<TObjectPtr<UBlendSpace>, FRuntimeFloatCurve> RemapCurves;

	virtual bool OnMontagePredict(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;	
};

UCLASS(editinlinenew, Const, hideCategories = Object, collapseCategories, MinimalAPI, Meta = (DisplayName = "Set Curve Value"))
class UAnimNotify_SetCurveValue : public UAnimNotifyStatePredict // @TODO: Name to state
{
	GENERATED_BODY()

public:

	UAnimNotify_SetCurveValue();

	virtual FString GetNotifyName_Implementation() const override;
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;	

	UFUNCTION()
	FName GetCurvesName() const;
protected:
#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TObjectPtr<class USkeleton> Skeleton;
#endif
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TMap<FName, FRuntimeFloatCurve> Curves;
		
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Optional")
	bool bLerpAnimLayerWeight = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Optional")
	bool bDisableUpdateAimOffsetBlendInput = false;

public:

	UFUNCTION(BlueprintCallable, Category = "AnimNotify")
	void SetCurves(TMap<FName, FRuntimeFloatCurve> InCurves);
	
};

UCLASS(editinlinenew, Const, hideCategories = Object, collapseCategories, MinimalAPI, Meta = (DisplayName = "Locomotion Stop Current Active Montage"))
class UAnimNotifyState_StopCurrentActiveMontage : public UAnimNotifyState
{
	GENERATED_BODY()

public:

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;


public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float BlendOutTime = -1.0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	bool Interrupt = true;
	
};


/**
 * 
 */
UCLASS()
class NEONGAME_API UAnimNotifyState_RootMotion : public UAnimNotifyState
{
	GENERATED_BODY()

public:

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;	
};
