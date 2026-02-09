// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_Slash.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "KismetTraceUtils.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionMoveToForce.h"
#include "AbilitySystem/Abilities/Common/NeonAbilityNetworkHelperComponent.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageAndWaitWithNotify.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Character/LyraCharacter.h"
#include "Character/CharacterComponent/NeonInputBufferComponent.h"
#include "Destroyable/AIChargeActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Mixin/AbilitySystemComponentMixinLibrary.h"


UNeonGameplayAbility_Slash::UNeonGameplayAbility_Slash(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

bool UNeonGameplayAbility_Slash::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	// 1. 父类基础检查
	if (Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return true;
	}
	// 2. 如果被阻挡，检查是否是因为我们定义的阻挡标签
	if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid() && ActorInfo->AvatarActor.IsValid())
	{
		if (ActorInfo->AbilitySystemComponent->HasAnyMatchingGameplayTags(BufferingBlockedTags))
		{
			if (UNeonInputBufferComponent* NIBComp = ActorInfo->AvatarActor->FindComponentByClass<UNeonInputBufferComponent>())
			{
				// 【关键调用】把当前 Handle 传给角色去缓存，不需要优先级参数了
				NIBComp->BufferAbilityInput(Handle);
				UE_LOG(LogTemp, Verbose, TEXT("Overwriting Input Buffer with ability: %s"), *GetName());
			}
		}
	}
	// 3. 返回 false，因为当前无法立即激活
	return false;
}

void UNeonGameplayAbility_Slash::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                 const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                 const FGameplayEventData* TriggerEventData)
{

	
	UAbilitySystemComponent* MyAbilityComponent = CurrentActorInfo->AbilitySystemComponent.Get();
	check(MyAbilityComponent);

	if (HasAuthority(&ActivationInfo))
	{
		
		// 借助技能网络通信组件, 将HitResult发送到DS
		if (UNeonAbilityNetworkHelperComponent* NetworkHelperComp = UNeonAbilityNetworkHelperComponent::FindNetworkHelperComponent(GetAvatarActorFromActorInfo()))
		{
			
			NetworkHelperComp->RegisterEventCallback(GetAssetTags().First()).AddUniqueDynamic(this, &ThisClass::OnAbilityNetWorkCompCallBack);
		}
	}
	

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	//TraceTargetPoint();

	
}

void UNeonGameplayAbility_Slash::InputPressed(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
	Super::InputPressed(Handle, ActorInfo, ActivationInfo);

	//CancelAbility(Handle,ActorInfo,ActivationInfo,true);
}

void UNeonGameplayAbility_Slash::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

UAbilityTask_ApplyRootMotionMoveToForce* UNeonGameplayAbility_Slash::ApplyRootMotionMoveToForce_AS(
	UGameplayAbility* OwningAbility, FName TaskInstanceName, FVector TargetLocation, float Duration,
	bool bSetNewMovementMode, EMovementMode MovementMode, bool bRestrictSpeedToExpected, UCurveVector* PathOffsetCurve,
	ERootMotionFinishVelocityMode VelocityOnFinishMode, FVector SetVelocityOnFinish, float ClampVelocityOnFinish)
{

	return UAbilityTask_ApplyRootMotionMoveToForce::ApplyRootMotionMoveToForce(
		OwningAbility,TaskInstanceName,TargetLocation,Duration,bSetNewMovementMode,
		MovementMode,bRestrictSpeedToExpected,PathOffsetCurve,VelocityOnFinishMode,
		SetVelocityOnFinish,ClampVelocityOnFinish);
}

TArray<ACharacter*> UNeonGameplayAbility_Slash::SpawnDamageTraceCollision(const FVector& Start, const float& Radius,
	bool bIsDrawCollision)
{

	TArray<AActor*> DamagedCharacters;
	
	FCollisionObjectQueryParams ObjectParams(FCollisionObjectQueryParams::DefaultObjectQueryParam);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	
	
	FCollisionShape CollisionShape;
	CollisionShape.SetSphere(Radius);
	
	FCollisionQueryParams Params(FName(TEXT("Sweep")),true);
	Params.AddIgnoredActor(GetOwningActorFromActorInfo());
	
	
	TArray<TEnumAsByte<EObjectTypeQuery> >  ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

	
	UKismetSystemLibrary::SphereOverlapActors(GetWorld(),Start,Radius,ObjectTypes,ACharacter::StaticClass(),TArray<AActor*>(),DamagedCharacters);

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (bIsDrawCollision)
	{
		TArray<FHitResult> HitResult;
		DrawDebugSphereTraceMulti(GetWorld(),Start,Start+FVector(0.f,0.f,1.f),Radius,EDrawDebugTrace::ForDuration,false,HitResult,FLinearColor::Yellow,FLinearColor::Red,5.f);
	}
#endif
	
	TArray<ACharacter*> FinalDamagedCharacters;
	
	for (auto& OutHit : DamagedCharacters)
	{
		if (Cast<ALyraCharacter>(OutHit))
		{
			continue;
		}
		FinalDamagedCharacters.AddUnique(Cast<ACharacter>(OutHit));
	}
	
	return FinalDamagedCharacters;
	

	
}

UNeonAbilityTask_PlayMontageAndWaitWithNotify* UNeonGameplayAbility_Slash::CreatePlayMontageAndWaitWithNotify_AS(
	UGameplayAbility* OwningAbility, FName TaskInstanceName, UAnimMontage* MontageToPlay, float Rate,
	FName StartSection, bool bStopWhenAbilityEnds, float AnimRootMotionTranslationScale, float StartTimeSeconds,
	bool bAllowInterruptAfterBlendOut)
{

	UNeonAbilityTask_PlayMontageAndWaitWithNotify* NotifyTask = UNeonAbilityTask_PlayMontageAndWaitWithNotify::CreatePlayMontageAndWaitProxy(
			OwningAbility,TaskInstanceName,MontageToPlay,Rate,StartSection,bStopWhenAbilityEnds,
			AnimRootMotionTranslationScale,StartTimeSeconds,bAllowInterruptAfterBlendOut);
	
	if (NotifyTask)
	{
		//Notify->Activate();
		return NotifyTask;
	}

	return nullptr;

	

	
}

void UNeonGameplayAbility_Slash::RemoveGameplayTag(const FGameplayTag& Tag)
{
	if (GetOwningActorFromActorInfo())
	{
		FGameplayTagContainer MyTagContainer;
		MyTagContainer.AddTag(Tag);
		UAbilitySystemBlueprintLibrary::RemoveLooseGameplayTags(GetOwningActorFromActorInfo(),MyTagContainer);
	}
	
	
	
}


