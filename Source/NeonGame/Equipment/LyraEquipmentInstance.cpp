// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraEquipmentInstance.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "LyraEquipmentDefinition.h"
#include "Net/UnrealNetwork.h"

#if UE_WITH_IRIS
#include "Iris/ReplicationSystem/ReplicationFragmentUtil.h"
#endif // UE_WITH_IRIS

#include "AbilitySystemComponent.h"
#include "LyraEquipmentManagerComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Player/LyraPlayerState.h"
#include "Weapons/NeonEquipmentShowActor.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "Weapons/NeonWeaponDefine.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraEquipmentInstance)

class FLifetimeProperty;
class UClass;
class USceneComponent;

ULyraEquipmentInstance::ULyraEquipmentInstance(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

UAnimMontage* ULyraEquipmentInstance::GetCHTEquipMontage(bool bIsEquip, const FGameplayTag& WeaponTag,
	int32 WeaponID, UObject* Owner) const
{
	if (Cht_SwitchEquipMontage)
	{
		// 构建选择表输入参数
		FNeonSwitchWeaponMontageInFilter ChooserParams;
		if (ALyraCharacter* Character = Cast<ALyraCharacter>(GetPawn()))
		{
			if (ALyraPlayerState* PlayerState = Cast<ALyraPlayerState>(Character->GetPlayerState()))
			{
				ChooserParams.HeroID = PlayerState->GetRealHeroID();
				ChooserParams.bIsMale = PlayerState->GetSexIsMale();
			}
			ChooserParams.bIsAiming = Character -> GetNeonCharacterState().bGunADS;
			ChooserParams.bIsCrouch = Character -> GetNeonCharacterState().bCrouch;
			ChooserParams.bIsProne = Character -> GetNeonCharacterState().bProne;
		}
		ChooserParams.WeaponTagContainer.AddTag(WeaponTag);
		ChooserParams.WeaponID = WeaponID;
		ChooserParams.bIsEquip = bIsEquip; // 标记是装备动作

		FNeonWeaponMontageOutFilter OutFilter;
		// 评估选择表
		FChooserEvaluationContext EvaluationContext;
		EvaluationContext.AddStructParam(ChooserParams);
		EvaluationContext.AddStructParam(OutFilter);
		EvaluationContext.AddObjectParam(Owner);

		UObject* Result = nullptr;
		UChooserTable::EvaluateChooser(EvaluationContext, Cht_SwitchEquipMontage, 
			FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda(
				[&Result](UObject* InResult)
				{
					if (InResult && InResult->IsA(UAnimMontage::StaticClass()))
					{
						Result = InResult;
						return FObjectChooserBase::EIteratorStatus::Stop;
					}
					return FObjectChooserBase::EIteratorStatus::Continue;
				}));

		if(UAnimMontage* Montage = Cast<UAnimMontage>(Result))
		{
			return Montage;
		}
	}
	return nullptr;
}

UAnimMontage* ULyraEquipmentInstance::GetEquipMontage()
{
	return GetEquipMontageInternal();
}

UAnimMontage* ULyraEquipmentInstance::GetEquipMontageInternal()
{
	if (!Cht_SwitchEquipMontage) return nullptr;
	ALyraCharacter* OwningPawn = Cast<ALyraCharacter>(GetPawn());
	if (!OwningPawn) return nullptr;
	ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(OwningPawn->GetPlayerState());
	if(!LyraPlayerState) return nullptr;
	
	FGameplayTag WeaponTag = GetLocomotionGameplayTag();
	int32 ItemID = GetOwningItemID();
	UAnimMontage* Montage = GetCHTEquipMontage(true,WeaponTag,ItemID,OwningPawn);
	return Montage;
}

int32 ULyraEquipmentInstance::GetFunctionCallspace(UFunction* Function, FFrame* Stack)
{
	// 获取拥有此装备的 Pawn
	AActor* MyOwner = GetPawn();
	if (MyOwner)
	{
		return MyOwner->GetFunctionCallspace(Function, Stack);
	}
	return FunctionCallspace::Local;
}

bool ULyraEquipmentInstance::CallRemoteFunction(UFunction* Function, void* Parameters, FOutParmRec* OutParms,
	FFrame* Stack)
{
	AActor* MyOwner = GetPawn();
	if (MyOwner)
	{
		UNetDriver* NetDriver = MyOwner->GetNetDriver();
		if (NetDriver)
		{
			NetDriver->ProcessRemoteFunction(MyOwner, Function, Parameters, OutParms, Stack, this);
			return true;
		}
	}
	return false;
}

UAnimMontage* ULyraEquipmentInstance::GetUnequipMontageInternal()
{
	if (!Cht_SwitchEquipMontage) return nullptr;
	ALyraCharacter* OwningPawn = Cast<ALyraCharacter>(GetPawn());
	if (!OwningPawn) return nullptr;
	ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(OwningPawn->GetPlayerState());
	if(!LyraPlayerState) return nullptr;
	
	FGameplayTag WeaponTag = GetLocomotionGameplayTag();
	int32 ItemID = GetOwningItemID();

	UAnimMontage* Montage = GetCHTEquipMontage(false,WeaponTag,ItemID,OwningPawn);
	return Montage;
}

UAnimMontage* ULyraEquipmentInstance::GetUnequipMontage()
{
	return GetUnequipMontageInternal();
}

void ULyraEquipmentInstance::PlayShowActorUnEquipMontage()
{
	if (!ShowActorUnEquipMontage) return;
	if (ANeonEquipmentShowActor* ShowActor =Cast<ANeonEquipmentShowActor>(GetShowActor()))
	{
		ShowActor -> PlayAnimation(ShowActorUnEquipMontage);
		if (ShowActorEquipIdleMontage)
		{
			ShowActor -> StopAnimation(0.1f,ShowActorEquipIdleMontage);
		}
	}
}

void ULyraEquipmentInstance::PlayShowActorEquipMontage()
{
	if (!ShowActorEquipMontage) return;
	if (ANeonEquipmentShowActor* ShowActor =Cast<ANeonEquipmentShowActor>(GetShowActor()))
	{
		ShowActor -> PlayAnimation(ShowActorEquipMontage);
		if (ShowActorEquipIdleMontage)
		{
			ShowActor -> PlayAnimation(ShowActorEquipIdleMontage);
		}
	}
}

void ULyraEquipmentInstance::PlayShowActorHoldEquipMontage()
{
	if (!ShowActorHoldEquipMontage) return;
	if (ANeonEquipmentShowActor* ShowActor =Cast<ANeonEquipmentShowActor>(GetShowActor()))
	{
		ShowActor -> PlayAnimation(ShowActorHoldEquipMontage);
		if (ShowActorEquipIdleMontage)
		{
			ShowActor -> PlayAnimation(ShowActorEquipIdleMontage);
		}
	}
}

void ULyraEquipmentInstance::PlayShowActorHoldUnEquipMontage()
{
	if (!ShowActorHoldUnEquipMontage) return;
	if (ANeonEquipmentShowActor* ShowActor =Cast<ANeonEquipmentShowActor>(GetShowActor()))
	{
		ShowActor -> PlayAnimation(ShowActorHoldUnEquipMontage);
	}
}

FGameplayTag ULyraEquipmentInstance::GetLocomotionGameplayTag()
{
	return LocomotionTag;
}

void ULyraEquipmentInstance::SetOwningItemID_Implementation()
{
	if (ULyraInventoryItemInstance* OwningItemInstance =  Cast<ULyraInventoryItemInstance>(GetInstigator()))
	{
		OwningItemID = OwningItemInstance -> GetItemID();
	}
}

int32 ULyraEquipmentInstance::GetOwningItemID_Implementation()
{
	return OwningItemID;
}

bool ULyraEquipmentInstance::GetOwningIsMale_Implementation()
{
	if (APawn* OwningPawn = GetPawn())
	{
		if (ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(OwningPawn->GetPlayerState()))
		{
			return LyraPlayerState->GetSexIsMale();
		}
	}
	return false;
}

int32 ULyraEquipmentInstance::GetOwningHeroID_Implementation()
{
	if (APawn* OwningPawn = GetPawn())
	{
		if (ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(OwningPawn->GetPlayerState()))
		{
			return LyraPlayerState->GetRealHeroID();
		}
	}
	return 0;
}

UWorld* ULyraEquipmentInstance::GetWorld() const
{
	if (APawn* OwningPawn = GetPawn())
	{
		return OwningPawn->GetWorld();
	}
	else
	{
		return nullptr;
	}
}

void ULyraEquipmentInstance::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, Instigator);
	DOREPLIFETIME(ThisClass, SpawnedActors);
	DOREPLIFETIME(ThisClass, SlotIndex);
	DOREPLIFETIME(ThisClass, OwningItemID);
}

#if UE_WITH_IRIS
void ULyraEquipmentInstance::RegisterReplicationFragments(UE::Net::FFragmentRegistrationContext& Context, UE::Net::EFragmentRegistrationFlags RegistrationFlags)
{
	using namespace UE::Net;

	// Build descriptors and allocate PropertyReplicationFragments for this object
	FReplicationFragmentUtil::CreateAndRegisterFragmentsForObject(this, Context, RegistrationFlags);
}
#endif // UE_WITH_IRIS


void ULyraEquipmentInstance::Tick(float DeltaSeconds)
{
}

APawn* ULyraEquipmentInstance::GetPawn() const
{
	return Cast<APawn>(GetOuter());
}

APawn* ULyraEquipmentInstance::GetTypedPawn(TSubclassOf<APawn> PawnType) const
{
	APawn* Result = nullptr;
	if (UClass* ActualPawnType = PawnType)
	{
		if (GetOuter()->IsA(ActualPawnType))
		{
			Result = Cast<APawn>(GetOuter());
		}
	}
	return Result;
}

void ULyraEquipmentInstance::SpawnEquipmentActors(const TArray<FLyraEquipmentActorToSpawn>& ActorsToSpawn)
{
	if (APawn* OwningPawn = GetPawn())
	{
		USceneComponent* AttachTarget = OwningPawn->GetRootComponent();
		if (ACharacter* Char = Cast<ACharacter>(OwningPawn))
		{
			AttachTarget = Char->GetMesh();
		}

		for (const FLyraEquipmentActorToSpawn& SpawnInfo : ActorsToSpawn)
		{
			if (AActor* NewActor = GetWorld()->SpawnActorDeferred<AActor>(SpawnInfo.ActorToSpawn, FTransform::Identity, OwningPawn))
			{
				NewActor->FinishSpawning(FTransform::Identity, /*bIsDefaultTransform=*/ true);
				NewActor->SetActorRelativeTransform(SpawnInfo.AttachTransform);
				NewActor->AttachToComponent(AttachTarget, FAttachmentTransformRules::KeepRelativeTransform, SpawnInfo.AttachSocket);

				SpawnedActors.Add(NewActor);

				//绑定owner
				if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(NewActor))
				{
					ShowActor->SetEquipmentInstance(this);
				}
			}
		}
	}
}

void ULyraEquipmentInstance::DestroyEquipmentActors()
{
	for (AActor* Actor : SpawnedActors)
	{
		if (Actor)
		{
			Actor->Destroy();
		}
	}
}

void ULyraEquipmentInstance::SpawnInitEquipmentActors(const TArray<FLyraEquipmentActorToSpawn>& ActorsToSpawn)
{
	if (APawn* OwningPawn = GetPawn())
	{
		USceneComponent* AttachTarget = OwningPawn->GetRootComponent();
		if (ACharacter* Char = Cast<ACharacter>(OwningPawn))
		{
			AttachTarget = Char->GetMesh();
		}

		for (const FLyraEquipmentActorToSpawn& SpawnInfo : ActorsToSpawn)
		{
			if (AActor* NewActor = GetWorld()->SpawnActorDeferred<AActor>(SpawnInfo.ActorToSpawn, FTransform::Identity, OwningPawn))
			{
				NewActor->FinishSpawning(FTransform::Identity, /*bIsDefaultTransform=*/ true);
				if (SpawnInfo.bSpawnBackAttachActor)
				{
					NewActor->SetActorRelativeTransform(SpawnInfo.BackAttachTransform);
					NewActor->AttachToComponent(AttachTarget, FAttachmentTransformRules::KeepRelativeTransform, SpawnInfo.BackAttachSocket);
				}
				else
				{
					NewActor->SetActorRelativeTransform(SpawnInfo.AttachTransform);
					NewActor->AttachToComponent(AttachTarget, FAttachmentTransformRules::KeepRelativeTransform, SpawnInfo.AttachSocket);
				}
				
				SpawnedActors.Add(NewActor);

				//绑定owner
				if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(NewActor))
				{
					ShowActor->SetEquipmentInstance(this);
				}
			}
		}
	}
}

void ULyraEquipmentInstance::OnInstigatorSet()
{
	K2_OnInstigatorSet();
}

void ULyraEquipmentInstance::OnEquipped()
{
	K2_OnEquipped();
	bIsEquipped = true;
	if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(GetShowActor()))
	{
		if (ShowActor -> GetOwnEquipmentInstance() == nullptr)
		{
			ShowActor->SetEquipmentInstance(this);
		}
	}

	//add locomotiontag to asc
	HandleLocomotionTag(true);
}

void ULyraEquipmentInstance::OnUnequipped()
{
	K2_OnUnequipped();
	bIsEquipped = false;
	//remove locomotiontag to asc
	HandleLocomotionTag(false);
}

AActor* ULyraEquipmentInstance::GetShowActor()
{
	if (SpawnedActors.Num() > 0)
	{
		if (IsValid(SpawnedActors[0].Get()))
		{
			return SpawnedActors[0].Get();
		}
	}
	return nullptr;
}

USkeletalMeshComponent* ULyraEquipmentInstance::GetShowMeshComponent()
{
	if (ShowMeshComponent.IsValid())
	{
		return ShowMeshComponent.Get();
	}
	
	if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(GetShowActor()))
	{
		ShowMeshComponent = ShowActor->GetShowSkeletalMesh();
	}
	return ShowMeshComponent.Get();
}

void ULyraEquipmentInstance::HandleLocomotionTag_Implementation(bool bAdd)
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetPawn());
	if (!IsValid(OwnerCharacter)) return;

	if (!GetLocomotionGameplayTag().IsValid())
	{
		return;
	}
	
	if (UAbilitySystemComponent* AbilitySystemComponent = OwnerCharacter->GetAbilitySystemComponent())
	{
		if (bAdd)
		{
			AbilitySystemComponent->AddLooseGameplayTag(GetLocomotionGameplayTag());
		}
		else
		{
			int32 ExistTagCount = AbilitySystemComponent->GetTagCount(GetLocomotionGameplayTag());
			if (ExistTagCount > 0)
			{
				AbilitySystemComponent->RemoveLooseGameplayTag(GetLocomotionGameplayTag(),ExistTagCount);
			}
		}
	}
}

void ULyraEquipmentInstance::K2_OnInstigatorSet_Implementation()
{
}

void ULyraEquipmentInstance::BeginDestroy()
{
	if (bIsEquipped)
	{
		OnUnequipped();
	}
	UObject::BeginDestroy();
}

void ULyraEquipmentInstance::OnRep_Instigator()
{
	OnInstigatorSet();
}

void ULyraEquipmentInstance::K2_OnEquipped_Implementation()
{
}

void ULyraEquipmentInstance::K2_OnUnequipped_Implementation()
{
}