#include "NeonTrainBase.h"
#include "DataRegistrySubsystem.h"
#include "NeonTrainCarriageBase.h"
#include "NeonUltimateLaunchPolicyBase.h"
#include "NeonUltimateTrainMoveComponent.h"
#include "UltimateLaunchInstanceBase.h"
#include "Character/LyraCharacter.h"
#include "Engine/ActorChannel.h"
#include "Engine/PackageMapClient.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/LyraPlayerState.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "TrainCamera/NeonMissileCameraRig.h"

TSubclassOf<AActor> FTrainCarriageItem::GetTrainCarriageActorClass() const
{
	FDataRegistryId RegistryId("UltimateSkillData", FName(FString::FromInt(SkillID)));
	if (const FNeonUltimateSkillData* NeonUltimateSkillData = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonUltimateSkillData>(RegistryId))
	{
		return NeonUltimateSkillData->TrainCarriageActorClass;
	}
	return nullptr;
}

UUltimateTrainCameraConfig* FTrainCarriageItem::GetOverrideCameraConfig() const
{
	FDataRegistryId RegistryId("UltimateSkillData", FName(FString::FromInt(SkillID)));
	if (const FNeonUltimateSkillData* NeonUltimateSkillData = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonUltimateSkillData>(RegistryId))
	{
		return NeonUltimateSkillData->OverrideCameraAnim.LoadSynchronous();
	}
	return nullptr;
}

void FTrainCarriageArray::PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize)
{
	for (const int32 Index : AddedIndices)
	{
		if (Items.IsValidIndex(Index))
		{
			const FTrainCarriageItem& AddedItem = Items[Index];
			CarriageChildActorMap.Add(AddedItem.PlayerUID, AddedItem.GetTrainCarriageActorClass());
			OnItemReplicated.Broadcast(AddedItem.PlayerUID, AddedItem.SkillID);
		}
	}
}

void FTrainCarriageArray::PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize)
{
	for (int32 Index : RemovedIndices)
	{
		if (Items.IsValidIndex(Index))
		{
			const FTrainCarriageItem& RemovedItem = Items[Index];
			CarriageChildActorMap.Remove(RemovedItem.PlayerUID);
		}
	}
}

void FTrainCarriageArray::PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize)
{
	for (int32 Index : ChangedIndices)
	{
		// 确保索引有效
		if (Items.IsValidIndex(Index))
		{
			const FTrainCarriageItem& ChangedItem = Items[Index];
			CarriageChildActorMap[ChangedItem.PlayerUID] = ChangedItem.GetTrainCarriageActorClass();
			OnItemReplicated.Broadcast(ChangedItem.PlayerUID, ChangedItem.SkillID);
		}
	}
}

bool FTrainLaunchPolicyInstanceHandle::HandleIsValid() const
{
	if (TrainBase.IsValid())
	{
		if (const FTrainLaunchPolicyItem* FindInstance = TrainBase->GetTrainLaunchPolicyContainer()->FindItemByHandle(*this))
		{
			return FindInstance->GetInstance()->GetCurrentPolicyState() != EUltimateLaunchPolicyStateType::Completed && FindInstance->GetInstance()->GetCurrentPolicyState() != EUltimateLaunchPolicyStateType::None;
		}
	}
	return false;
}

const FTrainLaunchPolicyItem* FTrainLaunchPolicyInstanceHandle::GetInstanceItem() const
{
	if (HandleIsValid())
	{
		return TrainBase->GetTrainLaunchPolicyContainer()->FindItemByHandle(*this);
	}
	return nullptr;
}

void FTrainLaunchPolicyContainer::CreateORGetIdlePolicyInstance(int64 PlayerID, int32 SkillID,TSubclassOf<UNeonUltimateLaunchPolicyBase> TemplatePolicyClass, UNeonUltimateLaunchPolicyBase*& OutNewInstancePtr)
{
	if (!TemplatePolicyClass)
	{
		return;
	}
	for (auto ItemData = PolicyItems.CreateIterator(); ItemData; ++ItemData)
	{
		if (ItemData->GetInstance()->GetClass() == TemplatePolicyClass && (ItemData->GetInstance()->GetCurrentPolicyState() == EUltimateLaunchPolicyStateType::None))
		{
			OutNewInstancePtr = ItemData->GetInstance();
			OutNewInstancePtr->SetActiveCount(OutNewInstancePtr->ActiveCount++);
			//return FTrainLaunchPolicyInstanceHandle(GetItemCurrentKey(*ItemData),GetOwnerTrainBase());
		}
	}
	CurrentDynamicID++;
	UNeonUltimateLaunchPolicyBase* OutInstance = NewObject<UNeonUltimateLaunchPolicyBase>(GetOwnerTrainBase(),TemplatePolicyClass);
	OutInstance->SetActiveCount(1);
	OutInstance->SetDynamicID(CurrentDynamicID);
	OutNewInstancePtr = OutInstance;
	
	//return FTrainLaunchPolicyInstanceHandle(GetItemCurrentKey(NewItemData),GetOwnerTrainBase());
}

void FTrainLaunchPolicyContainer::RegisterPolicyInstance(UNeonUltimateLaunchPolicyBase* Instance)
{
	PolicyItems.AddUnique(FTrainLaunchPolicyItem(Instance));
	if (IsValid(GetOwnerTrainBase()))
	{
		GetOwnerTrainBase()->OnUltimateLaunchPolicyRegister.Broadcast(Instance);
	}
	for (auto CacheItem = WaitConfigCache.CreateIterator(); CacheItem; ++CacheItem)
	{
		if (CacheItem->LaunchInstance.IsValid() && CacheItem->PolicyInstanceHandle == Instance->GetPolicyInstanceHandle())
		{
			RegisterLaunchInstance(CacheItem->PolicyInstanceHandle,CacheItem->LaunchInstance.Get());
		}
		CacheItem.RemoveCurrent();
	}
}

void FTrainLaunchPolicyContainer::RegisterLaunchInstance(FTrainLaunchPolicyInstanceHandle PolicyHandle, AUltimateLaunchInstanceBase* LaunchInstance)
{
	if (!LaunchInstance)
	{
		return;
	}
	if (PolicyHandle.GetInstanceItem() && PolicyHandle.GetInstanceItem()->GetInstance())
	{
		PolicyHandle.GetInstanceItem()->GetInstance()->AddNewLaunchInstance(LaunchInstance,LaunchInstance->GetLaunchIndex());
	}
	else
	{
		FTrainLaunchInstanceRegisterCache CacheItem(PolicyHandle,LaunchInstance);
		WaitConfigCache.AddUnique(CacheItem);
	}
}

ANeonTrainBase* FTrainLaunchPolicyContainer::GetOwnerTrainBase() const
{
	return OwnerTrainBase.Get();
}

uint8 FTrainLaunchPolicyContainer::GetItemCurrentKey(const FTrainLaunchPolicyItem& ItemData) const
{
	if (IsValid(ItemData.PolicyInstance))
	{
		return HashCombine( ItemData.GetInstance()->GetDynamicID(),ItemData.GetInstance()->GetActiveCount());
	}
	return -1;
}

uint8 FTrainLaunchPolicyContainer::GetInstanceCurrentKey(const UNeonUltimateLaunchPolicyBase* PolicyInstance) const
{
	if (IsValid(PolicyInstance))
	{
		return HashCombine( PolicyInstance->GetDynamicID(),PolicyInstance->GetActiveCount());
	}
	return -1;
}

const FTrainLaunchPolicyItem* FTrainLaunchPolicyContainer::FindItemByHandle(const FTrainLaunchPolicyInstanceHandle& InstanceHandle)
{
	for (FTrainLaunchPolicyItem& Item:PolicyItems)
	{
		if (GetItemCurrentKey(Item) == InstanceHandle.GetKey())
		{
			return &Item;
		}
	}
	return nullptr;
}

FTrainLaunchPolicyInstanceHandle FTrainLaunchPolicyContainer::GetHandleForPolicyInstance(const UNeonUltimateLaunchPolicyBase* LaunchInstance) const
{
	for (FTrainLaunchPolicyItem Item:PolicyItems)
	{
		if (LaunchInstance == Item.GetInstance())
		{
			return FTrainLaunchPolicyInstanceHandle(GetItemCurrentKey(Item),GetOwnerTrainBase());
		}
	}
	return FTrainLaunchPolicyInstanceHandle();
}

void FTrainLaunchPolicyContainer::TickPolicy(float DeltaTime)
{
	for (auto Item= PolicyItems.CreateIterator(); Item; ++Item)
	{
		if (Item->GetInstance()->CanTick() && Item->GetInstance()->GetCurrentPolicyState() != EUltimateLaunchPolicyStateType::None)
		{
			Item->GetInstance()->Tick(DeltaTime);
		}
	}
}

ANeonTrainBase::ANeonTrainBase()
{
	// 同步数据
	bReplicates = true;
	bAlwaysRelevant = true;
	
	UltimateTrainMoveComponent = CreateDefaultSubobject<UNeonUltimateTrainMoveComponent>("UltimateTrainMoveComponent");
}

void ANeonTrainBase::PreInitializeComponents()
{
	Super::PreInitializeComponents();

	InitializeCarriages();
	TrainCarriageArray.OnItemReplicated.AddDynamic(this, &ThisClass::OnTrainCarriageReplicated);
}

void ANeonTrainBase::BeginPlay()
{
	Super::BeginPlay();
	
	//Init
	TrainLaunchPolicyContainer.Init(this);
	
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.RegisterListener(FGameplayTag::RequestGameplayTag(ULTIMATEPOLICYSTATECHANGEEVENTTAG),this,&ThisClass::OnAnyPolicyStateChange);
	
	
	TArray<UPrimitiveComponent*> AllChildComponents;
	GetComponents<UPrimitiveComponent>(AllChildComponents,true);
	for (UPrimitiveComponent* Component : AllChildComponents)
	{
		if (Component)
		{
			Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Component->SetGenerateOverlapEvents(false);
		}
	}
	InitializeCarriages();
}

void ANeonTrainBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ANeonTrainBase::InitializeCarriages()
{
	if (IsInitCarriage)
	{
		return;		
	}
	CarriagesInstance.AddDefaulted(5);
	if (TrainHeadClass)
	{
		FActorSpawnParameters SpawnInfo;
		SpawnInfo.Owner = this;
		SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				
		if (ANeonTrainCarriageBase* NewCarriageInstance = GetWorld()->SpawnActor<ANeonTrainCarriageBase>(TrainHeadClass,SpawnInfo))
		{
			//服务器不需要加载其他资源，通过ID传递，按需取用
			NewCarriageInstance->UpdateTrainCarriageData(-1,-1);
			CarriagesInstance[0] = NewCarriageInstance;
		}
	}
	if (TrainCarriageDefaultClass)
	{
		for (int CarriagesIndex = 1; CarriagesIndex < CarriagesInstance.Num(); CarriagesIndex++)
		{
			FActorSpawnParameters SpawnInfo;
			SpawnInfo.Owner = this;
			SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (ANeonTrainCarriageBase* NewCarriageInstance = GetWorld()->SpawnActor<ANeonTrainCarriageBase>(TrainCarriageDefaultClass,SpawnInfo))
			{
				NewCarriageInstance->SetActorTransform(GetActorTransform()); 
				//服务器不需要加载其他资源，通过ID传递，按需取用
				NewCarriageInstance->UpdateTrainCarriageData(-1,-1);
				CarriagesInstance[CarriagesIndex] = NewCarriageInstance;
			}
		}
	}
	IsInitCarriage = true;
}

ANeonTrainCarriageBase* ANeonTrainBase::GetTrainCarriageInst(int64 PlayerUID) const
{
	for (auto Actor : CarriagesInstance)
	{
		if (Actor)
		{
			if (Actor->GetCarriagePlayerUID() == PlayerUID)
			{
				return Actor;
			}
		}
	}
	return nullptr;
}

int32 ANeonTrainBase::GetTrainCarriageIndex(int64 PlayerUID) const
{
	for (auto Actor = CarriagesInstance.CreateConstIterator(); Actor; ++Actor)
	{
		if (ANeonTrainCarriageBase* TrainCarriage = Cast<ANeonTrainCarriageBase>(Actor->Get()))
		{
			if (TrainCarriage->GetCarriagePlayerUID() == PlayerUID)
			{
				return Actor.GetIndex();
			}
		}
	}
	return -1;
}

ANeonTrainCarriageBase* ANeonTrainBase::GetTrainHead() const
{
	if (CarriagesInstance.IsValidIndex(0))
	{
		return CarriagesInstance[0];
	}
	return nullptr;
}

UUltimateTrainCameraConfig* ANeonTrainBase::GetTrainCarriageCameraConfig(int64 PlayerUID) const
{
	FTrainCarriageItem FindData = TrainCarriageArray.GetCarriageItem(PlayerUID);
	if (FindData.GetOverrideCameraConfig() != nullptr)
	{
		return FindData.GetOverrideCameraConfig();
	}
	else if (ANeonTrainCarriageBase* TrainCarriageInstance = GetTrainCarriageInst(PlayerUID))
	{
		return TrainCarriageInstance->GetCarriageAnimDataConfig();
	}
	return nullptr;
}

void ANeonTrainBase::SwitchTrainCarriage(int64 PlayerUID,int32 SkillID)
{
	InitializeCarriages();
	
	TSubclassOf<AActor> CarriageClass = TrainCarriageArray.GetCarriageItem(PlayerUID).GetTrainCarriageActorClass();
	if (!CarriageClass)
	{
		return;
	}
	//Index Begin Form 1
	for (int CarriagesIndex = 1; CarriagesIndex < CarriagesInstance.Num(); CarriagesIndex++)
	{
		bool CanCreateNew = false;
		if (CarriagesInstance[CarriagesIndex])
		{
			if (CarriagesInstance[CarriagesIndex]->GetCarriagePlayerUID() == PlayerUID || CarriagesInstance[CarriagesIndex]->GetCarriagePlayerUID() == -1)
			{
				if (CarriagesInstance[CarriagesIndex]->GetClass() != CarriageClass)
				{
					CarriagesInstance[CarriagesIndex]->Destroy();
					CarriagesInstance[CarriagesIndex] = nullptr;
					CanCreateNew = true;
				}
				else
				{
					CarriagesInstance[CarriagesIndex]->UpdateTrainCarriageData(PlayerUID,SkillID);
					break;
				}
			}
			else
			{
				continue;
			}
		}
		else
		{
			CanCreateNew = true;
		}
		
		if (CanCreateNew)
		{
			FActorSpawnParameters SpawnInfo;
			SpawnInfo.Owner = this;
			SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				
			if (ANeonTrainCarriageBase* NewCarriageInstance = GetWorld()->SpawnActor<ANeonTrainCarriageBase>(CarriageClass,SpawnInfo))
			{
				//服务器不需要加载其他资源，通过ID传递，按需取用
				NewCarriageInstance->UpdateTrainCarriageData(PlayerUID,SkillID);
				CarriagesInstance[CarriagesIndex] = NewCarriageInstance;
				break;
			}
		}
	}
	
	
	
	
	
	/*
	// 查找玩家是否有车厢
	if (UChildActorComponent* Carriage = GetTrainCarriage(PlayerUID))
	{
		Carriage->SetChildActorClass(TrainCarriageArray.GetCarriageItem(PlayerUID).GetTrainCarriageActorClass());
		// 每次切换车厢都需要重新设置PlayerUID
		if (ANeonTrainCarriageBase* TrainCarriage = Cast<ANeonTrainCarriageBase>(Carriage->GetChildActor()))
		{
			//TrainCarriage->SetCarriagePlayerUID(PlayerUID);
			
			TrainCarriage->UpdateTrainCarriageData(PlayerUID,SkillID);
		}
	}
	else // 如果没有车厢, 则说明是新玩家, 需要绑定车厢
	{
		InitCarriagePlayerUID(PlayerUID, SkillID);
	}*/
}

void ANeonTrainBase::UpdateTrainCarriageFastArray(int64 PlayerUID,int32 SkillID)
{
	// 尝试在数组中查找具有相同PlayerUID的条目
	FTrainCarriageItem* FoundItem = nullptr;
	for (auto& Item : TrainCarriageArray.Items)
	{
		if (Item.PlayerUID == PlayerUID)
		{
			FoundItem = &Item;
			break;
		}
	}
	
	if (FoundItem)
	{
		if (FoundItem->SkillID != SkillID)
		{
			// 修改现有条目的内部数据
			FoundItem->SkillID = SkillID;
			// 因为我们只修改了一个已存在条目的内容，所以使用 MarkItemDirty
			TrainCarriageArray.MarkItemDirty(*FoundItem);
		}
	}
	else
	{
		TrainCarriageArray.Items.Emplace(PlayerUID,SkillID);
		// 因为我们向数组中添加了一个新元素，改变了数组的结构，所以使用 MarkArrayDirty
		TrainCarriageArray.MarkArrayDirty();
	}
}

void ANeonTrainBase::OnTrainCarriageReplicated(int64 PlayerUID, int32 UltimateSkillID)
{
	SwitchTrainCarriage(PlayerUID, UltimateSkillID);
}

void ANeonTrainBase::SetTrackSpline(USplineComponent* InSplineComp)
{
	if (UltimateTrainMoveComponent)
	{
		UltimateTrainMoveComponent->SetFollowSplineComponent(InSplineComp);
	}
}

FTrainLaunchPolicyInstanceHandle ANeonTrainBase::ConfirmLaunchActive(int64 PlayerID, const FDataRegistryId& DataID, const TArray<FVector>& TargetPoint)
{
	if (GetLocalRole() != ROLE_Authority)
	{
		return {};
	}
	if (const FNeonUltimateSkillData* SkillConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonUltimateSkillData>(DataID))
	{
		UNeonUltimateLaunchPolicyBase* PolicyInstance = nullptr;
		TrainLaunchPolicyContainer.CreateORGetIdlePolicyInstance(PlayerID,SkillConfig->ID,SkillConfig->LaunchPolicy,PolicyInstance);
		
	
		if (IsValid(PolicyInstance))
		{
			if (PolicyInstance->IsReplicate())
			{
				AddReplicatedSubObject(PolicyInstance);
			}
		
			PolicyInstance->Init(this,PlayerID,SkillConfig->ID);
			TrainLaunchPolicyContainer.RegisterPolicyInstance(PolicyInstance);
			PolicyInstance->ReadyToLaunch(TargetPoint);
			
			return FTrainLaunchPolicyInstanceHandle(TrainLaunchPolicyContainer.GetInstanceCurrentKey(PolicyInstance),this);
		}
	}
	return {};
}

int32 ANeonTrainBase::GetUltimateSkillID(int64 PlayerID) const
{
	return TrainCarriageArray.GetSkillID(PlayerID);
}

void ANeonTrainBase::OnAnyPolicyStateChange(FGameplayTag ChannelTag,const FUltimateLaunchPolicyStateEventData& EventData)
{
	if (!IsValid(EventData.Instance))
	{
		return;
	}
	if (ALyraCharacter* Character = UNeonBlueprintFunctionLibrary::GetCharacterByPlayerUID(this,EventData.Instance->GetPlayerID()))
	{
		//CameraView
		if (Character->GetLocalRole() == ROLE_AutonomousProxy || GetNetMode() == NM_Standalone)
		{
			//Active Camera View
			if (ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(Character->GetPlayerState<ALyraPlayerState>()))
			{
				//Check Local Player
				if (LyraPlayerState->GetPlayerUID() == EventData.Instance->GetPlayerID())
				{
					bool IsStart = false;
					if (ANeonTrainCarriageBase* TrainCarriage = GetTrainCarriageInst(LyraPlayerState->GetPlayerUID()))
					{
						if (!TrainCarriage->GetCarriageAnimDataConfig())
						{
							return;
						}
						IsStart = TrainCarriage->GetCarriageAnimDataConfig()->StartState == EventData.NewState;
					}
					if (IsStart)
					{
						CurrentFocusPolicy = EventData.Instance;
						//暂时这样
						HandleCameraRig(EventData.Instance->GetPlayerID(),FTrainLaunchPolicyInstanceHandle(GetTrainLaunchPolicyContainer()->GetItemCurrentKey(FTrainLaunchPolicyItem(EventData.Instance)),this));
					}
					
					bool IsStop = false;
					if (ANeonTrainCarriageBase* TrainCarriage = GetTrainCarriageInst(LyraPlayerState->GetPlayerUID()))
					{
						IsStop = TrainCarriage->GetCarriageAnimDataConfig()->StopState == EventData.NewState;
					}
					if (IsStop)
					{
						if (EventData.Instance == CurrentFocusPolicy.Get())
						{
							if (IsValid(CurrentCameraRig))
							{
								CurrentCameraRig->OnLaunchComplete();
							}
						}
					}
				}
			}
		}
	}
}

void ANeonTrainBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	TRACE_CPUPROFILER_EVENT_SCOPE(ANeonTrainBase::Tick)
	TrainLaunchPolicyContainer.TickPolicy(DeltaTime);
}

void ANeonTrainBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ANeonTrainBase, TrainCarriageArray);
}

FVector ANeonTrainBase::GetTrainCarLocation_Implementation(int64 PlayerUID)
{
	return FVector::ZeroVector;
}

void ANeonTrainBase::UpdateMuzzleAngle_Implementation(int64 PlayerUID, float Angle, FVector EndPoint)
{
}

void ANeonTrainBase::HandleCameraRig(int64 InPlayerUID,FTrainLaunchPolicyInstanceHandle NewPolicyInstanceHandle)
{
	if (!CameraClass)
	{
		return;
	}
	if (ANeonTrainCarriageBase* TrainCarriage = GetTrainCarriageInst(InPlayerUID))
	{
		if (IsValid(CurrentCameraRig))
		{
			CurrentCameraRig->K2_DestroyActor();
		}
		
		// 在主控客户端生成跟随相机实例
		FTransform SpawnTransform(FVector(0.0f, 0.0f, 5000.0f));
		CurrentCameraRig = GetWorld()->SpawnActor<ANeonMissileCameraRig>(CameraClass, SpawnTransform);
		if (IsValid(CurrentCameraRig))
		{
			CurrentCameraRig->SetOwner(this);
			// 初始化相机跟随点
			CurrentCameraRig->SetPlayerUID(InPlayerUID);
			CurrentCameraRig->InitData(TrainCarriage,NewPolicyInstanceHandle);
		}
	}
	
}