// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonUltimateLaunchPolicyBase.h"
#include "NeonTrainCarriageBase.h"
#include "UltimateLaunchInstanceBase.h"
#include "Character/LyraCharacter.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "NeonTrainBase.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

bool UNeonUltimateLaunchPolicyBase::IsSupportedForNetworking() const
{
	return bIsReplicate;
}

UWorld* UNeonUltimateLaunchPolicyBase::GetWorld() const
{
	if (TrainBase.IsValid())
	{
		return TrainBase.Get()->GetWorld();
	}
	return nullptr;
}

void UNeonUltimateLaunchPolicyBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	
	FDoRepLifetimeParams RepLifetimeParams;
	RepLifetimeParams.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass,TargetPoint,RepLifetimeParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass,PlayerID,RepLifetimeParams); 
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass,StateTypeQueue,RepLifetimeParams)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ActiveCount, RepLifetimeParams)
		

	RepLifetimeParams.Condition = ELifetimeCondition::COND_InitialOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass,TrainBase,RepLifetimeParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass,DynamicID,RepLifetimeParams);
}

void UNeonUltimateLaunchPolicyBase::Init(ANeonTrainBase* InTrainBase, int64 NewPlayerID,int32 NewSkillID)
{
	TrainBase = MakeWeakObjectPtr(InTrainBase);
	if (PlayerID != NewPlayerID)
	{
		PlayerID = NewPlayerID;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass,PlayerID,this);
	}
	SkillID = NewSkillID;
	StateTypeQueue.Reset();
}

void UNeonUltimateLaunchPolicyBase::ReadyToLaunch(const TArray<FVector> InTargetPoint)
{
	if (IsValid(TrainBase.Get()))
	{
		//Client Register
		if (GetTrainBase() && GetTrainBase()->GetLocalRole() != ROLE_Authority)
		{
			GetTrainBase()->GetTrainLaunchPolicyContainer()->RegisterPolicyInstance(this);
		}
		TrianCarriageIndex = TrainBase->GetTrainCarriageIndex(PlayerID);
	}
	
	TargetPoint.Reset();
	for (auto i = InTargetPoint.CreateConstIterator(); i; ++i)
	{
		TargetPoint.Add(*i);
	}
	if (TargetPoint.Num()>0)
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass,TargetPoint,this);
	}
	PushNewPolicyState(EUltimateLaunchPolicyStateType::ReadyToActive);
	//Active
	OnReadyToLaunch();

	if (ANeonTrainCarriageBase* TrainCarriage = GetTrainCarrier())
	{
		TrainCarriage->OnReadyForLaunch(GetTrainBase()->GetTrainLaunchPolicyContainer()->GetHandleForPolicyInstance(this));
	}
}

void UNeonUltimateLaunchPolicyBase::Tick(float DeltaTime)
{
	OnPolicyTick(DeltaTime);
}

void UNeonUltimateLaunchPolicyBase::EndPolicy()
{
	if (ANeonTrainCarriageBase* TrainCarriage = GetTrainCarrier())
	{
		TrainCarriage->OnLaunchEnd();
	}
	
	OnPolicyEnd();
	
	ClearAllPolicyData();
}

void UNeonUltimateLaunchPolicyBase::LaunchInstance(AUltimateLaunchInstanceBase* Instance, int32 Index)
{
	if (ANeonTrainCarriageBase* TrainCarriage = GetTrainCarrier())
	{
		TrainCarriage->OnInstanceLaunch(Instance,Index);
	}
	OnLaunchInstance(Instance,Index);
}

void UNeonUltimateLaunchPolicyBase::OnPolicyTick_Implementation(float DeltaTime)
{
	
}

void UNeonUltimateLaunchPolicyBase::OnReadyToLaunch_Implementation()
{
	
}

void UNeonUltimateLaunchPolicyBase::OnPolicyStateChange_Implementation(EUltimateLaunchPolicyStateType NewState)
{
	
}

void UNeonUltimateLaunchPolicyBase::OnPolicyEnd_Implementation()
{
}

void UNeonUltimateLaunchPolicyBase::CacheLaunchInstance(AUltimateLaunchInstanceBase* NewInstance,int32 Index)
{
	if (HasAuthority())
	{
		NewInstance->InitInstanceData(GetPolicyInstanceHandle(),Index);
	}
	AddNewLaunchInstance(NewInstance,Index);
}

void UNeonUltimateLaunchPolicyBase::AddNewLaunchInstance(AUltimateLaunchInstanceBase* NewInstance, int32 Index)
{
	if (NewInstance)
	{
		LaunchInstanceCache.AddUnique(NewInstance);
		LaunchInstance(NewInstance,Index);
	}
}

void UNeonUltimateLaunchPolicyBase::SetActiveCount(int32 NewCount)
{
	ActiveCount = NewCount;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass,ActiveCount,this);
}

FTrainLaunchPolicyInstanceHandle UNeonUltimateLaunchPolicyBase::GetPolicyInstanceHandle() const
{
	if (TrainBase.IsValid())
	{
		return  TrainBase->GetTrainLaunchPolicyContainer()->GetHandleForPolicyInstance(this);
	}
	return FTrainLaunchPolicyInstanceHandle();
}

ANeonTrainCarriageBase* UNeonUltimateLaunchPolicyBase::GetTrainCarrier() const
{
	if (GetTrainBase())
	{
		return  GetTrainBase()->GetTrainCarriageInst(GetPlayerID());
	}
	return  nullptr;
}

void UNeonUltimateLaunchPolicyBase::OnLaunchInstance_Implementation(AUltimateLaunchInstanceBase* Instance, int32 Index)
{
	
}

void UNeonUltimateLaunchPolicyBase::PushNewPolicyState(EUltimateLaunchPolicyStateType NewState)
{
	if (GetTrainBase() && GetTrainBase()->GetLocalRole() != ROLE_Authority)
	{
		return;
	}
	if (NewState == EUltimateLaunchPolicyStateType::Completed)
	{
		return;
	}
	if (GetCurrentPolicyState() != NewState)
	{
		SetNewState(NewState);
	}
}

void UNeonUltimateLaunchPolicyBase::CallEndPolicy()
{
	if (!HasAuthority())
	{
		return;
	}
	SetNewState(EUltimateLaunchPolicyStateType::Completed);
}

void UNeonUltimateLaunchPolicyBase::SetDynamicID(uint8 NewID)
{
	DynamicID = NewID;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass,DynamicID,this);
	
}

EUltimateLaunchPolicyStateType UNeonUltimateLaunchPolicyBase::GetCurrentPolicyState() const
{
	if (StateTypeQueue.IsValidIndex(CurrentStateQueueTypeIndex))
	{
		return StateTypeQueue[CurrentStateQueueTypeIndex];
	}
	return EUltimateLaunchPolicyStateType::None;
}

TArray<FVector> UNeonUltimateLaunchPolicyBase::GetLaunchTargetPoint() const
{
	TArray<FVector> OutPoint;
	for (auto i = TargetPoint.CreateConstIterator(); i; ++i)
	{
		OutPoint.Add(*i);
	}
	return OutPoint;
}

ANeonTrainBase* UNeonUltimateLaunchPolicyBase::GetTrainBase() const
{
	if (TrainBase.IsValid())
	{
		return TrainBase.Get();
	}
	return nullptr;
}

ALyraCharacter* UNeonUltimateLaunchPolicyBase::GetCurrentUserCharacter() const
{
	return UNeonBlueprintFunctionLibrary::GetCharacterByPlayerUID(GetWorld(),GetPlayerID());
}

void UNeonUltimateLaunchPolicyBase::SetTrainBase(ANeonTrainBase* NewTrainBase)
{
	TrainBase = MakeWeakObjectPtr(NewTrainBase);
}

bool UNeonUltimateLaunchPolicyBase::IsReplicate() const
{
	return bIsReplicate;
}

bool UNeonUltimateLaunchPolicyBase::HasAuthority() const
{
	if (GetTrainBase())
	{
		return GetTrainBase()->HasAuthority();
	}
	if (GetCurrentUserCharacter())
	{
		return GetCurrentUserCharacter()->HasAuthority();
	}
	return false;
}

FTransform UNeonUltimateLaunchPolicyBase::GetLaunchTransform(int32 LaunchInstanceIndex) const
{
	FTransform LaunchTransform = FTransform::Identity;
	if (!GetTrainBase())
	{
		return LaunchTransform;
	}

	// 获取车厢实例
	if (ANeonTrainCarriageBase* TrainCarriage = Cast<ANeonTrainCarriageBase>(GetTrainBase()->GetTrainCarriageInst(GetPlayerID())))
	{
		return TrainCarriage->GetLaunchTransform(LaunchInstanceIndex);
	}

	return LaunchTransform;
}

TArray<AUltimateLaunchInstanceBase*> UNeonUltimateLaunchPolicyBase::GetAllLaunchInstance() const
{
	return LaunchInstanceCache;
}

void UNeonUltimateLaunchPolicyBase::OnRep_CurrentStateType()
{
	if (GetCurrentPolicyState() == EUltimateLaunchPolicyStateType::ReadyToActive)
	{
		//Only Client,Client Active
		if (IsValid(TrainBase.Get()) && !HasAuthority())
		{
			TrianCarriageIndex = TrainBase->GetTrainCarriageIndex(PlayerID);
			SkillID = TrainBase->GetUltimateSkillID(PlayerID);
			
			ReadyToLaunch(GetLaunchTargetPoint());
		}
	}
	
	OnPolicyStateChange(GetCurrentPolicyState());
	
	//SendMessage
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.BroadcastMessage(FGameplayTag::RequestGameplayTag(ULTIMATEPOLICYSTATECHANGEEVENTTAG), FUltimateLaunchPolicyStateEventData(this,GetCurrentPolicyState()));
	
	OnLaunchPolicyStateChange.Broadcast(FUltimateLaunchPolicyStateEventData(this,GetCurrentPolicyState()));
	
	if (GetCurrentPolicyState() == EUltimateLaunchPolicyStateType::Completed)
	{
		if (IsValid(TrainBase.Get()))
		{
			EndPolicy();
		}
	}
}

void UNeonUltimateLaunchPolicyBase::OnRep_StateTypeQueue()
{
	int32 NewStateNum = (StateTypeQueue.Num()-1) - CurrentStateQueueTypeIndex;
	for (int i = 0; i < NewStateNum; ++i)
	{
		CurrentStateQueueTypeIndex++;
		OnRep_CurrentStateType();
	}
}

void UNeonUltimateLaunchPolicyBase::ClearAllPolicyData()
{
	//TrainBase.Reset();
	CurrentStateQueueTypeIndex = -1;
	LaunchInstanceCache.Reset();
}

void UNeonUltimateLaunchPolicyBase::SetNewState(EUltimateLaunchPolicyStateType NewState)
{
	const UEnum* TargetingLocationTypeEnum = StaticEnum<EUltimateLaunchPolicyStateType>();
	int64 MaxValue = TargetingLocationTypeEnum->GetMaxEnumValue();
	if (StateTypeQueue.Num() <= MaxValue)
	{
		//Only Add
		StateTypeQueue.AddUnique(NewState);
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass,StateTypeQueue,this);
		if (GetTrainBase() && (GetTrainBase()->GetNetMode() == NM_DedicatedServer || GetTrainBase()->GetNetMode() == NM_Standalone))
		{
			OnRep_StateTypeQueue();
		}
	}
}
