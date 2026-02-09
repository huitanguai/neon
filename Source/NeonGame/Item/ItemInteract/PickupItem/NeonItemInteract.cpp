// Copyright Epic Games, Inc. All Rights Reserved.


#include "NeonItemInteract.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "Engine/AssetManager.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "TimerManager.h"
#include "Item/ItemData.h"
#include "Item/NeonBackpackComponent.h"
#include "Item/ItemManagerSubsystem.h"
#include "Item/NeonItemGlobalGameSetting.h"
#include "Item/ItemInteractData.h"
#include "Item/Ability/Interact/GameplayAbilityTargetData_Interact.h"
#include "Item/ItemInteract/InteractAction/InteractActionDataAsset.h"
#include "Item/ItemInteract/InteractAction/InteractActionDefinition.h"
#include "Item/ItemInteract/InteractAction/InteractActions.h"
#include "TableExported/RowStruct/Item_RowStruct.h"
#include "DataRegistrySubsystem.h"
#include "DTAccess/DTAccessSystem.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "Input/LyraInputComponent.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerState.h"
#include "Player/LyraPlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameStateBase.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/InventoryFragment_SetStats.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "UI/IndicatorSystem/IndicatorDescriptor.h"
#include "UI/IndicatorSystem/LyraIndicatorManagerComponent.h"
#include "Blueprint/UserWidget.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "AkGameplayStatics.h"
#include "LyraLogChannels.h"

#include "DrawDebugHelpers.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonItemInteract)

class FLifetimeProperty;
class UNiagaraSystem;
class USoundBase;
struct FHitResult;

// Sets default values
ANeonItemInteract::ANeonItemInteract()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	ENetMode AcNetMode = GetNetMode();

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultRoot"));

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	ItemMesh->SetupAttachment(RootComponent);

	if (AcNetMode == ENetMode::NM_DedicatedServer) return;
	NS_CDLoading = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NS_CDLoading"));
	NS_CDLoading->SetupAttachment(RootComponent);
}

// Called when the game starts or when spawned
void ANeonItemInteract::BeginPlay()
{
	Super::BeginPlay();
	LoadCustomResources();
	InitActions(GetInteractAction());
	//this->SetActorTickEnabled(false);
	ENetMode AcNetMode = GetNetMode();
	if (AcNetMode == ENetMode::NM_DedicatedServer) return;
	if (NS_CDLoading && NS_CDLoading->GetAsset()) NS_CDLoading->Deactivate();
}

void ANeonItemInteract::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CoolDownTimerHandle);
	}
	DoEndActions(GetInteractAction());
	DoEndActions(GetDynamicInteractAction());
	ENetMode TNetMode = GetNetMode();
	if (TNetMode == ENetMode::NM_DedicatedServer) return;
	if (NS_CDLoading && NS_CDLoading->GetAsset()) NS_CDLoading->Deactivate();
	if (Indicator.IsValid())
	{
		Indicator->UnregisterIndicator();
		Indicator = nullptr;
		IndicatorWidget = nullptr;
	}
}

// Called every frame
void ANeonItemInteract::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!IsThisClassTick(StaticClass()->GetFName())) return;
	TickCoolDown(DeltaTime);
	TickFallTime(DeltaTime);
}

void ANeonItemInteract::OnConstruction(const FTransform& Transform)
{
	ENetMode AcNetMode = GetNetMode();
	if (AcNetMode == ENetMode::NM_DedicatedServer)
	{
		OnConstructionCustomComp();
		return;
	}
	ConstructionCustomComponents();
}

int32 ANeonItemInteract::GetID()
{
	if (ItemID < 0)
	{
		return  CustomID;
	}
	return ItemID;
}


void ANeonItemInteract::SetID(int32 InID)
{
	ItemID = InID;
}


void ANeonItemInteract::OnConstructionCustomComp()
{
	IsReadyBeInteract = true;
}

void ANeonItemInteract::ConstructionCustomComponents()
{
	TWeakObjectPtr<ANeonItemInteract> WeakThis = MakeWeakObjectPtr(this);
	FDataRegistryId ItemRegistryId(FName("ItemList"), FName(*FString::FromInt(GetID())));
	UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, this](const FDataRegistryAcquireResult& ItemHandle) {
	if (!WeakThis.IsValid()) return;
	auto prt = WeakThis.Get();
	if (const FItemData* ItemData = ItemHandle.GetItem<FItemData>())
	{
		prt->SetItemMeshComp(ItemData);
		prt->SetCDLoadingNiagaraComp();
		prt->OnConstructionCustomComp();
	}
	}));

}

void ANeonItemInteract::SetItemMeshComp(const FItemData* ItemData)
{
	UStaticMesh* Mesh = GetDisplayMesh(ItemData);
	if (nullptr == Mesh) return;
	ItemMesh->SetStaticMesh(Mesh);
	ItemMesh->SetRelativeLocation(ItemData->ItemMeshOffset);
	ItemMesh->SetRelativeScale3D(ItemData->ItemMeshScale);
	SetItemMeshCollision();
}

void ANeonItemInteract::SetCDLoadingNiagaraComp()
{
	ENetMode NetMode = GetNetMode();
	if (NetMode == ENetMode::NM_DedicatedServer) return;
	if (nullptr == NS_CDLoading) return;
	UNiagaraSystem* CDLoadingEffect = GetCDLoadingEffect();
	if (nullptr == CDLoadingEffect) return;
	NS_CDLoading->SetAsset(CDLoadingEffect);
	if (NS_CDLoading->GetAsset()) NS_CDLoading->Deactivate();
}

void ANeonItemInteract::SetItemMeshCollision()
{
	ItemMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	FCollisionResponseContainer param;
	param.SetAllChannels(ECollisionResponse::ECR_Ignore);
	param.SetResponse(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
	ItemMesh->SetCollisionResponseToChannels(param);

}

ECheckInteractResult ANeonItemInteract::CheckOverlap(AActor* OtherActor)
{
	if (IsPendingKillPending() || !IsValid(this) || !IsValid(OtherActor))
	{
		return ECheckInteractResult::None;
	}
	if (!CheckReadyBeInteract()) return ECheckInteractResult::None;

	ALyraCharacter* Character = Cast<ALyraCharacter>(OtherActor);
	if (nullptr == Character) return ECheckInteractResult::None;
	APlayerState* PlayerState = Character->GetPlayerState();
	if (nullptr == PlayerState) return ECheckInteractResult::None;

	float Dist = (OtherActor->GetActorLocation() - GetActorLocation()).SizeSquared2D();
	if (Dist <= _VisibleRadiusSquared)
	{
		if (!VisibleOverlappingActors.Contains(PlayerState))
		{
			OnVisibleOverlapBegin(OtherActor);
			if (IsPendingKillPending() || !IsValid(this))
			{
				return ECheckInteractResult::None;
			}
			StartVisibleActions(Character, GetInteractAction());
			StartVisibleActions(Character, GetDynamicInteractAction());
			VisibleOverlappingActors.Add(PlayerState);
			return ECheckInteractResult::InVisible;
		}
	}
	else
	{
		if (VisibleOverlappingActors.Contains(PlayerState))
		{
			OnVisibleOverlapEnd(OtherActor);
			if (IsPendingKillPending() || !IsValid(this))
			{
				return ECheckInteractResult::None;
			}
			EndVisibleActions(Character, GetInteractAction());
			EndVisibleActions(Character, GetDynamicInteractAction());
			VisibleOverlappingActors.Remove(PlayerState);
		}
	}

	if (Dist <= _InteractRadiusSquared)
	{
		if (!InteractOverlappingActors.Contains(PlayerState))
		{
			//OnInteractOverlapBegin(OtherActor);
			StartInteractableActions(Character, GetInteractAction());
			StartInteractableActions(Character, GetDynamicInteractAction());
			InteractOverlappingActors.Add(PlayerState);
		
		}
		return ECheckInteractResult::InInteract;
	}
	else
	{
		if (InteractOverlappingActors.Contains(PlayerState))
		{
			OnInteractOverlapEnd(OtherActor);
			if (IsPendingKillPending() || !IsValid(this))
			{
				return ECheckInteractResult::None;
			}
			EndInteractableActions(Character, GetInteractAction());
			EndInteractableActions(Character, GetDynamicInteractAction());
			InteractOverlappingActors.Remove(PlayerState);
		}
	}
	return ECheckInteractResult::None;
}

void ANeonItemInteract::OnVisibleOverlapBegin(AActor* OtherActor)
{
	ENetMode AcNetMode = OtherActor->GetNetMode();
	ENetRole AcLocalRole = OtherActor->GetLocalRole();
	if (AcNetMode == ENetMode::NM_DedicatedServer) return;
	if (AcLocalRole == ENetRole::ROLE_SimulatedProxy) return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(OtherActor);
	if (!IsValid(LC))  return;
	if (!LC->IsLocallyControlled()) return;
	if (!CheckVisible(LC)) return;
	ShowItemVisibility(LC);
}

void ANeonItemInteract::OnVisibleOverlapEnd(AActor* OtherActor)
{
	ENetMode AcNetMode = OtherActor->GetNetMode();
	ENetRole AcLocalRole = OtherActor->GetLocalRole();
	if (AcNetMode == ENetMode::NM_DedicatedServer) return;
	if (AcLocalRole == ENetRole::ROLE_SimulatedProxy)  return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(OtherActor);
	if (!IsValid(LC))  return;
	if (!LC->IsLocallyControlled()) return;
	HideItemVisibility(LC);
}

bool ANeonItemInteract::OnInteractOverlapBegin(AActor* OtherActor)
{
	if (IsEmpty()) return false;;
	ENetMode AcNetMode = OtherActor->GetNetMode();
	ENetRole AcLocalRole = OtherActor->GetLocalRole();
	if (AcNetMode == ENetMode::NM_DedicatedServer) return false;;
	if (AcLocalRole == ENetRole::ROLE_SimulatedProxy)  return false;;
	ALyraCharacter* LC = Cast<ALyraCharacter>(OtherActor);
	if (AbleInteractActors.Contains(LC->GetLyraPlayerState())) return false;;
	if (!IsValid(LC)) return false;;
	if (!LC->IsLocallyControlled()) return false;
	ShowItemInteract(LC);
	if (IsFull(LC)) return true;
	if (!CheckInteract(LC)) return false;;
	BindInteractAction(LC);
	return true;
}

void ANeonItemInteract::OnInteractOverlapEnd(AActor* OtherActor)
{
	ENetMode AcNetMode = OtherActor->GetNetMode();
	ENetRole AcLocalRole = OtherActor->GetLocalRole();
	if (AcNetMode == ENetMode::NM_DedicatedServer) return;
	if (AcLocalRole == ENetRole::ROLE_SimulatedProxy)  return;
	if (!OtherActor->IsA<ALyraCharacter>()) return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(OtherActor);
	if (!IsValid(LC))  return;
	if (!LC->IsLocallyControlled()) return;
	HideItemInteract(LC);
	RemoveInteractAction(LC);
}

void ANeonItemInteract::OnInteractInput(ALyraCharacter* Interacter, int64 PUID)
{
	StartInteractActions(Interacter, GetInteractAction());
	StartInteractActions(Interacter, GetDynamicInteractAction());
	if (IsEmpty()) return;
	if (IsCoolDown()) return;
	if (!IsValid(Interacter)) return;
	if(!CheckApplyInteract(Interacter)) return;
	SendGameplayAbilityEvent(Interacter);
}

bool ANeonItemInteract::CheckApplyInteract_Implementation(ALyraCharacter* Interacter)
{
	if (!CheckByExecInteractConditions(Interacter, GetInteractAction()))
	{
		return false;
	}
	if (!CheckByExecInteractConditions(Interacter, GetDynamicInteractAction()))
	{
		return false;
	}
	return true;
}

void ANeonItemInteract::BindInteractAction(ALyraCharacter* LC)
{
	if (!IsValid(LC)) return;
	ULyraInputComponent* IC = Cast<ULyraInputComponent>(LC->InputComponent);
	if (!IsValid(IC)) return;
	ALyraPlayerState* State = LC->GetLyraPlayerState();
	if (!IsValid(State)) return;
	int64 UID = State->GetPlayerUID();
	const FPickupItemTypeIDConfig* PickupItemTypeIDConfig = GetPickupItemTypeIDConfig();
	if (nullptr == PickupItemTypeIDConfig) return;
	if (IC && !IABindHandles.Contains(UID))
	{
		IABindHandles.Add(UID, IC->BindAction(PickupItemTypeIDConfig->InteractInputAction, ETriggerEvent::Triggered, this, &ThisClass::OnInteractInput, LC, UID).GetHandle());
		AbleInteractActors.Add(State);
	}
}

void ANeonItemInteract::RemoveInteractAction(ALyraCharacter* LC)
{
	if (!IsValid(LC)) return;
	ULyraInputComponent* IC = Cast<ULyraInputComponent>(LC->InputComponent);
	if (!IsValid(IC))  return;
	ALyraPlayerState* State = LC->GetLyraPlayerState();
	if (!IsValid(State))  return;
	int64 UID = State->GetPlayerUID();
	if (IC && IABindHandles.Contains(UID))
	{
		IC->RemoveBindingByHandle(IABindHandles[UID]);
		IABindHandles.Remove(UID);
		AbleInteractActors.Remove(State);
	}
}

void ANeonItemInteract::ShowItemVisibility(ALyraCharacter* LC)
{
	ALyraPlayerState* State = LC->GetLyraPlayerState();
	if (!IsValid(State))  return;
	AbleVisibleActors.Add(State);
	ShowItemIcon();
}

void ANeonItemInteract::HideItemVisibility(ALyraCharacter* LC)
{
	ALyraPlayerState* State = LC->GetLyraPlayerState();
	if (!IsValid(State))  return;
	HideItemIcon();
	AbleVisibleActors.Remove(State);
	FreeIndicator();
}

void ANeonItemInteract::ShowItemInteract(ALyraCharacter* LC)
{
	ShowInteractUI();
}

void ANeonItemInteract::HideItemInteract(ALyraCharacter* LC)
{
	HideInteractUI();
}

void ANeonItemInteract::FreeIndicator()
{	//指标的控件放回对象池
	if (Indicator.IsValid())
	{
		Indicator->UnregisterIndicator();
		Indicator = nullptr;
		IndicatorWidget = nullptr;
	}
}

void ANeonItemInteract::CreateIndicatorWidget()
{
	const FPickupItemTypeIDConfig* PickupItemTypeIDConfig = GetPickupItemTypeIDConfig();
	if (nullptr == PickupItemTypeIDConfig) return;
	if (PickupItemTypeIDConfig->IndicatorWidgetClass.IsNull()) return;
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PlayerController)) return;
	ULyraIndicatorManagerComponent* IndicatorManager = ULyraIndicatorManagerComponent::GetComponent(PlayerController);
	if (!IsValid(IndicatorManager)) return;
	if (nullptr == Indicator || !Indicator.IsValid())
	{
		Indicator = NewObject<UIndicatorDescriptor>();
	}
	Indicator->SetIndicatorClass(PickupItemTypeIDConfig->IndicatorWidgetClass);
	Indicator->SetSceneComponent(RootComponent);
	Indicator->SetProjectionMode(EActorCanvasProjectionMode::ComponentBoundingBox);
	Indicator->SetBoundingBoxAnchor(FVector(1.f, 1.f, 1.f));
	Indicator->SetDataObject(this);
	Indicator->SetVAlign(EVerticalAlignment::VAlign_Bottom);
	Indicator->SetAutoRemoveWhenIndicatorComponentIsNull(true);
	Indicator->SetClampToScreen(false);
	Indicator->SetScreenSpaceOffset(PickupItemTypeIDConfig->IndicatorScreenSpaceOffset);
	IndicatorManager->AddIndicator(Indicator.Get());
}

void ANeonItemInteract::OnCreateIndicatorWidget(UUserWidget* Widget)
{
	IndicatorWidget = Widget;
	ACharacter* ChooseCharacter = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (nullptr == ChooseCharacter)
	{
		return;
	}
	APlayerState *PS = ChooseCharacter->GetPlayerState();
	if (nullptr == PS)
	{
		return;
	}
	if (AbleInteractActors.Contains(PS))
	{
		ShowInteractUI();
		return;
	}
	if (AbleVisibleActors.Contains(PS))
	{
		ShowItemIcon();
		return;
	}
}

bool ANeonItemInteract::CheckVisible(APawn* ReceivingPawn)
{
	if (IsCoolDown()) return false;
	return true;
}

bool ANeonItemInteract::IsFull(APawn* ReceivingPawn)
{
	 bool Result = ProcessIsFull(ReceivingPawn);
	 ENetMode TNetMode = GetNetMode();
	 if (TNetMode != ENetMode::NM_DedicatedServer)
	 {
		 UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
		 if (!Result && IsValid(ItemManagerSubsystem))
		 {
			 ItemManagerSubsystem->ExcludeLastInteractActor(this);
		 }
	 }
	 return Result;
}

bool ANeonItemInteract::ProcessIsFull(APawn* ReceivingPawn)
{
	ALyraCharacter* ReceCharacter = Cast<ALyraCharacter>(ReceivingPawn);
	if (!IsValid(ReceCharacter)) return true;
	ULyraInventoryManagerComponent* IMC = ReceCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC)) return true;

	int32 AmountMax = 0;
	int32 CustomItemID = GetID();
	const FTableCfg_Item* ItemConfigPtr = UNeonBlueprintFunctionLibrary::GetFItemConfigByItemID(CustomItemID);
	if (ItemConfigPtr != nullptr)
	{
		AmountMax = ItemConfigPtr->Quantityforsalesss;
	}
	if (AmountMax <= 0) return false;
	int32 CurAmount = IMC->GetTotalItemCountByConfigID(CustomItemID);
	if (CurAmount < AmountMax)  return false;
	return true;
}

bool ANeonItemInteract::IsEmpty()
{
	return RemainingTimes <= 0;
}

bool ANeonItemInteract::CheckInteract_Implementation(ALyraCharacter* ReceivingCharacter)
{
	if (IsCoolDown()) return false;
	if (IsFull(ReceivingCharacter)) return false;
	if (!CheckByInteractConditions(ReceivingCharacter, GetInteractAction()))
	{
		return false;
	}
	if (!CheckByInteractConditions(ReceivingCharacter, GetDynamicInteractAction()))
	{
		return false;
	}
	return true;
}

bool ANeonItemInteract::ServerVerifyInteract(APawn* ReceivingPawn)
{
	float Dist = (ReceivingPawn->GetActorLocation() - GetActorLocation()).SizeSquared2D();

	return Dist <= _InteractRadiusSquared;
}

void ANeonItemInteract::ApplyGiveItem(APawn* ReceivingPawn)
{
	int32 CustomItemID = GetID();
	if (CustomItemID <= 0) return;
	if (IsEmpty()) return;
	if (!ServerVerifyInteract(ReceivingPawn)) return;
	ENetRole AcLocalRole = GetLocalRole();
	if (AcLocalRole != ROLE_Authority) return;
	ALyraCharacter* LyraC = Cast<ALyraCharacter>(ReceivingPawn);
	if (!CheckInteract(LyraC)) return;
	//if (InteractAbility)
	//{
	//	GiveAndUseInteractAbility(LyraC);
	//	return;
	//}

	//if (GiveItem(ReceivingPawn))
	//{
	//	OnGiveItem(ReceivingPawn);
	//}
}

void ANeonItemInteract::OnGiveItem(APawn* ReceivingPawn)
{
	ENetMode AcNetMode = GetNetMode();
	--RemainingTimes;
	if (CacheIsShowCDLoading && CoolDownTime > UE_KINDA_SMALL_NUMBER)
	{
		RemainingCDTime = CoolDownTime;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, RemainingCDTime, this);
		StartInteractTick(StaticClass()->GetFName());
	}

	bool bInteractOverDestory{ true };
	const FPickupItemTypeIDConfig* PickupItemTypeIDConfig = GetPickupItemTypeIDConfig();
	if (nullptr != PickupItemTypeIDConfig)
	{
		bInteractOverDestory = PickupItemTypeIDConfig->IsInteractOverDestory;
	}
	if (RemainingTimes <= 0 && bInteractOverDestory)
	{
		DestroyInteractItem();
	}

	if (AcNetMode != ENetMode::NM_DedicatedServer)
	{
		OnRep_RemainingTimes(RemainingTimes + 1);
		if (CacheIsShowCDLoading && CoolDownTime > UE_KINDA_SMALL_NUMBER) OnRep_RemainingCDTime(0.f);
	}
}

void ANeonItemInteract::NotifyClientAddItem(ALyraCharacter* ReceCharacter, int32 AddItemID, int32 Amount)
{
	if (!IsValid(ReceCharacter)) return;
	OnAddItem(ReceCharacter, AddItemID, Amount);
	ENetMode AcNetMode = GetNetMode();
	if (AcNetMode != ENetMode::NM_DedicatedServer)
	{
		return;
	}
	UNeonBackpackComponent* BackpackC = ReceCharacter->GetBackpackComponent();
	if (!IsValid(BackpackC)) return;
	BackpackC->OnInteractAddItem(ItemInstanceIndex, AddItemID, Amount);
}

void ANeonItemInteract::OnAddItem(ALyraCharacter* ReceCharacter, int32 AddItemID, int32 Amount)
{
	ENetMode AcNetMode = GetNetMode();
	if (AcNetMode != ENetMode::NM_DedicatedServer)
	{
		PlayPickupEffects();
		return;
	}

	
	//if (IsValid(InteractCondition))
	//{
	//	InteractCondition->CollectData(this, ReceCharacter);
	//}
}

void ANeonItemInteract::SetItemPickupVisibility(bool bShouldBeVisible)
{
	ItemMesh->SetVisibility(bShouldBeVisible, true);
}

void ANeonItemInteract::PlayPickupEffects_Implementation()
{

	int32 CustomItemID = GetID();
	FDataRegistryId ItemRegistryId(FName("ItemList"), FName(*FString::FromInt(CustomItemID)));
	if (const FItemData* ItemData = UDataRegistrySubsystem::Get()->GetCachedItem<FItemData>(ItemRegistryId))
	{
		DoPlayPickupEffects(ItemData);
		return;
	}
	TWeakObjectPtr<ANeonItemInteract> WeakThis = MakeWeakObjectPtr(this);
	UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, this](const FDataRegistryAcquireResult& ItemHandle) {
	if (!WeakThis.IsValid()) return;
	if (const FItemData* ItemData = ItemHandle.GetItem<FItemData>())
	{
		WeakThis->DoPlayPickupEffects(ItemData);
	}
	}));
}

void ANeonItemInteract::DoPlayPickupEffects(const FItemData* ItemData)
{
	if (!ItemData->PickedUpSound.IsNull())
	{
		UAkGameplayStatics::PostEvent(ItemData->PickedUpSound.LoadSynchronous(), nullptr, 0, FOnAkPostEventCallback());
	}
	UNiagaraSystem* PickupEffect = GetPickupEffect(ItemData);
	if (PickupEffect != nullptr)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, PickupEffect, ItemMesh->GetComponentLocation());
	}
}

inline void ANeonItemInteract::TickCoolDown(float DeltaTime)
{
	if (RemainingCDTime < 0.f) return;
	ENetMode TNetMode = GetNetMode();
	if (TNetMode != ENetMode::NM_DedicatedServer)
	{
		if (NS_CDLoading && NS_CDLoading->GetAsset())
		{
			NS_CDLoading->SetVariableFloat(CacheCDMaterialProgress, 1.0 - (RemainingCDTime / CoolDownTime));
		}
	}
	RemainingCDTime -= DeltaTime;
	if (RemainingCDTime <= 0.f)
	{
		RemainingCDTime = -1.f;
		EndInteractTick(StaticClass()->GetFName());
		if (TNetMode == ENetMode::NM_DedicatedServer)
		{
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, RemainingCDTime, this);
		}
		else if (TNetMode != NM_Client)
		{
			OnRep_RemainingCDTime(0.f);
		}
	}
}

//void ANeonItemInteract::OnRep_InteractConditionsClass()
//{
//	if (InteractConditionsClass->IsValidLowLevelFast())
//	{
//		SetInteractCondition(InteractConditionsClass);
//	}
//}


void ANeonItemInteract::StartCoolDown()
{
	if (CoolDownTime <= UE_KINDA_SMALL_NUMBER) return;
	HideInteractUI();
	HideItemIcon();
	StartInteractTick(StaticClass()->GetFName());
	if (!NS_CDLoading || !NS_CDLoading->GetAsset()) return;
	NS_CDLoading->Activate(true);
	NS_CDLoading->SetVariableFloat(FName("LifeTime"), RemainingCDTime);
	NS_CDLoading->SetVariableFloat(CacheCDMaterialProgress, 1.0);
}

void ANeonItemInteract::CompleteCoolDown()
{
	EndInteractTick(StaticClass()->GetFName());
	RemainingCDTime = -1.f;
	if (NS_CDLoading && NS_CDLoading->GetAsset()) NS_CDLoading->Deactivate();
	RefreshUIState();
}

bool ANeonItemInteract::IsCoolDown()
{
	if (!CacheIsShowCDLoading) return false;
	if (CoolDownTime <= UE_KINDA_SMALL_NUMBER) return false;
	if (RemainingCDTime <= UE_KINDA_SMALL_NUMBER) return false;
	return true;
}

void ANeonItemInteract::RefreshUIState()
{
	if (IsEmpty()) return;
	for (AActor* OverlappingActor : InteractOverlappingActors)
	{
		if (!IsValid(OverlappingActor))  continue;
		ALyraPlayerState* LPS = Cast<ALyraPlayerState>(OverlappingActor);
		if (!IsValid(LPS)) continue;
		ALyraCharacter* LC = Cast<ALyraCharacter>(LPS->GetPawn());
		if (!IsValid(LC)) continue;
		if (!LC->IsLocallyControlled()) continue;
		ShowItemInteract(LC);
		if (!CheckInteract(LC)) return;
		BindInteractAction(LC);
		return;
	}

	for (AActor* OverlappingActor : VisibleOverlappingActors)
	{
		if (!IsValid(OverlappingActor))  continue;
		ALyraPlayerState* LPS = Cast<ALyraPlayerState>(OverlappingActor);
		if (!IsValid(LPS)) continue;
		ALyraCharacter* LC = Cast<ALyraCharacter>(LPS->GetPawn());
		if (!IsValid(LC)) continue;
		if (LC->IsLocallyControlled())
		{
			if (!CheckVisible(LC)) return;
			ShowItemVisibility(LC);
			return;
		}
	}
}

void ANeonItemInteract::RefreshTriggerInteractState(AActor* OtherActor)
{
	ENetMode AcNetMode = GetNetMode();
	if (AcNetMode == ENetMode::NM_DedicatedServer) return;
	if (!IsValid(OtherActor))  return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(OtherActor);
	if (!IsValid(LC)) return;
	ShowItemInteract(LC);
	if (CheckInteract(LC))
	{
		if (!AbleInteractActors.Contains(LC->GetLyraPlayerState()))
		{
			BindInteractAction(LC);
		}
	}
	else
	{
		if (AbleInteractActors.Contains(LC->GetLyraPlayerState()))
		{
			RemoveInteractAction(LC);
		}
	}
}

void ANeonItemInteract::RefreshTriggerVisibleState(AActor* OtherActor)
{
	ENetMode AcNetMode = GetNetMode();
	if (AcNetMode == ENetMode::NM_DedicatedServer) return;
	if (!IsValid(OtherActor))  return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(OtherActor);
	if (!IsValid(LC)) return;
	if (CheckVisible(LC))
	{
		if (!AbleVisibleActors.Contains(LC->GetLyraPlayerState()))
		{
			ShowItemVisibility(LC);
		}
	}
	else
	{
		if (AbleVisibleActors.Contains(LC->GetLyraPlayerState()))
		{
			HideItemVisibility(LC);
		}
	}
}

int32 ANeonItemInteract::GetDefaultStatFromItemID(const int32 ItemConfigID, FGameplayTag StatTag)
{
	const FItemData* ItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(ItemConfigID);
	if (ItemData)
	{
		const int32* StatPtr = ItemData->InitialItemStats.Find(StatTag);
		if(StatPtr) return *StatPtr;
	}
	return 0;
}

int32 ANeonItemInteract::GetDefaultStatFromFragment(const UInventoryFragment_SetStats* StatFragment, FGameplayTag StatTag)
{
	if (IsValid(StatFragment))
	{
		return StatFragment->GetItemStatByTag(StatTag);
	}
	return 0;
}

void ANeonItemInteract::OnInteractAbilitySuccess(ALyraCharacter* Interacter, ULyraAbilitySystemComponent* LASC, const FGameplayAbilitySpecHandle& Handle)
{
	EndInteractActions(Interacter, GetInteractAction());
	EndInteractActions(Interacter, GetDynamicInteractAction());
	//if (IsEmpty()) return;
	//ENetMode AcNetMode = GetNetMode();
	//ENetRole AcLocalRole = GetLocalRole();
	//if (AcLocalRole != ROLE_Authority) return;
	//if (GiveItem(Interacter))
	//{
	//	OnGiveItem(Interacter);
	//}

	//if (IsValid(LASC))
	//{
	//	LASC->ClearAbility(Handle);
	//}
}

float ANeonItemInteract::GetBorderSize()
{
	if (!IsValid(ItemMesh)) return 10.f;
	return (float)ItemMesh->Bounds.SphereRadius;
}

UItemInteractDataBase* ANeonItemInteract::GetItemInteractData(int64 PlayerUID, int32 ConfigID)
{
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
	if (nullptr == ItemManagerSubsystem)
	{
		return nullptr;
	}
	UItemInteractDataBase* InteractData = ItemManagerSubsystem->GetItemInteractData(PlayerUID, ConfigID);
	if (nullptr != InteractData)
	{
		return InteractData;
	}
	InteractData = NewObject<UItemInteractDataBase>();
	return InteractData;
}

void ANeonItemInteract::StartInteractTick(const FName& ClassName)
{
	if (!HasTickClass.Contains(ClassName))
	{
		this->SetActorTickEnabled(true);
		HasTickClass.Add(ClassName);
	}
}

void ANeonItemInteract::EndInteractTick(const FName& ClassName)
{
	if (!IsThisCanEndTick())
	{
		return;
	}

	HasTickClass.Remove(ClassName);
	if (HasTickClass.Num() == 0)
	{
		this->SetActorTickEnabled(false);
	}
}

bool ANeonItemInteract::IsThisClassTick(const FName& ClassName)
{
	return HasTickClass.Contains(ClassName);
}

bool ANeonItemInteract::IsThisCanEndTick()
{
	if (FallTime > 0.f)
	{
		return false;
	}
	if (RemainingCDTime > 0.f)
	{
		return false;
	}
	return true;
}

void ANeonItemInteract::SetEndTickData()
{
	FallTime = -1.f;
	RemainingCDTime = -1.f;
}

int32 ANeonItemInteract::GetItemAmount(int32 ExpAmount)
{
	const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>();
	if (!IsValid(ItemGlobalGameSetting))
	{
		return ExpAmount;
	}

	float Value = -1;
	if (LoadItemData(ItemGlobalGameSetting->ItemTag_PickUp_CoverAmount, Value))
	{
		return int32(Value+0.5f);
	}
	return ExpAmount;
}

void ANeonItemInteract::SetRemainingTimes(int32 value)
{
	RemainingTimes = value;
}

UInteractActions* ANeonItemInteract::GetInteractAction()
{
	const FPickupItemTypeIDConfig* PickupItemTypeIDConfig = GetPickupItemTypeIDConfig();
	if (nullptr == PickupItemTypeIDConfig)
	{
		return nullptr;
	}

	if (PickupItemTypeIDConfig->InteractActionConfigID < 0)
	{
		return nullptr;
	}
	if (InteractActionsWeakPtr.IsValid())
	{
		return InteractActionsWeakPtr.Get();
	}

	UInteractActions* Actions = UNeonBlueprintFunctionLibrary::GetInteractActions(this, PickupItemTypeIDConfig->InteractActionConfigID);
	if (nullptr == Actions)
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("ANeonItemInteract::GetInteractAction InteractActions Is Null!!!! ActionID :: %d"), PickupItemTypeIDConfig->InteractActionConfigID);
		return nullptr;
	}
	InteractActionsWeakPtr = MakeWeakObjectPtr(Actions);
	return Actions;
}

UInteractActions* ANeonItemInteract::GetDynamicInteractAction()
{
	if (DynamicInteractActionID < 0)
	{
		return nullptr;
	}
	if (DynamicInteractActionsWeakPtr.IsValid())
	{
		return DynamicInteractActionsWeakPtr.Get();
	}

	UInteractActions* Actions = UNeonBlueprintFunctionLibrary::GetInteractActions(this, DynamicInteractActionID);
	if (nullptr == Actions)
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("ANeonItemInteract::GetInteractAction InteractActions Is Null!!!! ActionID :: %d"), DynamicInteractActionID);
		return nullptr;
	}
	DynamicInteractActionsWeakPtr = MakeWeakObjectPtr(Actions);
	return Actions;
}

void ANeonItemInteract::DoThrowAwayData_Implementation(ULyraInventoryItemInstance* ThrowItemInstance)
{
	if (nullptr == ThrowItemInstance)
	{
		return;
	}
	SetSaveItemStats(ThrowItemInstance->GetItemAllStatTags());
	SaveItemInstData(ThrowItemInstance);
}

void ANeonItemInteract::SaveItemData(const FGameplayTag& tag, float value)
{
	SaveDynamicDatas.Add(tag, value);
}

bool ANeonItemInteract::LoadItemData(const FGameplayTag& tag, float& value)
{
	float* res = SaveDynamicDatas.Find(tag);
	if (nullptr == res) return false;
	value = *res;
	return true;
}

void ANeonItemInteract::SetSaveItemStats(const TMap<FGameplayTag, int32>& ItemStats)
{
	SaveItemStats = ItemStats;
}

void ANeonItemInteract::ReloadItemStats(ULyraInventoryItemInstance* ItemInstance)
{
	if (nullptr == ItemInstance) return;

	if (SaveItemStats.IsEmpty()) return;
	
	for (const auto &i: SaveItemStats)
	{
		int32 DValue = i.Value;
		//if (ItemInstance->HasStatTag(i.Key))
		//{
		int32 SValue = ItemInstance->GetStatTagStackCount(i.Key);
		DValue = DValue - SValue;
		//}

		ItemInstance->AddStatTagStack(i.Key, DValue);
	}
}

void ANeonItemInteract::SendGameplayAbilityEvent(ALyraCharacter* Interacter)
{
	UAbilitySystemComponent* AbilitySystem = Interacter->GetAbilitySystemComponent();
	if (!IsValid(AbilitySystem))
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ANeonItemInteract::SendGameplayAbilityEvent AbilitySystemComponent Is Null!!!!"));
		return;
	}

	const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>();

	if (nullptr == ItemGlobalGameSetting)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ANeonItemInteract::SendGameplayAbilityEvent ItemGlobalGameSetting Is Null!!!!"));
		return;
	}
	FGameplayEventData NewEventData;
	FGameplayAbilityTargetDataHandle TargetData = FGameplayAbilityTargetData_Interact::MakeTargetDataHandle(EInteractType::InteractItem, GetID(), ItemInstanceIndex, GetInteractAbilityID());
	NewEventData.TargetData = TargetData;
	AbilitySystem->HandleGameplayEvent(ItemGlobalGameSetting->TriggerTag_Interact_Base, &NewEventData);
}

void ANeonItemInteract::SaveItemInstData_Implementation(ULyraInventoryItemInstance* ItemInstance)
{
	if (nullptr == ItemInstance) return;

	const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>();
	if (nullptr == ItemGlobalGameSetting)
	{
		return;
	}
	SaveItemData(ItemGlobalGameSetting->ItemTag_Durability, ItemInstance->GetDuraitity());
}

void ANeonItemInteract::SetItemInstData_Implementation(ULyraInventoryItemInstance* ItemInstance)
{
	if (nullptr == ItemInstance) return;

	const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>();
	if (nullptr == ItemGlobalGameSetting)
	{
		return;
	}
	float CurfDurability;
	bool Result = LoadItemData(ItemGlobalGameSetting->ItemTag_Durability, CurfDurability);
	if (Result)
	{
		ItemInstance->SetDuraitity(FMath::RoundToInt(CurfDurability));
	}
}

void ANeonItemInteract::DestroyInteractItem()
{
	if (IsValid(ItemMesh))
	{
		ItemMesh->DestroyComponent();
	}
	
	this->Destroy();
}


void ANeonItemInteract::SetCustomID(const int32& Value)
{
	if (CustomID == Value)
	{
		return;
	}
	if (ItemID > 0 || CustomID > 0)
	{
		DoClearActions(GetInteractAction());
	}
	CustomID = Value;
	LoadCustomResources();
	InitActions(GetInteractAction());
	//ENetMode AcNetMode = GetNetMode();
	//if (AcNetMode != ENetMode::NM_DedicatedServer)
	//{
	//	OnRep_CustomID(true);
	//}
}

void ANeonItemInteract::SetDynamicInteractActionID(const int32& Value)
{
	if (DynamicInteractActionID == Value)
	{
		return;
	}
	if (DynamicInteractActionID > 0)
	{
		DoClearActions(GetDynamicInteractAction());
	}
	DynamicInteractActionsWeakPtr.Reset();
	DynamicInteractActionID = Value;
	InitActions(GetInteractAction());
}

void ANeonItemInteract::SetGround()
{
	UWorld* World = GetWorld();
	if (World == nullptr) return;

	const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>();
	if (!IsValid(ItemGlobalGameSetting))
	{
		return;
	}

	FVector Start = GetActorLocation();
	FHitResult HitResult;
	FCollisionObjectQueryParams ObjectTypes(ItemGlobalGameSetting->ItemGround0bjectTypeQueries);
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	//ObjectTypes.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldStatic);
	//ObjectTypes.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);
	World->LineTraceSingleByObjectType(HitResult, Start + FVector(0.f, 0.f, 100.f), Start - FVector(0.f, 0.f, 2000.f), ObjectTypes, QueryParams);

	//DrawDebugLine(GetWorld(), Start, HitResult.ImpactPoint, FColor::Green, false, 20.f);
	//DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, 10.f, 12, FColor::Red, false, 20.f, 1, 2.f);
	if (HitResult.bBlockingHit)
	{
		SetActorLocation(HitResult.ImpactPoint);
	}
}

void ANeonItemInteract::SetCanFallData()
{
	IsFalling = true;
	StartInteractTick(StaticClass()->GetFName());
	ENetMode TNetMode = GetNetMode();
	if (TNetMode == ENetMode::NM_DedicatedServer) return;
	FallHVelocity = (ProjectileToPosData.FallPosition - StartFallPosition) / FallTime;
	FallHVelocity.Z = 0;
	StartSimulationFall();
}

float ANeonItemInteract::CalculateFallTime(const FVector& StartPoint, const FVector& EndPoint, float GravityScaleValue, float InitVelocityZ)
{
	
	float a{ 980.f };
	a *= GravityScaleValue;
	float h = EndPoint.Z - StartPoint.Z;
	float Detal = InitVelocityZ * InitVelocityZ - 2 * a * h;
	if (Detal <= 0.f)
	{
		return -1.f;
	}
	float SqrtDetal = FMath::Sqrt(Detal);
	
	float t1 = (InitVelocityZ + SqrtDetal) / a;
	float t2 = (InitVelocityZ - SqrtDetal) / a;
	if (t1 > 0.f)
	{
		return t1;
	}
	else if (t2 > 0.f)
	{
		return t2;
	}
	return -1.f;
}

inline void ANeonItemInteract::TickFallTime(float DeltaTime)
{
	ENetMode TNetMode = GetNetMode();
	if (FallTime < 0.f) return;
	CumeFallTime += DeltaTime;
	if (TNetMode != ENetMode::NM_DedicatedServer)
	{
		TickSimulationFall(DeltaTime);
	}
	if (CumeFallTime >= FallTime)
	{
		this->CompletFall();
	}
}

inline void ANeonItemInteract::TickSimulationFall(float DeltaTime)
{
	float CurGravity = ProjectileToPosData.GravityScale * -980.f;
	FVector FallingPos = FVector(
		StartFallPosition.X+ FallHVelocity.X* CumeFallTime, 
		StartFallPosition.Y + FallHVelocity.Y * CumeFallTime, 
		StartFallPosition.Z + ProjectileToPosData.InitVelocityZ * CumeFallTime +0.5 * CurGravity * CumeFallTime * CumeFallTime);
	
	FRotator FallingDir = FMath::Lerp(StartFallDir, ProjectileToPosData.FallDir, CumeFallTime / FallTime);
	SetActorLocationAndRotation(FallingPos, FallingDir);
}

void ANeonItemInteract::CompletFall()
{
	if(GetNetMode() == ENetMode::NM_DedicatedServer)
	{
		SetReplicateMovement(true);
	}
	else
	{
		EndSimulationFall();
	}
	SetActorLocationAndRotation(ProjectileToPosData.FallPosition, ProjectileToPosData.FallDir);
	ProjectileToPosData.FallPosition = FVector::ZeroVector;
	ProjectileToPosData.FallDir = FRotator::ZeroRotator;
	ProjectileToPosData.GravityScale = 0.f;
	StartFallPosition = FVector::ZeroVector;
	StartFallDir = FRotator::ZeroRotator;
	FallHVelocity = FVector::ZeroVector;
	CumeFallTime = 0.f;
	FallTime = -1;
	EndInteractTick(StaticClass()->GetFName());
	IsFalling = false;
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
	if (nullptr != ItemManagerSubsystem)
	{
		ItemManagerSubsystem->UpdateItemInstsGrid(ItemInstanceIndex, this, StartFallPosition);
	}
}

void ANeonItemInteract::ProjectileToPos(const FVector& Pos, const FRotator& Dir, float GravityScaleValue, float InitVelocityZ )
{
	if (IsFalling) return;
	StartFallPosition = GetActorLocation();
	StartFallDir = GetActorRotation();
	ProjectileToPosData.FallPosition = Pos;
	ProjectileToPosData.FallDir = Dir;
	ProjectileToPosData.InitVelocityZ = InitVelocityZ;
	ProjectileToPosData.GravityScale = GravityScaleValue;
	FallTime = CalculateFallTime(GetActorLocation(), Pos, GravityScaleValue, InitVelocityZ);
	if (FallTime <= 0.f) return;
	SetReplicateMovement(false);
	SetCanFallData();
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ProjectileToPosData, this);
}

void ANeonItemInteract::InitProjectileToPosData()
{
	if (IsFalling) return;
	StartFallPosition = GetActorLocation();
	StartFallDir = GetActorRotation();
	FallTime = CalculateFallTime(StartFallPosition, ProjectileToPosData.FallPosition, ProjectileToPosData.GravityScale, ProjectileToPosData.InitVelocityZ);
	if (FallTime <= 0.f) return;
	SetCanFallData();
}

bool ANeonItemInteract::CheckReadyBeInteract()
{
	if (!IsReadyBeInteract)
	{
		return false;
	}

	if(IsFalling)
	{
		return false;
	}
	return true;
}

void ANeonItemInteract::InitActions(UInteractActions* InteractActions)
{
	if (nullptr == InteractActions)
	{
		return;
	}
	InteractActions->Init(this);
}

void ANeonItemInteract::StartVisibleActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions)
{
	if (nullptr == InteractActions)
	{
		return;
	}
	InteractActions->StartVisibleAction(this, ReceivingCharacter);
}

void ANeonItemInteract::EndVisibleActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions)
{
	if (nullptr == InteractActions)
	{
		return;
	}
	InteractActions->EndVisibleAction(this, ReceivingCharacter);
}

void ANeonItemInteract::StartInteractableActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions)
{
	if (nullptr == InteractActions)
	{
		return;
	}
	InteractActions->StartInteractableAction(this, ReceivingCharacter);
}

void ANeonItemInteract::EndInteractableActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions)
{
	if (nullptr == InteractActions)
	{
		return;
	}
	InteractActions->EndInteractableAction(this, ReceivingCharacter);
}

void ANeonItemInteract::CollectConditionsData(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions)
{
	if (nullptr == InteractActions)
	{
		return;
	}
	InteractActions->CollectData(this, ReceivingCharacter);
}

bool ANeonItemInteract::CheckByInteractConditions(ALyraCharacter *ReceivingCharacter, UInteractActions* InteractActions)
{
	if (nullptr == InteractActions)
	{
		return true;
	}
	return InteractActions->VerifyCondition(this, ReceivingCharacter);
}

bool ANeonItemInteract::CheckByExecInteractConditions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions)
{
	if (nullptr == InteractActions)
	{
		return true;
	}
	return InteractActions->VerifyExecCondition(this, ReceivingCharacter);
}

void ANeonItemInteract::StartInteractActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions)
{
	if (nullptr == InteractActions)
	{
		return;
	}
	InteractActions->StartInteractAction(this, ReceivingCharacter);
}

void ANeonItemInteract::EndInteractActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions)
{
	if (nullptr == InteractActions)
	{
		return;
	}
	InteractActions->EndInteractAction(this, ReceivingCharacter);
}

void ANeonItemInteract::DoEndActions(UInteractActions* InteractActions)
{
	if (nullptr == InteractActions)
	{
		return;
	}
	InteractActions->DoEnd(this);
}

void ANeonItemInteract::DoClearActions(UInteractActions* InteractActions)
{
	if (nullptr == InteractActions)
	{
		return;
	}
	InteractActions->DoClear(this);
}

void ANeonItemInteract::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, CustomID);
	DOREPLIFETIME(ThisClass, DynamicInteractActionID);
	DOREPLIFETIME(ThisClass, RemainingTimes);

	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, RemainingCDTime, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ProjectileToPosData, SharedParams);
}

void ANeonItemInteract::OnRep_CustomID(const int32& OldValue)
{
	ConstructionCustomComponents();
	if (ItemID > 0)
	{
		DoClearActions(GetInteractAction());
	}
	LoadCustomResources();
	InitActions(GetInteractAction());
	OnRep_CustomIDAs(OldValue);
}

void ANeonItemInteract::OnRep_DynamicInteractActionID(const int32& OldValue)
{
	if (DynamicInteractActionID > 0)
	{
		DoClearActions(DynamicInteractActionsWeakPtr.Get());
	}
	DynamicInteractActionsWeakPtr.Reset();
	InitActions(GetDynamicInteractAction());
}

void ANeonItemInteract::OnRep_RemainingTimes(const int32& OldValue)
{
	if (!IsEmpty())
	{
		return;
	}

	bool bPickupHideItemMesh{ true };
	const FPickupItemTypeIDConfig* PickupItemTypeIDConfig = GetPickupItemTypeIDConfig();
	if (nullptr != PickupItemTypeIDConfig)
	{
		bPickupHideItemMesh = PickupItemTypeIDConfig->IsPickupHideItemMesh;
	}
	if (bPickupHideItemMesh)
	{
		SetItemPickupVisibility(false);
	}
}

void ANeonItemInteract::OnRep_RemainingCDTime(const float& OldValue)
{
	if (!CacheIsShowCDLoading) return;
	if (CoolDownTime <= UE_KINDA_SMALL_NUMBER) return;
	if (NS_CDLoading && !NS_CDLoading->IsActive() && RemainingCDTime > UE_KINDA_SMALL_NUMBER)
	{
		StartCoolDown();
	}
	if (NS_CDLoading && NS_CDLoading->IsActive() && RemainingCDTime < UE_KINDA_SMALL_NUMBER)
	{
		CompleteCoolDown();
	}
}

void ANeonItemInteract::OnRep_ProjectileToPosData(const FProjectileToPosData& OldValue)
{
	if (OldValue.GravityScale < 0.f && ProjectileToPosData.GravityScale > 0.f)
	{
		InitProjectileToPosData();
	}
}

#pragma region Config
void ANeonItemInteract::LoadCustomResources()
{
	if (GetID() < 0) return;
	UpdatePickupItemTypeIDData();
	const FPickupItemTypeIDConfig* PickupItemTypeIDConfig = GetPickupItemTypeIDConfig();
	if (nullptr == PickupItemTypeIDConfig) return;
	RemainingTimes = PickupItemTypeIDConfig->InteractTimes;
	_CacheVisibleRadius = PickupItemTypeIDConfig->VisibleRadius;
	_VisibleRadiusSquared = _CacheVisibleRadius *_CacheVisibleRadius;
	_InteractRadiusSquared = PickupItemTypeIDConfig->InteractRadius * PickupItemTypeIDConfig->InteractRadius;
	CacheCDMaterialProgress = PickupItemTypeIDConfig->CDMaterialProgress;
	CacheIsShowCDLoading = PickupItemTypeIDConfig->IsShowCDLoading;
	const FItemData* ItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(GetID());
	if (nullptr == ItemData)
	{
		return;
	}
	CoolDownTime = ItemData->SpawnCoolDownSeconds;
	FStreamableManager& StreamableManager = UAssetManager::GetStreamableManager();
	//StreamableManager.RequestAsyncLoad(ItemData->DisplayMesh.ToSoftObjectPath());
	StreamableManager.RequestAsyncLoad(ItemData->InventoryItemDefinition.ToSoftObjectPath());
	StreamableManager.RequestAsyncLoad(ItemData->PickedUpSound.ToSoftObjectPath());
	StreamableManager.RequestAsyncLoad(ItemData->PickedUpEffect.ToSoftObjectPath());
	//StreamableManager.RequestAsyncLoad(PickupItemTypeIDConfig->PickupItemClass.ToSoftObjectPath());
}

UStaticMesh* ANeonItemInteract::GetDisplayMesh(const FItemData* ItemData)
{
	UStaticMesh* DisplayMeshPtr = ItemData->DisplayMesh.LoadSynchronous();
	if (nullptr == DisplayMeshPtr)
	{
		return nullptr;
	}
	return DisplayMeshPtr;
}

UNiagaraSystem* ANeonItemInteract::GetPickupEffect(const FItemData* ItemData)
{
	UNiagaraSystem* PickupEffectPtr = ItemData->PickedUpEffect.LoadSynchronous();
	if (nullptr == PickupEffectPtr)
	{
		return nullptr;
	}
	return PickupEffectPtr;
}
UNiagaraSystem* ANeonItemInteract::GetCDLoadingEffect()
{
	const FPickupItemTypeIDConfig* PickupItemTypeIDConfig = GetPickupItemTypeIDConfig();
	UNiagaraSystem* CDLoadingEffect = PickupItemTypeIDConfig->CDLoadingAsset.LoadSynchronous();
	if (nullptr == CDLoadingEffect)
	{
		return nullptr;
	}
	return CDLoadingEffect;
}
const FPickupItemTypeIDConfig* ANeonItemInteract::GetPickupItemTypeIDConfig()
{
	if (nullptr != CachePickupItemTypeIDConfig)
	{
		return CachePickupItemTypeIDConfig;
	}
	if (GetID() <= 0)
	{
		return nullptr;
	}
	UpdatePickupItemTypeIDConfig();
	return CachePickupItemTypeIDConfig;
}
void ANeonItemInteract::UpdatePickupItemTypeIDConfig()
{
	const FItemData* ItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(GetID());
	if (nullptr == ItemData)
	{
		return;
	}
	UDTAccessSystem* DTAccessSystem = UDTAccessSystem::Get();
	if (nullptr == DTAccessSystem) return;
	CachePickupItemTypeIDConfig = DTAccessSystem->FindRow<FPickupItemTypeIDConfig>(
		TEXT("PickupItemTypeIDConfig"), FName(FString::FromInt(ItemData->PickupItemTypeID)));
	if (nullptr == CachePickupItemTypeIDConfig)
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("ANeonItemInteract::UpdatePickupItemTypeIDConfig not has FPickupItemTypeIDConfig PickupItemTypeID: %d"), ItemData->PickupItemTypeID);
		return;
	}
}
#pragma endregion

#pragma region CacheData
int32 ANeonItemInteract::GetCachePickupItemTypeID()
{
	if (CachePickupItemTypeID > 0)
	{
		return CachePickupItemTypeID;
	}
	if (GetID() <= 0)
	{
		return -1;
	}
	const FItemData* ItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(GetID());
	if (nullptr == ItemData) return -1;
	CachePickupItemTypeID = ItemData->PickupItemTypeID;
	return CachePickupItemTypeID;
}

void ANeonItemInteract::UpdatePickupItemTypeIDData()
{
	if (GetID() <= 0)
	{
		return;
	}
	int32 PickupItemTypeID = GetCachePickupItemTypeID();
	if (PickupItemTypeID < 0)
	{
		return;
	}
	const FPickupItemTypeIDConfig* PickupItemTypeIDConfig = GetPickupItemTypeIDConfig();
	if (nullptr == PickupItemTypeIDConfig) return;
	CacheInteractAbilityID = PickupItemTypeIDConfig->InteractAbilityID;
	CacheInteractActionConfigID = PickupItemTypeIDConfig->InteractActionConfigID;
}

int32 ANeonItemInteract::GetInteractAbilityID()
{
	if (CacheInteractAbilityID > 0)
	{
		return CacheInteractAbilityID;
	}
	UpdatePickupItemTypeIDData();
	return CacheInteractAbilityID;
}

int32 ANeonItemInteract::GetInteractActionConfigID()
{
	if (CacheInteractActionConfigID > 0)
	{
		return CacheInteractActionConfigID;
	}
	UpdatePickupItemTypeIDData();
	return CacheInteractActionConfigID;
}
#pragma endregion