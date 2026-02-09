// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAbilityTask_LookAndMoveTo.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"


UNeonAbilityTask_RotateAndMoveTo::UNeonAbilityTask_RotateAndMoveTo(const FObjectInitializer& ObjectInitializer)
{
	bTickingTask = true;
	RootMotionSourceID = 0;
	ElapsedTime = 0.f;
}

UNeonAbilityTask_RotateAndMoveTo* UNeonAbilityTask_RotateAndMoveTo::CreateRotateAndMoveTask(
	UGameplayAbility* OwningAbility, FVector TargetLocation, EMoveAndRotateMode RotationMode, FRotator FixedRotation,
	float Duration, float CompletionRange, float RotationSpeed, UCurveVector* MovementCurve)
{
	UNeonAbilityTask_RotateAndMoveTo* MyTask = NewAbilityTask<UNeonAbilityTask_RotateAndMoveTo>(OwningAbility);
	MyTask->DestLocation = TargetLocation;
	MyTask->RotMode = RotationMode;
	MyTask->DestRotation = FixedRotation;
	MyTask->MoveDuration = FMath::Max(Duration, 0.001f);
	MyTask->AcceptanceRadius = CompletionRange;
	MyTask->RotInterpSpeed = RotationSpeed;
	MyTask->LerpCurve = MovementCurve;
	return MyTask;
}

void UNeonAbilityTask_RotateAndMoveTo::Activate()
{
	Super::Activate();
	ACharacter* Character = Cast<ACharacter>(GetAvatarActor());
	if (!Character)
	{
		OnInterrupted.Broadcast();
		EndTask();
		return;
	}

	UCharacterMovementComponent* CMC = Character->GetCharacterMovement();
	if (!CMC) return;
	
	// 使用 MoveToForce 可以在指定时间内将物体同步推向目标
	TSharedPtr<FRootMotionSource_MoveToForce> MoveToForce = MakeShared<FRootMotionSource_MoveToForce>();
	MoveToForce->InstanceName = "MoveAndRotateTask";
	MoveToForce->AccumulateMode = ERootMotionAccumulateMode::Override; // 覆盖现有移动
	MoveToForce->Priority = 1000;
	MoveToForce->StartLocation = Character->GetActorLocation();
	MoveToForce->TargetLocation = DestLocation;
	MoveToForce->Duration = MoveDuration;
	MoveToForce->PathOffsetCurve = LerpCurve; // 支持自定义移动曲线
	MoveToForce->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	MoveToForce->FinishVelocityParams.SetVelocity = FVector::ZeroVector;

	// 应用 RMS 及其网络预测句柄
	RootMotionSourceID = CMC->ApplyRootMotionSource(MoveToForce);
}

void UNeonAbilityTask_RotateAndMoveTo::TickTask(float DeltaTime)
{
	Super::TickTask(DeltaTime);
	AActor* Avatar = GetAvatarActor();
	if (!Avatar) return;

	ElapsedTime += DeltaTime;

	//处理转向
	if (RotMode != EMoveAndRotateMode::None)
	{
		FRotator TargetRot = Avatar->GetActorRotation();
        
		switch (RotMode)
		{
		case EMoveAndRotateMode::FaceMovement:
			TargetRot = (DestLocation - Avatar->GetActorLocation()).Rotation();
			break;
		case EMoveAndRotateMode::FaceTargetLocation:
			TargetRot = (DestLocation - Avatar->GetActorLocation()).Rotation();
			break;
		case EMoveAndRotateMode::FaceFixedRotation:
			TargetRot = DestRotation;
			break;
		default:
			TargetRot = DestRotation;
			break;
		}

		TargetRot.Pitch = 0.f; // 锁定 Z 轴，防止角色倾斜
		TargetRot.Roll = 0.f;

		FRotator NewRot = FMath::RInterpTo(Avatar->GetActorRotation(), TargetRot, DeltaTime, RotInterpSpeed);
		Avatar->SetActorRotation(NewRot);
	}

	//检查完成状态
	float DistSq = FVector::DistSquared(Avatar->GetActorLocation(), DestLocation);
	if (DistSq <= FMath::Square(AcceptanceRadius))
	{
		OnCompleted.Broadcast();
		EndTask();
		return;
	}

	//超时保护
	if (ElapsedTime >= MoveDuration + 0.1f) // 留 0.1s 缓冲
	{
		OnTimedOut.Broadcast();
		EndTask();
	}
}

void UNeonAbilityTask_RotateAndMoveTo::OnDestroy(bool bInOwnerFinished)
{
	// 任务结束时，必须移除 Root Motion Source，否则角色会一直被力牵引
	ACharacter* Character = Cast<ACharacter>(GetAvatarActor());
	if (Character && Character->GetCharacterMovement())
	{
		Character->GetCharacterMovement()->RemoveRootMotionSourceByID(RootMotionSourceID);
	}
	Super::OnDestroy(bInOwnerFinished);
}
