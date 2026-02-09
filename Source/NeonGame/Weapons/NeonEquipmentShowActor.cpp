// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonEquipmentShowActor.h"

#include "DrawDebugHelpers.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Net/UnrealNetwork.h"
#include "Character/LyraCharacter.h"
#include "Equipment/LyraEquipmentInstance.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "Tools/NeonLogSetting.h"

ANeonEquipmentShowActor::ANeonEquipmentShowActor()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	ShowSkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>("ShowSkeletalMesh");
	RootComponent = ShowSkeletalMesh;

	Widget3D = CreateDefaultSubobject<UWidgetComponent>(TEXT("Widget3D"));
	Widget3D->SetupAttachment(RootComponent);
	Widget3D->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Widget3D->SetGenerateOverlapEvents(false);
	
	ShowSkeletalMesh->SetGenerateOverlapEvents(false);
	ShowSkeletalMesh->bUpdateOverlapsOnAnimationFinalize = false;
}

void ANeonEquipmentShowActor::SetEquipmentInstance(ULyraEquipmentInstance* EquipmentInstance)
{
	OwnEquipmentInstance = EquipmentInstance;
}

void ANeonEquipmentShowActor::PlayAnimation_Implementation(UAnimMontage* MontageToPlay, float InPlayRate,
                                                           EMontagePlayReturnType ReturnValueType,
                                                           float InTimeToStartMontageAt, bool bStopAllMontages)
{
	if (!IsValid(ShowSkeletalMesh)) return;
	if (!IsValid(MontageToPlay)) return;

	const bool bHasValidAnimClass = ShowSkeletalMesh->GetAnimationMode() == EAnimationMode::AnimationBlueprint 
								  && ShowSkeletalMesh->GetAnimClass() != nullptr;

	if (bHasValidAnimClass)
	{
		// 使用AnimInstance播放
		if (UAnimInstance* AnimInstance = ShowSkeletalMesh->GetAnimInstance())
		{
			AnimInstance->Montage_Play(MontageToPlay, InPlayRate, ReturnValueType, InTimeToStartMontageAt, bStopAllMontages);
		}
	}
	else
	{
		// 没有AnimClass时使用SingleNode方式播放
		ShowSkeletalMesh->SetPlayRate(InPlayRate);
		ShowSkeletalMesh->PlayAnimation(MontageToPlay, InPlayRate == -1.f);
	}
}

void ANeonEquipmentShowActor::StopAnimation_Implementation(float InBlendOutTime,UAnimMontage* MontageToPlay)
{
	if (!IsValid(ShowSkeletalMesh)) return;
	if (!IsValid(MontageToPlay)) return;

	const bool bHasValidAnimClass = ShowSkeletalMesh->GetAnimationMode() == EAnimationMode::AnimationBlueprint 
								  && ShowSkeletalMesh->GetAnimClass() != nullptr;

	if (bHasValidAnimClass)
	{
		// 使用AnimInstance停止
		if (UAnimInstance* AnimInstance = ShowSkeletalMesh->GetAnimInstance())
		{
			AnimInstance->Montage_Stop(InBlendOutTime, MontageToPlay);
		}
	}
	else
	{
		// 没有AnimClass时使用SingleNode方式停止
		ShowSkeletalMesh->Stop();
	}
}

void ANeonEquipmentShowActor::StopAllAnimation_Implementation(float InBlendOutTime)
{
	StopAllAnimationInner(InBlendOutTime);
}

void ANeonEquipmentShowActor::StopAllAnimationInner(float InBlendOutTime)
{
	if (!IsValid(ShowSkeletalMesh)) return;

	const bool bHasValidAnimClass = ShowSkeletalMesh->GetAnimationMode() == EAnimationMode::AnimationBlueprint 
								   && ShowSkeletalMesh->GetAnimClass() != nullptr;

	if (bHasValidAnimClass)
	{
		// 使用AnimInstance停止所有Montage
		if (UAnimInstance* AnimInstance = ShowSkeletalMesh->GetAnimInstance())
		{
			AnimInstance -> StopAllMontages(InBlendOutTime);
		}
	}
	else
	{
		// 没有AnimClass时使用SingleNode方式停止
		ShowSkeletalMesh->Stop();
		ShowSkeletalMesh->SetAnimation(nullptr); // 解除当前动画
		ShowSkeletalMesh->RefreshBoneTransforms(); // 刷新骨骼变换，回到默认状态
	}
}

void ANeonEquipmentShowActor::AttachToCharacter(USceneComponent* Parent,
                                                const FAttachmentTransformRules& AttachmentRules, FName SocketName)
{
	//如果比onrep attach先触发 也视为attach初始化完成
	if (!bInitialAttach)
	{
		bInitialAttach = true;
		NEON_UE_LOG(GetOwner(),LogNeonEquipment, Log, TEXT("AttachToCharacter First InitialAttach"));
		if (Parent && Parent -> GetOwner())
		{
			NEON_UE_LOG(GetOwner(),LogNeonEquipment, Log, TEXT("AttachToCharacter First InitialAttach Character %s ShowActor %s"),
				*Parent->GetOwner()->GetName(), *GetName());
		}
	}
	
	AttachToComponent(Parent,AttachmentRules,SocketName);
}

ULyraEquipmentInstance* ANeonEquipmentShowActor::GetOwnEquipmentInstance()
{
	return OwnEquipmentInstance;
}

void ANeonEquipmentShowActor::AttachToCharacter(USceneComponent* InParent, const FAttachmentTransformRules& DeltaTime,
	FName InSocketName, const FTransform& FinalRelativeTransform, float InDuration)
{
	if (!InParent) return;

	// 1. 记录挂载前的世界变换 (World Transform)
	FTransform WorldTransformBefore = GetActorTransform();

	// 2. 执行原有的物理挂载逻辑
	// 强制使用 SnapToTarget 规则，因为我们需要立即建立父子关系
	AttachToComponent(InParent, FAttachmentTransformRules::SnapToTargetIncludingScale, InSocketName);

	// 3. 计算起始相对变换 (Start Relative Transform)
	// 计算挂载前的位置在“新父物体坐标系”下对应的相对坐标
	FTransform ParentWorldTransform = InParent->GetSocketTransform(InSocketName);
	StartRelativeTransform = WorldTransformBefore.GetRelativeTransform(ParentWorldTransform);

	// 4. 设置目标相对变换 (即你最终希望它待着的位置)
	TargetRelativeTransform = FinalRelativeTransform;

	// 5. 初始化插值状态
	if (InDuration > 0.0f)
	{
		CurrentLerpTime = 0.0f;
		TotalLerpDuration = InDuration;
		bIsLerpingAttachment = true;

		// 立即把位置设回起始点，防止“闪现”到终点
		SetActorRelativeTransform(StartRelativeTransform);
        
		// 确保 Actor 的 Tick 是开启的
		PrimaryActorTick.bCanEverTick = true;
		SetActorTickEnabled(true);
	}
	else
	{
		// 如果 Duration 是 0，直接设为终点
		SetActorRelativeTransform(TargetRelativeTransform);
	}
}

void ANeonEquipmentShowActor::BeginPlay()
{
	Super::BeginPlay();
}

void ANeonEquipmentShowActor::OnRep_AttachmentReplication()
{
	//只挂载第一次的初始化，后续主端,模拟端的挂载都依靠切枪动画表演自行处理
	if (bInitialAttach)
	{
		return;
	}

	Super::OnRep_AttachmentReplication();

	if (ALyraCharacter* Character = Cast<ALyraCharacter>(AttachmentReplication.AttachParent))
	{
		NEON_UE_LOG(GetOwner(),LogNeonEquipment, Log, TEXT("OnRep First InitialAttach Character %s ShowActor %s"), *Character->GetName(), *GetName());
		bInitialAttach = true;
	}
}

void ANeonEquipmentShowActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsLerpingAttachment)
	{
		CurrentLerpTime += DeltaTime;
		float Alpha = FMath::Clamp(CurrentLerpTime / TotalLerpDuration, 0.0f, 1.0f);

		// 使用平滑插值函数
		float SmoothAlpha = FMath::InterpEaseOut(0.0f, 1.0f, Alpha, 2.0f);

		// 计算当前的相对变换
		FTransform CurrentRelativeTransform;
		CurrentRelativeTransform.Blend(StartRelativeTransform, TargetRelativeTransform, SmoothAlpha);

		// 更新相对变换
		SetActorRelativeTransform(CurrentRelativeTransform);

		// 插值结束
		if (Alpha >= 1.0f)
		{
			bIsLerpingAttachment = false;
			// 结束后可以关闭 Tick 以节省性能（如果该 Actor 不需要平时的 Tick）
			// SetActorTickEnabled(false);
		}
	}
}

USkeletalMeshComponent* ANeonEquipmentShowActor::GetShowSkeletalMesh()
{
	if (IsValid(ShowSkeletalMesh.Get()))
	{
		return ShowSkeletalMesh.Get();
	}

	USkeletalMeshComponent* FoundMesh = FindComponentByClass<USkeletalMeshComponent>();
	if (FoundMesh)
	{
		ShowSkeletalMesh = FoundMesh;
	}
	return FoundMesh;
}

bool ANeonEquipmentShowActor::GetInitialAttach()
{
	return bInitialAttach;
}

bool ANeonEquipmentShowActor::GetInitialVisible()
{
	return bInitialVisible;
}

void ANeonEquipmentShowActor::SetInitialVisible(bool bVisible)
{
	bInitialVisible = bVisible;
}
