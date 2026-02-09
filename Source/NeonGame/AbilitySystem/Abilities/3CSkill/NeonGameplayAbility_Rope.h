#pragma once
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "RootMotion/VMM_Types.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_3CSkill.h"

#include "NeonGameplayAbility_Rope.generated.h"

class UObject;
struct FFrame;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;
class UCurveFloat;
class ALyraCharacter;
class UNeonAbilityTask_PlayPredictionMontageWaitForEvent;

UENUM(BlueprintType)
enum class ECharacterRopeStep : uint8
{
	// 上绳索
	RopeUp = 0,
	// 绳索上移动
	RopeMove = 1,
	// 下绳索
	RopeDown = 2,
};

USTRUCT(BlueprintType)
struct FRopeInputFilter
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	int32 HeroID;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	ECharacterRopeStep CharacterRopeStep;

	FRopeInputFilter() :
		HeroID(1002),
		CharacterRopeStep(ECharacterRopeStep::RopeUp)
	{

	}

	FString ToString() const
	{
		return FString::Printf(TEXT("HeroID:%d, CharacterRopeStep:%d"), HeroID, CharacterRopeStep);
	}
};

USTRUCT(BlueprintType)
struct FRopeOutputFilter
{
	GENERATED_USTRUCT_BODY()

	FRopeOutputFilter()
	{

	}
};


/**
 * UNeonGameplayAbility_Rope
 *
 *	Gameplay ability used for rope move.
 */
UCLASS()
class UNeonGameplayAbility_Rope : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_Rope(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
protected:
	virtual void StartTick() override;

	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual bool ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* Payload) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual bool OnTick(float DeltaTime) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	void RopeEndAbility(bool bWasCancelled = false);
	void ClearAbilityTask();

	// 上绳索
	bool PlayRopeUp();

	// 绳索上移动
	bool PlayRopeMove();

	// 下绳索
	bool PlayRopeDown();

	UFUNCTION()
	void OnRopeUpMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);
	UFUNCTION()
	void OnRopeMoveMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);
	UFUNCTION()
	void OnRopeDownMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);

	void OnRopeStepEvent(const FGameplayEventData* Payload);
	
	UPROPERTY(Transient)
	TObjectPtr<UNeonAbilityTask_PlayPredictionMontageWaitForEvent> AbilityTaskRopeUp;

	UPROPERTY(Transient)
	TObjectPtr<UNeonAbilityTask_PlayPredictionMontageWaitForEvent> AbilityTaskRopeMove;

	UPROPERTY(Transient)
	TObjectPtr<UNeonAbilityTask_PlayPredictionMontageWaitForEvent> AbilityTaskRopeDown;
public:
	// 是否使用默认的英雄ID
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Rope | ChooserTable")
	bool bUseDefaultHeroID = true;

	// 默认选择表只配置英雄ID = 1002的飞扑动画
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Rope | ChooserTable")
	int32 DefaultHeroID = 1002;

	// 绳索选择表
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Rope | ChooserTable")
	FSoftObjectPath RopeChooserTablePath;

	UPROPERTY(Transient)
	TObjectPtr<UChooserTable> RopeChooserTable;

	ECharacterRopeStep CurrCharacterRopeStep = ECharacterRopeStep::RopeUp;
	FDelegateHandle RopeEventHandle;
public:
	bool SelectRopeMontage(ALyraCharacter* LyraCharacter, FNeonGameplayAbilityTargetData_Rope& RopeData);
	UAnimMontage* EvaluateRopeMontage(FRopeInputFilter& InRopeInputFilter, FRopeOutputFilter& InRopeOutputFilter, ALyraCharacter* LyraCharacter = nullptr);

	static bool GetRopeClosestLocation(ALyraCharacter* LyraCharacter, FVector& OutRopeLocation);
	static bool GetRopeClosestLocationAtTime(ALyraCharacter* LyraCharacter, double DeltaTimes, FVector& OutRopeLocation);
};
