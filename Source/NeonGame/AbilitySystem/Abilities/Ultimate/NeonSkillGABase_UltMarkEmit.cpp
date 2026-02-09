// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonSkillGABase_UltMarkEmit.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "DataRegistrySubsystem.h"
#include "NeonBeaconData.h"
#include "NeonBeaconManagerConfig.h"
#include "NeonSkillWarningSign.h"
#include "Abilities/GameplayAbilityTargetActor.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerState.h"
#include "SkillBar/NeonSkillBarComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"
#include "UltimateTrain/NeonTrainBase.h"

UNeonSkillGABase_UltMarkEmit::UNeonSkillGABase_UltMarkEmit(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SkillType = ENeonHeroSkillType::HST_Ultimate;
	SkillCD = 1.0f;
}

void UNeonSkillGABase_UltMarkEmit::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	if (!ensure(TargetActorClass != nullptr))
	{
		NEON_UE_LOG(this, LogNeonAbilitySystem, Error, TEXT("TargetActorClass is nullptr in %hs"), __FUNCTION__);
	}

	BeaconConfig = *UDataRegistrySubsystem::Get()->GetCachedItem<FBeaconConfig>(RegistryId);
	Super::OnGiveAbility(ActorInfo, Spec);
}

bool UNeonSkillGABase_UltMarkEmit::CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (UNeonSkillBarComponent* SkillBarComp = UNeonSkillBarComponent::FindSkillBarComp(GetControllerFromActorInfo()))
	{
		// 当战略大招次数消耗殆尽后, 该技能无法再触发
		return SkillBarComp->HasUltCharges();
	}
	
	return Super::CheckCost(Handle, ActorInfo, OptionalRelevantTags);
}

void UNeonSkillGABase_UltMarkEmit::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	MaxTargetCount = BeaconConfig.TriggerCount;
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonSkillGABase_UltMarkEmit::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	ResetExecutionState();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonSkillGABase_UltMarkEmit::ResetExecutionState()
{
	TargetPoints.Empty();
	WaitTargetDataTask = nullptr;
	PlayMontageTask = nullptr;
	MontageEmitTimerHandle.Invalidate();
}

void UNeonSkillGABase_UltMarkEmit::OnMarkTargetDataValid(const FGameplayAbilityTargetDataHandle& Data)
{
	FHitResult HitResult = UAbilitySystemBlueprintLibrary::GetHitResultFromTargetData(Data, 0);
	if (!HitResult.bBlockingHit)
	{
		NEON_UE_LOG(this, LogNeonAbilitySystem, Error, TEXT("Mark Target Data is invalid in %hs"), __FUNCTION__);
		CancelAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true);
		return;
	}

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (bDrawDebug)
	{
		DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, 30.0f, 12, FColor::Green, false, 2.0f);
	}
#endif
	
	TargetPoints.Add(HitResult.ImpactPoint);
	if (IsLocallyControlled())
	{
		SendMarkerEvent(GetLyraCharacterFromActorInfo(), HitResult.ImpactPoint, BeaconMgrConfig.Get()->MarkerEventTag);
	}
	
	PlayMarkMontage();
}

void UNeonSkillGABase_UltMarkEmit::OnMarkTargetDataCompleted(const FGameplayAbilityTargetDataHandle& Data)
{
	FHitResult HitResult = UAbilitySystemBlueprintLibrary::GetHitResultFromTargetData(Data, 0);
	if (!HitResult.bBlockingHit)
	{
		NEON_UE_LOG(this, LogNeonAbilitySystem, Error, TEXT("Mark Target Data is invalid in %hs"), __FUNCTION__);
		CancelAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true);
		return;
	}
	
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (bDrawDebug)
	{
		DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, 30.0f, 12, FColor::Green, false, 2.0f);
	}
#endif
	
	TargetPoints.Add(HitResult.ImpactPoint);
	if (IsLocallyControlled())
	{
		SendMarkerEvent(GetLyraCharacterFromActorInfo(), HitResult.ImpactPoint, BeaconMgrConfig.Get()->MarkerEventTag);
	}
	
	// 服务器生成警告提示区域, 它会同步到所有客户端
	if (HasAuthority(&CurrentActivationInfo) && BeaconConfig.bShowWarningSign)
	{
		SpawnWarningSign();
	}
	
	// 客户端和服务器都发送发射事件
	SendEmitEvent();
	// 播放发射动画
	PlayEmitMontage();
}

void UNeonSkillGABase_UltMarkEmit::SendMarkerEvent(APawn* Character, const FVector& InMarkerPoint, const FGameplayTag& MarkerEventTag)
{
	if (UGameplayMessageSubsystem::HasInstance(this))
	{
		FNeonSkillMarkerEventData MarkerEventData;
		MarkerEventData.PayloadType = BeaconConfig.PayloadType;
		MarkerEventData.Instigator = Character;
		MarkerEventData.MarkerPoint = InMarkerPoint;
		UGameplayMessageSubsystem::Get(this).BroadcastMessage(MarkerEventTag, MarkerEventData);
	}
}

void UNeonSkillGABase_UltMarkEmit::PlayMarkMontage()
{
	PlayMontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this,
		NAME_None,
		MarkAnimMontage
	);
	
	PlayMontageTask->ReadyForActivation();
}

void UNeonSkillGABase_UltMarkEmit::PlayEmitMontage()
{
	PlayMontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this,
		NAME_None,
		EmitAnimMontage
	);
	
	PlayMontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnSkillEmitMontageCompleted);
	PlayMontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnSkillEmitMontageCompleted);
	PlayMontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnSkillEmitMontageCompleted);
	PlayMontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnSkillEmitMontageCompleted);
	PlayMontageTask->ReadyForActivation();
	
	// 保底结束GA
	GetWorld()->GetTimerManager().SetTimer(MontageEmitTimerHandle, this, &UNeonSkillGABase_UltMarkEmit::OnSkillEmitMontageCompleted, EmitAnimMontage->GetPlayLength(), false);
}

void UNeonSkillGABase_UltMarkEmit::OnSkillEmitMontageCompleted()
{
	if (IsLocallyControlled())
	{
		GetWorld()->GetTimerManager().ClearTimer(MontageEmitTimerHandle);
		// 只需要在主控客户端收枪, 会发送ServerRPC来处理服务端的收枪逻辑
		PopEquipmentAfterEmit();
		// 在客户端结束技能, 服务器会同步结束
		EndAbility(GetCurrentAbilitySpecHandle(), CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

void UNeonSkillGABase_UltMarkEmit::SpawnWarningSign()
{
	FVector SpawnLocation = UNeonBlueprintFunctionLibrary::CalculateCentroid(TargetPoints);
	if (UWorld* World = GEngine->GetWorldFromContextObject(this, EGetWorldErrorMode::LogAndReturnNull))
	{
		FActorSpawnParameters SpawnParameters;
		AActor* Inst = World->SpawnActor<AActor>(BeaconMgrConfig->WarningSignClass, SpawnLocation, FRotator::ZeroRotator, SpawnParameters);
		if (ANeonSkillWarningSign* WarningSignActor = Cast<ANeonSkillWarningSign>(Inst))
		{
			WarningSignActor->SetOwner(GetAvatarActorFromActorInfo());
			WarningSignActor->InitSignInfo(BeaconConfig, TargetPoints.Last());
		}
	}
}

void UNeonSkillGABase_UltMarkEmit::SendEmitEvent()
{
	// 触发后续发射逻辑
	if (!UGameplayMessageSubsystem::HasInstance(this)) return;

	if (ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo())
	{
		int64 PlayerUID = 0;
		if (LyraCharacter->GetLyraPlayerState())
		{
			PlayerUID = LyraCharacter->GetLyraPlayerState()->GetPlayerUID();
		}

		FDataRegistryId UltimateSkillID = BeaconConfig.UltimateSkillID;
		if (UltimateSkillID.IsValid())
		{
			if (ANeonTrainBase* TrainBase = UNeonBlueprintFunctionLibrary::GetTrainActor(this))
			{
				TrainBase->ConfirmLaunchActive(PlayerUID, BeaconConfig.UltimateSkillID, TargetPoints);
			}
		}
	}
}