// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Navigation/NeonNavLinkProxyBase.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Data/NeonAIDifficultyConfigDataTable.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"

ANeonNavLinkProxyBase::ANeonNavLinkProxyBase(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	OnSmartLinkReached.AddDynamic(this, &ANeonNavLinkProxyBase::OnReceiveSmartLinkReached);
}

void ANeonNavLinkProxyBase::BeginPlay()
{
	Super::BeginPlay();
}

void ANeonNavLinkProxyBase::OnReceiveSmartLinkReached(AActor* MovingActor, const FVector& DestinationPoint)
{
	if (MovingActor)
	{
		const FVector& ActorLocation = MovingActor->GetActorLocation();
		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(MovingActor))
		{
	// 逻辑分支
		if (bUseLegacyConfig)
		{
			// ================= 现有的旧版逻辑 =================
			FVector OutVelocity = FVector::ZeroVector;
			OutVelocity.X = (DestinationPoint.X - ActorLocation.X) / JumpDuration;
			OutVelocity.Y = (DestinationPoint.Y - ActorLocation.Y) / JumpDuration;
			OutVelocity.Z = (DestinationPoint.Z - (ActorLocation.Z - (((FMath::Pow(JumpDuration, 2)) * 0.5f) * Gravity))) / JumpDuration;
			AICharacter->LaunchCharacter(OutVelocity, true, true);
			if (UAnimMontage* JumpMontage = AICharacter->GetSuitableJumpMontage())
			{
				float PlayRate = FMath::Clamp(JumpMontage->GetPlayLength() / (JumpDuration * MontageTimeExtensionFactor), 0.2f, 2.f);
				//AICharacter->PlayAnimMontage(JumpMontage, PlayRate);
				AICharacter->BroadcastPlayAnimMontage(false, JumpMontage, PlayRate, NAME_None, false);
				if (LinkWaitTime >= 0.1f && !TimerHandle_LockLink.IsValid())
				{
					SetSmartLinkEnabled(false);
					GetWorldTimerManager().SetTimer(TimerHandle_LockLink, this, &ANeonNavLinkProxyBase::ReleaseLink, LinkWaitTime, false);
				}
			}
		}
		else
		{
			// ================= 新的通用逻辑 =================
			
			// 1. 确定动画
			UAnimMontage* MontageToPlay = NewConfig.LinkAnimMontage.LoadSynchronous();
			
			// TODO: 根据 NewConfig.LinkTag 从 Character 调用接口获取动画
			// UAnimMontage* CharacterMontage = AICharacter->GetLinkAnimFromCharacter(NewConfig.LinkTag);
			// if (CharacterMontage) MontageToPlay = CharacterMontage;

			// 2. 根据类型处理移动逻辑
			if (NewConfig.LinkType == ENeonNavLinkType::Jump)
			{
				float Duration = NewConfig.TraversalDuration > 0.f ? NewConfig.TraversalDuration : 1.0f;
				FVector OutVelocity = FVector::ZeroVector;
				OutVelocity.X = (DestinationPoint.X - ActorLocation.X) / Duration;
				OutVelocity.Y = (DestinationPoint.Y - ActorLocation.Y) / Duration;
				OutVelocity.Z = (DestinationPoint.Z - (ActorLocation.Z - (((FMath::Pow(Duration, 2)) * 0.5f) * NewConfig.Gravity))) / Duration;
				
				AICharacter->LaunchCharacter(OutVelocity, true, true);
				
				// 播放动画
				if (MontageToPlay)
				{
					// 对于跳跃，我们经常缩放播放速率以匹配持续时间。
					// 如果用户想要原始播放速率，他们可以手动设置 AnimPlayRateFactor 并让 TraversalDuration 匹配。
					// 但通常我们希望跳跃自动缩放。
					// 假设 AnimPlayRateFactor 是自动缩放基础上的乘数？
					// 或者是原始乘数？
					// 旧版逻辑进行自动缩放：(Length / Duration)。
					// 如果提供了 Montage，让我们保留 Jump 的自动缩放，并由 Factor 进行调制。
					
					float BasePlayRate = MontageToPlay->GetPlayLength() / Duration;
					float FinalPlayRate = BasePlayRate * NewConfig.AnimPlayRateFactor;
					AICharacter->BroadcastPlayAnimMontage(false, MontageToPlay, FinalPlayRate, NAME_None, false);
				}
			}
			else if (NewConfig.LinkType == ENeonNavLinkType::BasicMove)
			{
				const FVector MoveDirection = (DestinationPoint - ActorLocation).GetSafeNormal();
				// 其实做不做这部操作都可，寻路组件每帧还是会控制移动方向
				if (UNeonCharacterMovementComponentBase* MovementComp = Cast<UNeonCharacterMovementComponentBase>(AICharacter->GetCharacterMovement()))
				{
					MovementComp->RequestRootMotionMove(MoveDirection);
				}
			}
			else if (NewConfig.LinkType == ENeonNavLinkType::GeneralAnimation)
			{
				// 通用动画链接
				// 仅播放动画（Root Motion 或通过其他方式驱动）或简单移动？
				// 目前仅播放动画。
				
				if (MontageToPlay)
				{
					AICharacter->BroadcastPlayAnimMontage(false, MontageToPlay, NewConfig.AnimPlayRateFactor, NAME_None, false);
				}
				
				// 如果没有 root motion，角色可能不会移动到目标！
				// 如果 Montage 不是 root motion，我们可能需要在这里进行简单的插值或“MoveTo”逻辑。
				// 但 GeneralAnimation 的典型用例要么是 RootMotion 穿越（翻越），要么只是视觉效果？
				// 如果目标很远，我们应该保护位置。
				// 对于此次重构，我们假设 Animation 处理它，或者 AI 通过其他系统移动。
			}

			// 3. 处理冷却/锁定
			if (NewConfig.LinkCooldown >= 0.1f && !TimerHandle_LockLink.IsValid())
			{
				SetSmartLinkEnabled(false);
				GetWorldTimerManager().SetTimer(TimerHandle_LockLink, this, &ANeonNavLinkProxyBase::ReleaseLink, NewConfig.LinkCooldown, false);
			}
		}
		}
		// 简单透传给 C++ 接口
// 		UGameplayStatics::FSuggestProjectileVelocityParameters ProjectileParams = UGameplayStatics::FSuggestProjectileVelocityParameters(GetWorld(), ActorLocation, DestinationPoint, LaunchSpeed);
// 		ProjectileParams.bFavorHighArc = bFavorHighArc;
// 		ProjectileParams.CollisionRadius = CollisionRadius;
// 		ProjectileParams.OverrideGravityZ = OverrideGravityZ;
// 		//ProjectileParams.TraceOption = TraceOption;
// 		ProjectileParams.bDrawDebug = bDrawDebug;
// 		ProjectileParams.bAcceptClosestOnNoSolutions = bAcceptClosestOnNoSolutions;

// 		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(MovingActor))
// 		{// 处理AI跳跃
// 			FVector OutVelocity = FVector::ZeroVector;
// 			if (UGameplayStatics::SuggestProjectileVelocity(ProjectileParams, OutVelocity))
// 			{
// 				AICharacter->LaunchCharacter(OutVelocity, true, true);
// 				if (UAnimMontage* JumpMontage = JumpMontageAsset.LoadSynchronous())
// 				{
// 					float JumpTime = FVector::Dist2D(ActorLocation, DestinationPoint) / OutVelocity.Size2D();
// 					float PlayRate = FMath::Clamp(JumpMontage->GetPlayLength() / (JumpTime * MontageTimeExtensionFactor), 0.2f, 2.f);
// 					AICharacter->PlayAnimMontage(JumpMontage, PlayRate);
// 				}
// 			}
// 		}
	}
}

void ANeonNavLinkProxyBase::ReleaseLink()
{
	SetSmartLinkEnabled(true);
	GetWorldTimerManager().ClearTimer(TimerHandle_LockLink);
	TimerHandle_LockLink.Invalidate();
}

void ANeonNavLinkProxyBase::SetPointLinks(TArray<FNavigationLink>& Links)
{
	PointLinks = Links;
	//FNavigationSystem::UpdateActorData(*this);
}

UNavLinkCustomComponent* ANeonNavLinkProxyBase::K2_GetSmartLinkComp() const
{
	return GetSmartLinkComp();
}

void ANeonNavLinkProxyBase::K2_SetSmartLinkRelevant(bool bEnabled)
{
	bSmartLinkIsRelevant = bEnabled;
}
