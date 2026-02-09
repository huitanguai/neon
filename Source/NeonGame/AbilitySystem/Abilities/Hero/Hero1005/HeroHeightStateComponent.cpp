// Fill out your copyright notice in the Description page of Project Settings.


#include "HeroHeightStateComponent.h"
#include "AbilitySystemComponent.h"
#include "KismetTraceUtils.h"
#include "SlowDescentDataAsset.h"
#include "AI/Spawn/Partol/PatrolParty/NeonAISpawnPatrolPartyActor.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "Engine/World.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Equipment/Projectile/NeonReplicatedProjectile.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"


UHeroHeightStateComponent::UHeroHeightStateComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	if (SlowDescentDataAsset)
	{
		SetComponentTickInterval(SlowDescentDataAsset.Get()->CustomTickInterval);
	}
}


void UHeroHeightStateComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner()->HasAuthority() && SlowDescentDataAsset.Get()->SlowDescentGameplayAbility)
	{
		if (UAbilitySystemComponent* OwerASC = Cast<ANeonCharacterBase>(GetOwner())->GetAbilitySystemComponent())
		{
			//授予 被动1
			OwerASC->GiveAbility(FGameplayAbilitySpec(SlowDescentDataAsset.Get()->SlowDescentGameplayAbility,1));
			//授予 被动2
			OwerASC->GiveAbility(FGameplayAbilitySpec(SlowDescentDataAsset.Get()->EmergencyDescentGameplayAbility,1));
		}
	}
}


void UHeroHeightStateComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                              FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (SlowDescentDataAsset)
	{
		if (GetWorld()->GetNetMode() != ENetMode::NM_DedicatedServer)
		{
			if (CompOwner)
			{
				// ... 获取 ASC ...
				UAbilitySystemComponent* ASC = Cast<ANeonCharacterBase>(GetOwner())->GetAbilitySystemComponent();
				const FGameplayTag SlowFallingTag = FGameplayTag::RequestGameplayTag(FName("Ability.Passive.Descent"));
				const FGameplayTag EmergencyFallingTag = FGameplayTag::RequestGameplayTag(FName("Ability.Passive.EmergencyDescentOwned"));
				
				float OwnerVelocity = CompOwner->GetMovementComponent()->Velocity.Z;//Cast<UCharacterMovementComponent>(CompOwner->GetMovementComponent())->Velocity.Z
				//UE_LOG(LogTemp,Warning,TEXT("%f"),OwnerVelocity);
				if (OwnerVelocity < 0.f)//判断角色是否在下降
				{
					//UE_LOG(LogTemp,Warning,TEXT("%f"),TraceHeroHeight());
					//PC赋值
					if (OwningPlayerController)
					{
						//下落状态下按空格
						bool bIsSpaceBarDownThisFrame = OwningPlayerController->IsInputKeyDown(EKeys::SpaceBar);
						if (bIsSpaceBarDownThisFrame)
						{
							if (bIsSpaceBarDownThisFrame && !bWasSpaceBarDownLastFrame)
							{
								//缓降的逻辑，可在此处激活GA
								SlowFallingSet();
							}
						} 
						// 更新上一帧的状态，为下一帧做准备
						bWasSpaceBarDownLastFrame = bIsSpaceBarDownThisFrame;
						//紧急缓降（被动2）
#pragma region EmergencyDescent
						
						if (!ASC->HasMatchingGameplayTag(SlowFallingTag) && !ASC->HasMatchingGameplayTag(EmergencyFallingTag))//判断 被动1\被动2 有没有正在激活中
						{
							//没有激活走被动2
							float TargetHeight = SlowDescentDataAsset.Get()->TraceHeght - SlowDescentDataAsset.Get()->NetDelay;
							if (TraceHeroHeight() <= TargetHeight)
							{
								if (CompOwner->GetMovementComponent()->Velocity.Z <= SlowDescentDataAsset.Get()->EmergenceDescentFallingVelocity)
								{
									//激活 被动2 GA
									ASC->TryActivateAbilityByClass(SlowDescentDataAsset.Get()->EmergencyDescentGameplayAbility);
								}
							}
						}
						if (SlowDescentDataAsset.Get() && SlowDescentDataAsset.Get()->EmergencyDescentGameplayAbility)
						{
							if (ASC->HasMatchingGameplayTag(EmergencyFallingTag))
							{
								
								if (TraceHeroHeight() <= 100.f)//角色胶囊体95
								{
									// 有标签 -> 取消能力
									FGameplayTagContainer CancelTags;
									CancelTags.AddTag(EmergencyFallingTag);
									CancelTags.AddTag(FGameplayTag::RequestGameplayTag(FName("Ability.Passive.EmergencyDescent")));
									ASC->CancelAbilities(&CancelTags);
								}
							}
						}
#pragma endregion
						if (SlowDescentDataAsset.Get() && SlowDescentDataAsset.Get()->SlowDescentGameplayAbility)
						{
							if (ASC->HasMatchingGameplayTag(SlowFallingTag))
							{
								//UE_LOG(LogTemp,Warning,TEXT("%f"),TraceHeroHeight());
								if (TraceHeroHeight() <= 100.f)
								{
									// 有标签 -> 取消能力
									FGameplayTagContainer CancelTags;
									CancelTags.AddTag(SlowFallingTag);
									ASC->CancelAbilities(&CancelTags);
								} 
							}
						}
					}
					else
					{
						OwningPlayerController = Cast<APlayerController>(CompOwner->GetController());
					}
				}
				else//没有下降
				{
				}
			}
			else
			{
				CompOwner = Cast<ACharacter>(GetOwner());
			}
		}
	}
}

float UHeroHeightStateComponent::TraceHeroHeight()
{
	AActor* Owner = GetOwner();
	if (!Owner) return 0.f;

	// 1. 永远向下探测，不受角色旋转影响
	FVector StartLocation = Owner->GetActorLocation();
	FVector TraceDirection = FVector::DownVector; // 强制向下
	FVector EndLocation = StartLocation + (TraceDirection * 10000.f);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Owner);
	// 如果英雄有多个子 Actor（如武器），也需要忽略
	// Params.AddIgnoredActors(ChildrenArray); 

	FCollisionShape HitShape;
	HitShape.SetCapsule(20.f, 40.f);

	TArray<FHitResult> AllHitResults;
	// 考虑使用 ECC_WorldStatic 或自定义频道，避免撞到 Projectile 或 Trigger
	bool bHitSomething = GetWorld()->SweepMultiByChannel(
		AllHitResults,
		StartLocation,
		EndLocation,
		FQuat::Identity,
		ECC_Visibility, 
		HitShape,
		Params
	);

	FHitResult BestHit;
	bool bValidHitFound = false;

	if (bHitSomething)
	{
		for (const FHitResult& IterHit : AllHitResults)
		{
			// 排除自身、Projectile 以及 初始重叠(bStartPenetrating)
			if (IterHit.GetActor() && 
				!Cast<ANeonProjectileBase>(IterHit.GetActor()) && 
				!IterHit.bStartPenetrating) 
			{
				BestHit = IterHit;
				bValidHitFound = true;
				break; // 找到第一个最近的合法地面
			}
		}
	}

	if (bValidHitFound)
	{
		// 计算到 ImpactPoint 的距离。注意：ImpactPoint 是碰撞发生的表面点
		float Distance = FMath::Abs(StartLocation.Z - BestHit.ImpactPoint.Z);
        
		// 调试绘图
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (SlowDescentDataAsset && SlowDescentDataAsset->bIsDrawCollision)
		{
			DrawDebugCapsule(GetWorld(), BestHit.Location, 40.f, 20.f, FQuat::Identity, FColor::Green, false, 0.1f);
			DrawDebugLine(GetWorld(), StartLocation, BestHit.ImpactPoint, FColor::Red, false, 0.1f);
		}
#endif
		return Distance;
	}

	// 如果没打到地面，建议返回一个极大值（代表在无限高处）而不是 0
	// 0 会让逻辑误以为已经着地了
	return MAX_FLT; 
}
	

void UHeroHeightStateComponent::SlowFallingSet()
{
	check(SlowDescentDataAsset.Get());
	check(SlowDescentDataAsset.Get()->SlowDescentGameplayAbility);
	if (SlowDescentDataAsset.Get() && SlowDescentDataAsset.Get()->SlowDescentGameplayAbility)
	{
		UAbilitySystemComponent* ASC = Cast<ANeonCharacterBase>(GetOwner())->GetAbilitySystemComponent();
		// ... 获取 ASC ...
		const FGameplayTag SlowFallingTag = FGameplayTag::RequestGameplayTag(FName("Ability.Passive.Descent"));
 		if (ASC->HasMatchingGameplayTag(SlowFallingTag))
		{
			// 有标签 -> 取消能力
			// FGameplayTagContainer CancelTags;
			// CancelTags.AddTag(SlowFallingTag);
 			//ASC->CancelAbilities(&CancelTags);
		}
		else
		{
			if (TraceHeroHeight() >= SlowDescentDataAsset.Get()->SlowDescentTraceHeght)
			{
				// 没标签 -> 激活能力
	 			ASC->TryActivateAbilityByClass(SlowDescentDataAsset.Get()->SlowDescentGameplayAbility);
			}
				
		}
	}
}


void UHeroHeightStateComponent::Server_RequestHeightValidation_Implementation()
{
	if (SlowDescentDataAsset)
	{
		float Server_TraceHeight = TraceHeroHeight();
		if (Server_TraceHeight <= SlowDescentDataAsset.Get()->TraceHeght)
		{
			
		}
		else
		{
			UE_LOG(LogTemp,Warning,TEXT("角色离地间隙校验失败！TraceHeroHeight() : %f / %f"),TraceHeroHeight(),SlowDescentDataAsset.Get()->TraceHeght);
		}
	}
}

