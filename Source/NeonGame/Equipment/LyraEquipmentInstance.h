// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameplayTagContainer.h"
#include "Chooser.h"
#include "Engine/World.h"

#include "LyraEquipmentInstance.generated.h"

class UNiagaraSystem;
class UAnimMontage;
class AActor;
class APawn;
struct FFrame;
struct FLyraEquipmentActorToSpawn;

/**
 * ULyraEquipmentInstance
 *
 * A piece of equipment spawned and applied to a pawn
 */
UCLASS(BlueprintType, Blueprintable)
class ULyraEquipmentInstance : public UObject
{
	GENERATED_BODY()

public:
	ULyraEquipmentInstance(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

    bool GetIsEquipped() const { return bIsEquipped; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UChooserTable> Cht_SwitchEquipMontage;

	UAnimMontage* GetCHTEquipMontage(bool bIsEquip, const FGameplayTag& WeaponTag, int32 WeaponID = 0,UObject* Owner = nullptr) const;
	
	// 获取装备动画(同步)
	UFUNCTION(BlueprintCallable, Category = "Animation")
	UAnimMontage* GetEquipMontage();
protected:
	virtual UAnimMontage* GetEquipMontageInternal();

	virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
	virtual bool CallRemoteFunction(UFunction* Function, void* Parameters, FOutParmRec* OutParms, FFrame* Stack) override;
	
public:
	// 获取卸载动画(同步)
	UFUNCTION(BlueprintCallable, Category = "Animation")
	UAnimMontage* GetUnequipMontage();
protected:
	virtual UAnimMontage* GetUnequipMontageInternal();
	
public:
	// 装备物品物品动画
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> ShowActorEquipMontage;

	// 装备物品物品保持动画
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> ShowActorHoldEquipMontage;

	// 物品装备上的Idle动画
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> ShowActorEquipIdleMontage;
	
	// 播到百分之多少播放装备物品动画
	UPROPERTY(EditAnywhere, Category = "Animation")
	float ShowActorEquipMontagePercentage = 0.1f;

	// 卸载物品物品动画
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> ShowActorUnEquipMontage;

	// 卸载物品物品保持动画
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> ShowActorHoldUnEquipMontage;
	
	// 播到百分之多少播放卸载物品动画
	UPROPERTY(EditAnywhere, Category = "Animation")
	float ShowActorUnEquipMontagePercentage = 0.1f;

	void PlayShowActorUnEquipMontage();
	void PlayShowActorEquipMontage();
	void PlayShowActorHoldEquipMontage();
	void PlayShowActorHoldUnEquipMontage();

	FGameplayTag GetLocomotionGameplayTag();

	UFUNCTION(BlueprintNativeEvent)
	int32 GetOwningHeroID();

	UFUNCTION(BlueprintNativeEvent)
	bool GetOwningIsMale();

	UFUNCTION(BlueprintNativeEvent)
	int32 GetOwningItemID();

	UFUNCTION(BlueprintNativeEvent)
	void SetOwningItemID();

	// 播放多少时间隐藏武器的兜底（表现跟动画，兜底保证绝对正确性）
	UPROPERTY(EditAnywhere, Category = "Animation")
	float HideWeaponTimeSafe = 3.0f;

	// 播到百分之多少到上手武器的时间（表现跟动画，兜底保证绝对正确性）
	UPROPERTY(EditAnywhere, Category = "Animation")
	float ShowWeaponTimeSafe = 3.0f;
	
	//~UObject interface
	virtual bool IsSupportedForNetworking() const override { return true; }
	virtual UWorld* GetWorld() const override final;
	//~End of UObject interface

	UFUNCTION(BlueprintPure, Category=Equipment)
	UObject* GetInstigator() const { return Instigator; }

	void SetInstigator(UObject* InInstigator)
	{
		Instigator = InInstigator;
		OnInstigatorSet();
		SetOwningItemID();
	}

	UFUNCTION(BlueprintPure, Category=Equipment)
	APawn* GetPawn() const;

	UFUNCTION(BlueprintPure, Category=Equipment, meta=(DeterminesOutputType=PawnType))
	APawn* GetTypedPawn(TSubclassOf<APawn> PawnType) const;

	UFUNCTION(BlueprintPure, Category=Equipment)
	TArray<AActor*> GetSpawnedActors() const { return SpawnedActors; }

	virtual void SpawnEquipmentActors(const TArray<FLyraEquipmentActorToSpawn>& ActorsToSpawn);
	virtual void DestroyEquipmentActors();

#pragma region Instance全同步----for瞬切
	virtual void SpawnInitEquipmentActors(const TArray<FLyraEquipmentActorToSpawn>& ActorsToSpawn);
#pragma endregion 

	virtual void OnInstigatorSet();
	virtual void OnEquipped();
	virtual void OnUnequipped();

	virtual AActor* GetShowActor();

	virtual USkeletalMeshComponent* GetShowMeshComponent();
	TWeakObjectPtr<USkeletalMeshComponent> ShowMeshComponent;

	UFUNCTION(BlueprintNativeEvent)
	void HandleLocomotionTag(bool bAdd);

	UPROPERTY(EditDefaultsOnly, Category=Equipment)
	bool bCanEverTick = false;

	virtual void Tick(float DeltaSeconds);

	UPROPERTY(Replicated)
	int32 SlotIndex = -1;

	UPROPERTY(Replicated)
	int32 OwningItemID = -1;
protected:
#if UE_WITH_IRIS
	/** Register all replication fragments */
	virtual void RegisterReplicationFragments(UE::Net::FFragmentRegistrationContext& Context, UE::Net::EFragmentRegistrationFlags RegistrationFlags) override;
#endif // UE_WITH_IRIS

	UFUNCTION(BlueprintNativeEvent, Category=Equipment, meta=(DisplayName="OnEquipped"))
	void K2_OnEquipped();

	UFUNCTION(BlueprintNativeEvent, Category=Equipment, meta=(DisplayName="OnUnequipped"))
	void K2_OnUnequipped();

	UFUNCTION(BlueprintNativeEvent, Category=Equipment, meta=(DisplayName="OnInstigatorSet"))
	void K2_OnInstigatorSet();

	virtual void BeginDestroy() override;

	// LocomotionTag
	UPROPERTY(EditAnywhere, Category = "Animation")
	FGameplayTag LocomotionTag;
private:
	UFUNCTION()
	void OnRep_Instigator();

	bool bIsEquipped = false;
private:
	UPROPERTY(ReplicatedUsing=OnRep_Instigator)
	TObjectPtr<UObject> Instigator;

	UPROPERTY(Replicated)
	TArray<TObjectPtr<AActor>> SpawnedActors;
};
