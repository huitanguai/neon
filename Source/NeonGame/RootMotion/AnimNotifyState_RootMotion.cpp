// Fill out your copyright notice in the Description page of Project Settings.


#include "RootMotion/AnimNotifyState_RootMotion.h"
#include "RootMotion/VMM_Types.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "MotionWarpingComponent.h"
#include "VMM_AnimInstance.h"
#include "VMM_CurveLibrary.h"
#include "VMM_MontageLibrary.h"
#include "Animation/AnimMetaData.h"
#include "Base/Character/NeonCharacterBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Character/LyraCharacter.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/KismetMathLibrary.h"
#include "VisualLogger/VisualLogger.h"
#include "VMM_Types.h"
#include "Tools/NeonLogSetting.h"


//////////////////////////////////////////////////////////////////////////
// UAnimNotifyStatePredict
//////////////////////////////////////////////////////////////////////////

bool UAnimNotifyStatePredict::OnMontagePredict(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	return true;
}

bool UAnimNotifyStatePredict::OnMontagePredictFailed(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	UE_VLOG(MeshComp->GetAnimInstance(), LogNeonVMM, Verbose, TEXT("%llu(Predict), Predict failed, anim : %s"), GFrameCounter, *GetNameSafe(Animation));
	NotifyEnd(MeshComp, Animation, EventReference);
	return true;
}

void UAnimNotifyStatePredict::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	// 如果成功删除蒙太奇通知预测键，则认为已经执行了预测逻辑，不需要再执行NotifyBegin
	if (auto* AnimInstance = MeshComp ? Cast<UVMM_AnimInstance>(MeshComp->GetAnimInstance()) : nullptr)
	{
		if (AnimInstance->RemoveMontagePredictionKey(Animation, EventReference.GetNotify()))
		{
			UE_VLOG(AnimInstance, LogNeonVMM, Verbose, TEXT("%llu(Predict), Remove prediction key, anim : %s"), GFrameCounter, *GetNameSafe(Animation));
			return;
		}
		
		// 可能引擎的NotifyBegin要早于OnMontagePredict
		AnimInstance->AddMontagePredictionKey(Animation, EventReference.GetNotify());
		UE_VLOG(AnimInstance, LogNeonVMM, Verbose, TEXT("%llu(Predict), Add prediction key, anim : %s"), GFrameCounter, *GetNameSafe(Animation));
	}

	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	UE_VLOG(MeshComp->GetAnimInstance(), LogNeonVMM, Verbose, TEXT("%llu(Predict), Notify Begin, anim : %s"), GFrameCounter, *GetNameSafe(Animation));
}

void UAnimNotifyStatePredict::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	UE_VLOG(MeshComp->GetAnimInstance(), LogNeonVMM, Verbose, TEXT("%llu(Predict), Notify End, anim : %s"), GFrameCounter, *GetNameSafe(Animation));
}

//////////////////////////////////////////////////////////////////////////
// UAnimNotifyState_DisableAimOffsetInput
//////////////////////////////////////////////////////////////////////////
UAnimNotifyState_DisableAimOffsetInput::UAnimNotifyState_DisableAimOffsetInput()
{
}


bool UAnimNotifyState_DisableAimOffsetInput::OnMontagePredict(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (!Animation)
	{
		return false;
	}
	
	if (!MeshComp)
	{
		return false;
	}

	auto* AnimInstance = Cast<UVMM_AnimInstance>(MeshComp->GetAnimInstance());
	if (!AnimInstance)
	{
		return false;
	}

	AnimInstance->bUpdateAimOffsetBlendInput = false;
	AnimInstance->DynamicLayerWeight = 1.f;
	AnimInstance->AimOffsetWeight = 0.f;
	AnimInstance->OverrideCurveValue("LocomotionPoseWeight", 1.f);
	
	// Cache current animation pose
	{
		FPoseSnapshot& NewPose = AnimInstance->AddPoseSnapshot(AnimInstance->LocomotionPose.SnapshotName);
		const FRotator theDesiredRotation = FRotator(0.f, AnimInstance->AimOffsetBlendInput.X, 0.f);
		UVMM_AnimInstance::PredictSnapshotPose(NewPose, AnimInstance->GetOwningComponent(), theDesiredRotation);
	}
	
	AnimInstance->CharacterMovementComp->SetIgnoreRotationInput(true);
	return true;
}

void UAnimNotifyState_DisableAimOffsetInput::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                                         float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (!Animation)
	{
		return;
	}
	
	if (!MeshComp)
	{
		return;
	}
	
	auto* AnimInstance = Cast<UVMM_AnimInstance>(MeshComp->GetAnimInstance());
	if (!AnimInstance)
	{
		return;
	}
	
	// if (AnimInstance->RemoveMontagePredictionKey(Animation, EventReference.GetNotify()))
	// {
	// 	return;
	// }
	
	FVector DrawLocation(MeshComp->GetOwner()->GetActorLocation());
	UE_VLOG_ARROW(AnimInstance, "Prone", Display,
		DrawLocation,
		DrawLocation + AnimInstance->CharacterMovementComp->GetCharacterRotation().Vector() * 100.f,
		FColor::Green, TEXT("2"));
						
	//if (AnimInstance->CharacterOwner->IsTargetedRotationMode4GameplayTag())
	{
		// Calculate desired character rotation
		const FRotator theDesiredRotation = UKismetMathLibrary::ComposeRotators(AnimInstance->CharacterMovementComp->GetCharacterRotation(), FRotator(0.f, AnimInstance->PrevAimOffsetBlendInput.X, 0.f));
		
		float Angle = FLT_MAX;
		AnimInstance->CharacterMovementComp->PhysicsDesiredRotation(FLT_MAX, theDesiredRotation, &Angle);
	}
					
	UE_VLOG_ARROW(AnimInstance, "Prone", Display,
		DrawLocation,
		DrawLocation + AnimInstance->CharacterMovementComp->GetCharacterRotation().Vector() * 100.f,
		FColor::Yellow, TEXT("2"));
	
	AnimInstance->RemoveMontagePredictionKey(Animation, EventReference.GetNotify());
						
	//UE_VLOG_UELOG(AnimInstance, LogTemp, Error, TEXT("%llu, Inverse Rot"), GFrameCounter);
	
	// //if (AnimInstance->CharacterOwner->IsTargetedRotationMode4GameplayTag())
	// {
	// 	// Calculate desired character rotation
	// 	FRotator theDesiredRotation = AnimInstance->CharacterOwner->GetControlRotation();
	// 	AnimInstance->CharacterMovementComp->CalculateDesiredRotation(theDesiredRotation);
	// 	float Angle = FLT_MAX;
	// 	AnimInstance->CharacterMovementComp->PhysicsDesiredRotation(FLT_MAX, theDesiredRotation, &Angle);
	// 	
	// 	// const FRotator CurrenRotation = AnimInstance->CharacterMovementComp->GetCharacterRotation();
	// 	//
	// 	// // const FRotator DeltaRotation = UKismetMathLibrary::NormalizedDeltaRotator(CurrenRotation,AnimInstance->CharacterMovementComp->GetCharacterRotation());
	// 	// //
	// 	// // AnimInstance->CharacterOwner->GetMesh()->AddRelativeRotation(DeltaRotation);
	// }
}

void UAnimNotifyState_DisableAimOffsetInput::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);
}

void UAnimNotifyState_DisableAimOffsetInput::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	
	if (!Animation)
	{
		return;
	}
	
	if (!MeshComp)
	{
		return;
	}

	auto* AnimInstance = Cast<UVMM_AnimInstance>(MeshComp->GetAnimInstance());
	if (!AnimInstance)
	{
		return;
	}
	
	AnimInstance->CharacterMovementComp->SetIgnoreRotationInput(false);

	AnimInstance->DynamicLayerWeight = 0.f;
	AnimInstance->bUpdateAimOffsetBlendInput = true;
}

//////////////////////////////////////////////////////////////////////////
// UAnimNotify_SetCurveValue
//////////////////////////////////////////////////////////////////////////
UAnimNotify_SetCurveValue::UAnimNotify_SetCurveValue()
{
}

FString UAnimNotify_SetCurveValue::GetNotifyName_Implementation() const
{
	const auto CurvesName = GetCurvesName();
	const auto NotifyName = CurvesName.IsNone()
		? "SetCurve" // Can also use class name but too long: `Super::GetNotifyName_Implementation()`
		: FString::Format(TEXT("{0} (Curve)"), { GetCurvesName().ToString() });

	return NotifyName;
}

void UAnimNotify_SetCurveValue::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	auto* AnimInstance = Cast<UVMM_AnimInstance>(MeshComp->GetAnimInstance());
	if (!AnimInstance)
	{
		return;
	}
		
	if (AnimInstance->RemoveMontagePredictionKey(Animation, EventReference.GetNotify()))
	{
		return;
	}
	
	if (bLerpAnimLayerWeight)
	{
		if (auto* VMMAnimInstance = Cast<UVMM_AnimInstance>(AnimInstance))
		{
			// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
			NEON_UE_LOG(VMMAnimInstance->CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("蒙太奇:%s, bLerpAnimLayerWeight为true, 准备调用StartOverlayPreviousLayerWeight"),
				*GetNameSafe(Animation));
			// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
			
			VMMAnimInstance->StartOverlayPreviousLayerWeight();
		}
	}
	NotifyTick(MeshComp, Animation, 0.f, EventReference);
}

void UAnimNotify_SetCurveValue::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);
	
	if (!Animation)
	{
		return;
	}
	
	if (!MeshComp)
	{
		return;
	}

	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (!AnimInstance)
	{
		return;
	}
	
	const FAnimMontageInstance* MontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, Animation, false);
	if (!MontageInstance)
	{
		return;
	}

	const float MontagePos = MontageInstance->GetPosition();
	
	for (const auto& [CurveName, FloatCurve] : Curves)
	{
		const FRichCurve* RichCurve = FloatCurve.GetRichCurveConst();
		if (!RichCurve || !RichCurve->HasAnyData())
		{
			continue;
		}
		
		const float Value = RichCurve->Eval(MontagePos);
		AnimInstance->OverrideCurveValue(CurveName, Value);


		if (bLerpAnimLayerWeight)
		{
			if (auto* VMMAnimInstance = Cast<UVMM_AnimInstance>(AnimInstance))
			{
				// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
				NEON_UE_LOG(VMMAnimInstance->CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("蒙太奇位置:%.3f, 曲线名:%s, 曲线值:%.3f, 准备调用LerpAnimLayerWeight"),
					MontagePos,
					*CurveName.ToString(),
					Value);
				// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
				
				VMMAnimInstance->LerpAnimLayerWeight(Value);
			}
		}
	}
}

void UAnimNotify_SetCurveValue::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	
	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (!AnimInstance)
	{
		return;
	}
	
	if (bLerpAnimLayerWeight)
	{
		if (auto* VMMAnimInstance = Cast<UVMM_AnimInstance>(AnimInstance))
		{
			// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
			NEON_UE_LOG(VMMAnimInstance->CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("[动画层权重追踪] NotifyEnd - 动画:%s, 准备调用ClearOverlayPreviousLayerWeight"),
				*GetNameSafe(Animation));
			// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
			
			VMMAnimInstance->ClearOverlayPreviousLayerWeight();
		}
	}
}

FName UAnimNotify_SetCurveValue::GetCurvesName() const
{
	// Show the first curve name if we only have one
	if (Curves.Num() == 1)
	{
		return Curves.begin()->Key;
	}

	// TODO: Handle the situation for muti-curves
	return NAME_None;
}

void UAnimNotify_SetCurveValue::SetCurves(TMap<FName, FRuntimeFloatCurve> InCurves)
{
	Curves = InCurves;
}

void UAnimNotifyState_StopCurrentActiveMontage::NotifyBegin(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
}

void UAnimNotifyState_StopCurrentActiveMontage::NotifyTick(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (!Animation)
	{
		return;
	}
	
	if (!MeshComp)
	{
		return;
	}

	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (!AnimInstance)
	{
		return;
	}

	AActor* Actor = MeshComp->GetOwner();
	if (!Actor)
	{
		return;
	}
	
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
	if (nullptr == LyraCharacter)
	{
		return;
	}

	UNeonCharacterMovementComponentBase* CharacterMovement = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement());
	if (nullptr == CharacterMovement)
	{
		return;
	}
	
	if (LyraCharacter->IsLocallyControlled() && CharacterMovement->HasValidPlayerInput())
	{
		
		LyraCharacter->StopDesiredActiveMontage(Animation, BlendOutTime, Interrupt);
	}
}

void UAnimNotifyState_StopCurrentActiveMontage::NotifyEnd(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
}

void UAnimNotifyState_RootMotion::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (MeshComp)
	{
		if (ACharacter* Character = Cast<ACharacter>(MeshComp->GetOwner()))
		{
			if (APlayerController* PlayerController = Cast<APlayerController>(Character->GetController()))
			{
				PlayerController->SetIgnoreMoveInput(true);
			}
			if (auto* MovementComponent = Cast<UNeonCharacterMovementComponentBase>(Character->GetCharacterMovement()))
			{
				MovementComponent->ConsumeInputVector();
				MovementComponent->bOrientRotationToMovement = false;
			}
		}
	}

	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
}

void UAnimNotifyState_RootMotion::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (CVarVMM_EnableRootMotion.GetValueOnAnyThread())
	{
		return;
	}

	if (!MeshComp)
	{
		return;
	}

	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (!AnimInstance)
	{
		return;
	}

	FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveMontageInstance();
	if (!MontageInstance)
	{
		return;
	}

	const FTransform LocalRootMotion = UMotionWarpingUtilities::ExtractRootMotionFromAnimation(Animation, MontageInstance->GetPreviousPosition(), MontageInstance->GetPosition());

	if (ACharacter* Character = Cast<ACharacter>(MeshComp->GetOwner()))
	{
		if (UCharacterMovementComponent* MovementComponent = Character->GetCharacterMovement())
		{
			MovementComponent->SimulateRootMotion(FrameDeltaTime, LocalRootMotion);
		}
	}
}

void UAnimNotifyState_RootMotion::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (MeshComp)
	{
		if (ACharacter* Character = Cast<ACharacter>(MeshComp->GetOwner()))
		{
			if (APlayerController* PlayerController = Cast<APlayerController>(Character->GetController()))
			{
				PlayerController->SetIgnoreMoveInput(false);
			}
			if (auto* MovementComponent = Cast<UNeonCharacterMovementComponentBase>(Character->GetCharacterMovement()))
			{
				MovementComponent->bOrientRotationToMovement = true;
			}
		}
	}

	Super::NotifyEnd(MeshComp, Animation, EventReference);
}
