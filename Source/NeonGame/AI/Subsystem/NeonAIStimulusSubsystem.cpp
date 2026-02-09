#include "NeonAIStimulusSubsystem.h"

#include "AbilitySystemComponent.h"
#include "AI/NeonAILog.h"
#include "AI/NeonAISettings.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Perception/AISense_Hearing.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "Weapons/NeonShootWeaponInstance.h"
#include "Tools/NeonLogSetting.h"

void UNeonAIStimulusSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UNeonAIStimulusSubsystem::Deinitialize()
{
	Super::Deinitialize();
	if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()))
	{
		WeaponSubsystem->OnAnyOneOnShoot.RemoveDynamic(this, &UNeonAIStimulusSubsystem::OnReceivedWeaponFireEvent);
	}
}

void UNeonAIStimulusSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(&InWorld))
	{
		WeaponSubsystem->OnAnyOneOnShoot.AddDynamic(this, &UNeonAIStimulusSubsystem::OnReceivedWeaponFireEvent);
	}
}

bool UNeonAIStimulusSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	
	if (UWorld* World = Cast<UWorld>(Outer))
	{
		return World->GetNetMode() != NM_Client;
	}
	return false;
}

void UNeonAIStimulusSubsystem::OnReceivedWeaponFireEvent(ALyraCharacter* FireCharacter,
	UNeonShootWeaponInstance* WeaponInstance)
{
	if (IsValid(FireCharacter) && IsValid(WeaponInstance))
	{
		const float CurrentTimeStamp = GetWorld()->GetTimeSeconds();
		const float WeaponFireEventSendInterval = UNeonAISettings::Get().WeaponFireEventSendInterval;
		if (LastWeaponFireEventTimeStamp == 0.f || CurrentTimeStamp - LastWeaponFireEventTimeStamp >= WeaponFireEventSendInterval)
		{
			LastWeaponFireEventTimeStamp = CurrentTimeStamp;

			const float Loudness = CalculateWeaponFireSoundLoudness(FireCharacter, WeaponInstance);
			const float Range = CalculateWeaponFireSoundRange(FireCharacter, WeaponInstance);
			const FGameplayTag WeaponFireTag = UNeonAISettings::Get().WeaponFireTag;

			bool bCanMakeNoise = true;

			if (UAbilitySystemComponent* ASC = FireCharacter->GetAbilitySystemComponent())
			{
				if (ASC->HasAnyMatchingGameplayTags(UNeonAISettings::Get().SuppressWeaponFireStimulusTags))
				{
					bCanMakeNoise = false;
					NEON_UE_LOG(this, LogNeonAIPerception, Verbose, TEXT("Character %s has suppressed weapon fire stimulus"), *FireCharacter->GetName());
				}
			}

			if (bCanMakeNoise)
			{
				UAISense_Hearing::ReportNoiseEvent(GetWorld(), FireCharacter->GetActorLocation(), Loudness, FireCharacter, Range, WeaponFireTag.GetTagName());
			}
		}
	}
}

void UNeonAIStimulusSubsystem::OnReceivedFootStepEvent(ALyraCharacter* TargetCharacter)
{
	if (TargetCharacter)
	{
		if (!UNeonAISettings::Get().FootStepStimulusInfoList.IsEmpty())
		{
			float Speed = TargetCharacter->GetVelocity().Size2D();
			// TODO:重新做角色步态与噪音值的映射
			uint8 Gait = 0;
			for (int i = UNeonAISettings::Get().FootStepStimulusInfoList.Num() - 1; i >= 0; i--)
			{
				const auto& FootStepStimulusInfo = UNeonAISettings::Get().FootStepStimulusInfoList[i];
				if (Speed >= FootStepStimulusInfo.StimulusSpeedThreshold)
				{
					float Loudness = FootStepStimulusInfo.Loudness;
					if (IsValid(FootStepStimulusInfo.LoudnessCurve))
					{
						Loudness = FMath::Max(0.f, FootStepStimulusInfo.LoudnessCurve->GetFloatValue(Speed));
					}
					float FootStepRange = FootStepStimulusInfo.StimulusRange;
					if (IsValid(FootStepStimulusInfo.StimulusRangeCurve))
					{
						FootStepRange = FMath::Max(0.f, FootStepStimulusInfo.StimulusRangeCurve->GetFloatValue(Speed));
					}
					FVector FeetLocation = TargetCharacter->GetActorLocation();
					if (auto* CapsuleComponent = TargetCharacter->GetCapsuleComponent())
					{
						FeetLocation.Z -= CapsuleComponent->GetScaledCapsuleHalfHeight();
					}
					UAISense_Hearing::ReportNoiseEvent(TargetCharacter, FeetLocation, Loudness,
						TargetCharacter, FootStepRange, FootStepStimulusInfo.NoiseTag.GetTagName());
					break;
				}
			}
		}
	}
}

void UNeonAIStimulusSubsystem::TryAffectAIPerception(const ALyraCharacter* Character, ULyraGameplayAbility* Ability)
{
	if (IsValid(Character) && IsValid(Ability))
	{
		NEON_UE_LOG(this, LogNeonAIPerception, Display, TEXT("TryAffectAIPerception: %s, Ability: %s, is active: %d"), *Character->GetName(), *Ability->GetName(), Ability->IsActive());
		if (Ability->IsActive())
		{
			const FGameplayTagContainer& TagContainer = Ability->GetAssetTags();
			for (const auto& AffectedInfo : UNeonAISettings::Get().PlayerAbilityAffectPerceptionInfoList)
			{
				if (AffectedInfo.PlayerAbilityTags.HasAny(TagContainer))
				{
					AffectedInfo.UpdateCachedSenseIDs();
					
					for (const auto& SenseID : AffectedInfo.CachedSenseIDs)
					{
						OnCharacterUseAbilityAffectAIPerception(Character, SenseID, AffectedInfo.PerceptionAffectedTag);
					}
					
					if (AffectedInfo.CachedSenseIDs.Num() > 0)
					{
						CachedAffectAIAbilityData.FindOrAdd(Character).FindOrAdd(Ability);
						if (UNeonAIInteractionTargetComponent* InteractionTargetComponent = UE::NeonAI::GetInteractionTargetComponent(Character))
						{
							InteractionTargetComponent->NotifyAIRefreshCachedPerceptionInfo(AffectedInfo.CachedSenseIDs);
						}
					}
					return;
				}
			}
		}
	}
}

void UNeonAIStimulusSubsystem::EndAffectAIPerception(const ALyraCharacter* Character, ULyraGameplayAbility* Ability)
{
	if (IsValid(Character) && IsValid(Ability))
	{
		NEON_UE_LOG(this, LogNeonAIPerception, Display, TEXT("EndAffectAIPerception: %s, Ability: %s, is active: %d"), *Character->GetName(), *Ability->GetName(), Ability->IsActive());
		const FGameplayTagContainer& TagContainer = Ability->GetAssetTags();
		for (const auto& AffectedInfo : UNeonAISettings::Get().PlayerAbilityAffectPerceptionInfoList)
		{
			if (AffectedInfo.PlayerAbilityTags.HasAny(TagContainer))
			{
				for (const auto& SenseID : AffectedInfo.CachedSenseIDs)
				{
					OnCharacterEndAbilityAffectAIPerception(Character, SenseID, AffectedInfo.PerceptionAffectedTag);
				}
				if (AffectedInfo.CachedSenseIDs.Num() > 0)
				{
					CachedAffectAIAbilityData.FindOrAdd(Character).Remove(Ability);
					if (CachedAffectAIAbilityData[Character].IsEmpty())
					{
						CachedAffectAIAbilityData.Remove(Character);
					}
				}
				return;
			}
		}
	}
}

bool UNeonAIStimulusSubsystem::IsAffectingAIPerception(const ALyraCharacter* Character, ULyraGameplayAbility* Ability)
{
	if (IsValid(Character) && IsValid(Ability))
	{
		const FGameplayTagContainer& TagContainer = Ability->GetAssetTags();
		for (const auto& AffectedInfo : UNeonAISettings::Get().PlayerAbilityAffectPerceptionInfoList)
		{
			if (AffectedInfo.PlayerAbilityTags.HasAny(TagContainer))
			{
				if (CachedAffectAIAbilityData.Contains(Character))
				{
					return CachedAffectAIAbilityData[Character].Contains(Ability);
				}
			}
		}
	}
	return false;
}

// TODO：考虑多个技能使用影响AI感知的Tag重复
void UNeonAIStimulusSubsystem::OnCharacterUseAbilityAffectAIPerception(const ALyraCharacter* Character, const FAISenseID& AISenseID, const FGameplayTag& ModifyTag)
{
	if (IsValid(Character) && AISenseID.IsValid())
	{
		NEON_UE_LOG(this, LogNeonAIPerception, Display, TEXT("OnCharacterUseAbilityAffectAIPerception: %s, AISenseID: %s"), *Character->GetName(), *AISenseID.Name.ToString());
		auto& CachedData = CachedAffectAIPerceptionData.FindOrAdd(Character);
		if (CachedData.Contains(AISenseID))
		{
			CachedData[AISenseID].AddTag(ModifyTag);
			CachedData[AISenseID].ModifyTimeStamp = GetWorld()->GetTimeSeconds();
		}
		else
		{
			FNeonAIStimulusModifyData NewData;
			NewData.AddTag(ModifyTag);
			NewData.ModifyTimeStamp = GetWorld()->GetTimeSeconds();
			CachedData.Add(AISenseID, NewData);
		}
	}
}

void UNeonAIStimulusSubsystem::OnCharacterEndAbilityAffectAIPerception(const ALyraCharacter* Character,
                                                                       const FAISenseID& AISenseID, const FGameplayTag& ModifyTag)
{
	if (IsValid(Character) && AISenseID.IsValid())
	{
		NEON_UE_LOG(this, LogNeonAIPerception, Display, TEXT("OnCharacterEndAbilityAffectAIPerception: %s, AISenseID: %s"), *Character->GetName(), *AISenseID.Name.ToString());
		if (CachedAffectAIPerceptionData.Contains(Character))
		{
			auto& CachedData = CachedAffectAIPerceptionData[Character];
			if (CachedData.Contains(AISenseID))
			{
				CachedData[AISenseID].RemoveTag(ModifyTag);
				if (CachedData[AISenseID].ModifyTags.IsEmpty())
				{
					CachedData.Remove(AISenseID);
				}
				
				if (CachedData.Num() == 0)
				{
					CachedAffectAIPerceptionData.Remove(Character);
				}
			}
			else
			{
				ensureMsgf(false, TEXT("OnCharacterEndAbilityAffectAIPerception: %s, AISenseID: %s, CachedData is empty!"), *Character->GetName(), *AISenseID.Name.ToString());
			}
		}
		else
		{
			//ensureMsgf(false, TEXT("OnCharacterEndAbilityAffectAIPerception: %s, AISenseID: %s, CachedAffectAIPerceptionData is empty!"), *Character->GetName(), *AISenseID.Name.ToString());
		}
	}
}

const FNeonAIStimulusModifyData* UNeonAIStimulusSubsystem::GetStimulusModifyData(
	AActor* Actor, const FAISenseID& AISenseID)
{
	if (IsValid(Actor) && AISenseID.IsValid())
	{
		if (ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor))
		{
			if (CachedAffectAIPerceptionData.Contains(LyraCharacter))
			{
				if (CachedAffectAIPerceptionData[LyraCharacter].Contains(AISenseID))
				{
					return CachedAffectAIPerceptionData[LyraCharacter].Find(AISenseID);
				}
			}
		}
	}
	return nullptr;
}

float UNeonAIStimulusSubsystem::CalculateWeaponFireSoundLoudness(const ALyraCharacter* FireCharacter,
                                                                 const UNeonShootWeaponInstance* WeaponInstance)
{
	if (IsValid(FireCharacter) && IsValid(WeaponInstance))
	{
		return UNeonAISettings::Get().WeaponFireSoundLoudness;
	}
	return 0.f;
}

float UNeonAIStimulusSubsystem::CalculateWeaponFireSoundRange(const ALyraCharacter* FireCharacter,
	const UNeonShootWeaponInstance* WeaponInstance)
{
	if (IsValid(FireCharacter) && IsValid(WeaponInstance))
	{
		return UNeonAISettings::Get().WeaponFireSoundRange;
	}
	return 0.f;
}
