#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Perception/AIPerceptionTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonAIStimulusSubsystem.generated.h"

class UNeonShootWeaponInstance;
class ALyraCharacter;


struct FNeonAIStimulusModifyData
{
	FGameplayTagContainer ModifyTags;
	double ModifyTimeStamp = 0.f;

	TMap<FGameplayTag, int32> TagToNum;

	void AddTag(const FGameplayTag& NewTag)
	{
		if (NewTag.IsValid())
		{
			ModifyTags.AddTag(NewTag);
			TagToNum.FindOrAdd(NewTag)++;
		}
	}

	void RemoveTag(const FGameplayTag& TagToRemove)
	{
		if (TagToRemove.IsValid() && ModifyTags.HasTagExact(TagToRemove))
		{
			if (ensure(TagToNum.FindOrAdd(TagToRemove) > 0))
			{
				TagToNum.FindOrAdd(TagToRemove)--;
				if (TagToNum[TagToRemove] == 0)
				{
					ModifyTags.RemoveTag(TagToRemove);
					TagToNum.Remove(TagToRemove);
				}
			}
		}
	}
	
	// TODO: 添加优先级判断
	FGameplayTag GetModifyTag() const
	{
		if (!ModifyTags.IsEmpty())
		{
			if (ModifyTags.Num() == 1)
			{
				return ModifyTags.GetByIndex(0);
			}
			TArray<FGameplayTag> Tags;
			ModifyTags.GetGameplayTagArray(Tags);
			Tags.Sort();
			return Tags[0];
		}
		else
		{
			return FGameplayTag();
		}
	}
};

UCLASS(config = NeonAI, defaultconfig, DisplayName = "NeonAIStimulusSubsystem")
class NEONGAME_API UNeonAIStimulusSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
	
public:
	UFUNCTION()
	void OnReceivedWeaponFireEvent(ALyraCharacter* FireCharacter, UNeonShootWeaponInstance* WeaponInstance);

	UFUNCTION()
	void OnReceivedFootStepEvent(ALyraCharacter* TargetCharacter);

	UFUNCTION(BlueprintCallable, Category="NeonAI|Stimulus")
	void TryAffectAIPerception(const ALyraCharacter* Character, ULyraGameplayAbility* Ability);

	UFUNCTION(BlueprintCallable, Category="NeonAI|Stimulus")
	void EndAffectAIPerception(const ALyraCharacter* Character, ULyraGameplayAbility* Ability);

	UFUNCTION(BlueprintCallable, Category="NeonAI|Stimulus")
	bool IsAffectingAIPerception(const ALyraCharacter* Character, ULyraGameplayAbility* Ability);

	const FNeonAIStimulusModifyData* GetStimulusModifyData(AActor* Actor, const FAISenseID& AISenseID);
	
protected:
	// 当AI触发技能时，发出新的感知信息，刷新当前AI存储的感知信息
	void OnCharacterUseAbilityAffectAIPerception(const ALyraCharacter* Character, const FAISenseID& AISenseID, const FGameplayTag& ModifyTag);

	void OnCharacterEndAbilityAffectAIPerception(const ALyraCharacter* Character, const FAISenseID& AISenseID, const FGameplayTag& ModifyTag);
	
protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	
	float CalculateWeaponFireSoundLoudness(const ALyraCharacter* FireCharacter, const UNeonShootWeaponInstance* WeaponInstance);

	float CalculateWeaponFireSoundRange(const ALyraCharacter* FireCharacter, const UNeonShootWeaponInstance* WeaponInstance);
	
public:
	// UPROPERTY(EditAnywhere, Config, Category="NeonAI|Event")
	// float InvasionEventCooldown = 20.f;
	
private:
	double LastWeaponFireEventTimeStamp = 0.f;

	TMap<TObjectKey<ALyraCharacter>, TMap<FAISenseID, FNeonAIStimulusModifyData>> CachedAffectAIPerceptionData;
	TMap<TObjectKey<ALyraCharacter>, TSet<TObjectKey<ULyraGameplayAbility>>> CachedAffectAIAbilityData;

};