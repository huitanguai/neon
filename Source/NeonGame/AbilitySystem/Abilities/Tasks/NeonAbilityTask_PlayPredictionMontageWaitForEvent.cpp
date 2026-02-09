
#include "NeonAbilityTask_PlayPredictionMontageWaitForEvent.h"
#include "NeonFrameworkLog.h"

#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "RootMotion/VMM_Types.h"
#include "AbilitySystemGlobals.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/Character.h"
#include "Character/LyraCharacter.h"
#include "Runtime/Launch/Resources/Version.h"
#include "Abilities/GameplayAbilityTypes.h"

int UNeonAbilityTask_PlayPredictionMontageWaitForEvent::GenetateInstanceID = 0;

UNeonAbilityTask_PlayPredictionMontageWaitForEvent::UNeonAbilityTask_PlayPredictionMontageWaitForEvent(const FObjectInitializer& ObjectInitializer)
{
    
}

UNeonAbilityTask_PlayPredictionMontageWaitForEvent::~UNeonAbilityTask_PlayPredictionMontageWaitForEvent()
{
    
}


void UNeonAbilityTask_PlayPredictionMontageWaitForEvent::Activate()
{
    if (!Ability)
    {
        return;
    }

    ULyraAbilitySystemComponent* LyraAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(AbilitySystemComponent);
    if (nullptr == LyraAbilitySystemComponent)
    {
        UE_LOG(LogNeonFramework, Log, TEXT("UNeonAbilityTask_PlayPredictionMontageWaitForEvent called on invalid LyraAbilitySystemComponent"));
        return;
    }

    if (!LyraAbilitySystemComponent->AbilityActorInfo.IsValid())
    {
        return;
    }

    ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetAvatarActor());
    if (!IsValid(LyraCharacter))
    {
        return;
    }
    
    bool bPlayedMontage = false;

    const FGameplayAbilityActorInfo* ActorInfo = Ability->GetCurrentActorInfo();
    UAnimInstance* AnimInstance = ActorInfo->GetAnimInstance();
    if (AnimInstance != nullptr)
    {
        float CurrentMontageSectionTimeLeft = LyraAbilitySystemComponent->GetCurrentMontageSectionTimeLeft();

        MontageInfo.LocalID = LyraAbilitySystemComponent->LocallyPredictionMontageInfo.LocalID + 1;

        /*
        MontageInfo.GaitGameplayTag = LyraCharacter->GetCurrentGaitGameplayTag();
        MontageInfo.RotationModeGameplayTag = LyraCharacter->GetCurrentRotationModeGameplayTag();
        MontageInfo.StanceGameplayTag = LyraCharacter->GetCurrentStanceGameplayTag();
        */

        UAnimMontage* AnimMontage = LyraAbilitySystemComponent->PlayPredictionMontage(MontageInfo);
        if (nullptr != AnimMontage)
        {
            // Playing a montage could potentially fire off a callback into game code which could kill this ability! Early out if we are  pending kill.
            if (ShouldBroadcastAbilityTaskDelegates() == false)
            {
                return;
            }

            CancelledHandle = Ability->OnGameplayAbilityCancelled.AddUObject(this, &UNeonAbilityTask_PlayPredictionMontageWaitForEvent::OnAbilityCancelled);

            BlendingOutDelegate.BindUObject(this, &UNeonAbilityTask_PlayPredictionMontageWaitForEvent::OnMontageBlendingOut);
            AnimInstance->Montage_SetBlendingOutDelegate(BlendingOutDelegate, MontageInfo.AnimMontage);

            MontageEndedDelegate.BindUObject(this, &UNeonAbilityTask_PlayPredictionMontageWaitForEvent::OnMontageEnded);
            AnimInstance->Montage_SetEndDelegate(MontageEndedDelegate, MontageInfo.AnimMontage);

            ACharacter* Character = Cast<ACharacter>(GetAvatarActor());
            if (Character && (Character->GetLocalRole() == ROLE_Authority ||
                                (Character->GetLocalRole() == ROLE_AutonomousProxy && Ability->GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::LocalPredicted)))
            {
                Character->SetAnimRootMotionTranslationScale(MontageInfo.AnimRootMotionTranslationScale);
            }

			// Each every montage instance
			for (FAnimMontageInstance* theMontageInstance : AnimInstance->MontageInstances)
			{
				// Check is equal desired montage
				if (theMontageInstance->Montage == MontageInfo.AnimMontage)
				{
					// return theMontageInstance;
                    theMontageInstance->SetEnableVirtualRootMotion(true);
				}
                else
                {
                    theMontageInstance->SetEnableVirtualRootMotion(false);
                }
			}
                
            bPlayedMontage = true;
        }
    }
    else
    {
        UE_LOG(LogNeonFramework, Log, TEXT("UNeonAbilityTask_PlayPredictionMontageWaitForEvent call to PlayMontage failed!"));
    }
    
    if (!bPlayedMontage)
    {
        if (ShouldBroadcastAbilityTaskDelegates())
        {
            UE_LOG(LogNeonFramework, Log, TEXT("UNeonAbilityTask_PlayPredictionMontageWaitForEvent::Activate 8"));
            
            OnCancelled.Broadcast(EventTags, FGameplayEventData());
        }
    }

    SetWaitingOnAvatar();
}

void UNeonAbilityTask_PlayPredictionMontageWaitForEvent::ExternalCancel()
{
	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(AbilitySystemComponent);
    if (nullptr == LyraAbilitySystemComponent)
    {
        return;
    }

    if (StopPlayingMontage())
    {
        // Let the BP handle the interrupt as well
        if (ShouldBroadcastAbilityTaskDelegates())
        {
            OnCancelled.Broadcast(EventTags, FGameplayEventData());
        }
    }
    Super::ExternalCancel();
}

FString UNeonAbilityTask_PlayPredictionMontageWaitForEvent::GetDebugString() const
{
	const UAnimMontage* PlayingMontage = nullptr;
    if (Ability)
    {
        const FGameplayAbilityActorInfo* ActorInfo = Ability->GetCurrentActorInfo();
        const UAnimInstance* AnimInstance = ActorInfo->GetAnimInstance();

        if (AnimInstance != nullptr)
        {
            PlayingMontage = AnimInstance->Montage_IsActive(MontageInfo.AnimMontage) ? MontageInfo.AnimMontage.Get() : AnimInstance->GetCurrentActiveMontage();
        }
    }

    return FString::Printf(TEXT("UNeonAbilityTask_PlayPredictionMontageWaitForEvent. MontageToPlay: %s  (Currently Playing): %s"), *GetNameSafe(MontageInfo.AnimMontage), *GetNameSafe(PlayingMontage));
}

void UNeonAbilityTask_PlayPredictionMontageWaitForEvent::OnDestroy(const bool AbilityEnded)
{
	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(AbilitySystemComponent);
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

    if (Ability)
    {
        Ability->OnGameplayAbilityCancelled.Remove(CancelledHandle);
        if (AbilityEnded)
        {
            LyraAbilitySystemComponent->StopPredictionMontage(MontageInfo.LocalID);
        }
    }

    Super::OnDestroy(AbilityEnded);
}

void UNeonAbilityTask_PlayPredictionMontageWaitForEvent::UnbindAllDelegate()
{
    OnCompleted.Clear();
    OnBlendOut.Clear();
    OnInterrupted.Clear();
    OnCancelled.Clear();
}

UNeonAbilityTask_PlayPredictionMontageWaitForEvent* UNeonAbilityTask_PlayPredictionMontageWaitForEvent::PlayMontageAndWaitForEvent(UGameplayAbility* OwningAbility, FName TaskInstanceName, UAnimMontage* MontageToPlay, FGameplayTagContainer EventTags, float Rate, FName StartSection, bool bStopWhenAbilityEnds, float AnimRootMotionTranslationScale, float StartTimeSeconds)
{
	if (!OwningAbility)
	{
        UE_LOG(LogNeonFramework, Error, TEXT("UNeonAbilityTask_PlayPredictionMontageWaitForEvent - Owning Ability is null. This should never happen."));
		return nullptr;
	}

    UNeonAbilityTask_PlayPredictionMontageWaitForEvent* MyObj = NewAbilityTask<UNeonAbilityTask_PlayPredictionMontageWaitForEvent>(OwningAbility, TaskInstanceName);
    MyObj->InstanceID = ++GenetateInstanceID;
	MyObj->GetMontageInfo_Mutable().AnimMontage = MontageToPlay;
    return MyObj;
}

UNeonAbilityTask_PlayPredictionMontageWaitForEvent* UNeonAbilityTask_PlayPredictionMontageWaitForEvent::CreatePlayPredictionMontageWaitForEvent(UGameplayAbility* OwningAbility, FName TaskInstanceName, UAnimMontage* MontageToPlay)
{
	if (!OwningAbility)
	{
		UE_LOG(LogNeonFramework, Error, TEXT("CreatePlayPredictionMontageWaitForEvent - Owning Ability is null. This should never happen."));
		return nullptr;
	}

    UNeonAbilityTask_PlayPredictionMontageWaitForEvent* MyObj = NewAbilityTask<UNeonAbilityTask_PlayPredictionMontageWaitForEvent>(OwningAbility, TaskInstanceName);
    MyObj->InstanceID = ++GenetateInstanceID;
    MyObj->GetMontageInfo_Mutable().AnimMontage = MontageToPlay;

    return MyObj;
}

bool UNeonAbilityTask_PlayPredictionMontageWaitForEvent::StopPlayingMontage() const
{    
    const FGameplayAbilityActorInfo* ActorInfo = Ability->GetCurrentActorInfo();
    if (!ActorInfo)
    {
        return false;
    }

    const UAnimInstance* AnimInstance = ActorInfo->GetAnimInstance();
    if (AnimInstance == nullptr)
    {
        return false;
    }

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(AbilitySystemComponent);
	if (nullptr == LyraAbilitySystemComponent)
	{
		return false;
	}

    // Check if the montage is still playing
    // The ability would have been interrupted, in which case we should automatically stop the montage
    if (nullptr != Ability)
    {
        if (LyraAbilitySystemComponent->GetAnimatingAbility() == Ability && LyraAbilitySystemComponent->GetCurrentMontage() == MontageInfo.AnimMontage)
        {
            // Unbind delegates so they don't get called as well
            FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(MontageInfo.AnimMontage);
            if (MontageInstance)
            {
                MontageInstance->OnMontageBlendingOutStarted.Unbind();
                MontageInstance->OnMontageEnded.Unbind();
            }

            LyraAbilitySystemComponent->StopPredictionMontage(MontageInfo.LocalID);
            return true;
        }
    }

    return false;
}

void UNeonAbilityTask_PlayPredictionMontageWaitForEvent::OnMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted) const
{
	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(AbilitySystemComponent);
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

    if (Ability && Ability->GetCurrentMontage() == MontageInfo.AnimMontage)
    {       
        if (Montage == MontageInfo.AnimMontage)
        {       
            LyraAbilitySystemComponent->ClearAnimatingAbility(Ability);

            // Reset AnimRootMotionTranslationScale
            ACharacter* Character = Cast<ACharacter>(GetAvatarActor());
            if (Character && (Character->GetLocalRole() == ROLE_Authority || (Character->GetLocalRole() == ROLE_AutonomousProxy && Ability->GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::LocalPredicted)))
            {
                Character->SetAnimRootMotionTranslationScale(1.f);
            }

        }
    }

    if (bInterrupted)
    {
        if (ShouldBroadcastAbilityTaskDelegates())
        {
            OnInterrupted.Broadcast(EventTags, FGameplayEventData());
        }
    }
    else
    {   
        if (ShouldBroadcastAbilityTaskDelegates())
        {
            OnBlendOut.Broadcast(EventTags, FGameplayEventData());
        }
    }
}

void UNeonAbilityTask_PlayPredictionMontageWaitForEvent::OnAbilityCancelled() const
{
    if (StopPlayingMontage())
    {
        // Let the BP handle the interrupt as well
        if (ShouldBroadcastAbilityTaskDelegates())
        {
            FGameplayEventData GameplayEventData;
            // TODO: 使用一个Tag代表激活失败
            GameplayEventData.EventMagnitude = -1.f; // 使用一个小于0的数值暂时代表Task激活时失败
            OnCancelled.Broadcast(EventTags, GameplayEventData);
        }
    }
}

void UNeonAbilityTask_PlayPredictionMontageWaitForEvent::OnMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
    if (!bInterrupted)
    {
        if (ShouldBroadcastAbilityTaskDelegates())
        {
            OnCompleted.Broadcast(EventTags, FGameplayEventData());
        }
    }

    EndTask();
}