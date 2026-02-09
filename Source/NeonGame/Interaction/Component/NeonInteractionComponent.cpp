// Fill out your copyright notice in the Description page of Project Settings.

#include "NeonInteractionComponent.h"
#include "Task/TaskComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Interaction/Common/NeonInteractorInterface.h"
#include "Interaction/Common/NeonInteractionManager.h"
#include "LyraLogChannels.h"
#include "Components/BillboardComponent.h"
#include "Interaction/Common/NeonInteractableInterface.h"
#include "Tools/NeonLogSetting.h"
#include "UObject/ConstructorHelpers.h"


UNeonInteractionComponent::UNeonInteractionComponent():CurrentInteractDevice(nullptr)
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UNeonInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
	
	if (NeonInteractionConfig.bEnableInteraction)
	{
		RegisterInteraction();
	}
}

void UNeonInteractionComponent::RegisterInteraction()
{
	check(NeonInteractionConfig.bEnableInteraction);

	if (UNeonInteractionManager* Manager = UNeonInteractionManager::Get(this))
	{
		// 注册到管理器
		InteractionManager = Manager;
		InteractionManager->RegisterInteractionComp(this);
	}
}

void UNeonInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Todo: 当角色离交互设备比较远的时候, 是否需要主动终止交互?
	// AbortInteraction();
	if (NeonInteractionConfig.bEnableInteraction)
	{
		UnRegisterInteraction();
	}
	
	Super::EndPlay(EndPlayReason);
}

void UNeonInteractionComponent::UnRegisterInteraction()
{
	check(NeonInteractionConfig.bEnableInteraction);

	if (UNeonInteractionManager* Manager = UNeonInteractionManager::Get(this))
	{
		Manager->UnRegisterInteractionComp(this);
		InteractionManager = nullptr;
	}
}

void UNeonInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                              FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UNeonInteractionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UNeonInteractionComponent, CurrentInteractDevice);
}


#pragma region Old Interaction
void UNeonInteractionComponent::StartInteract_Implementation(ANeonInteractDeviceBase* InDevice)
{
}

void UNeonInteractionComponent::EndInteract_Implementation(ANeonInteractDeviceBase* InDevice)
{
}

ANeonInteractDeviceBase* UNeonInteractionComponent::GetCurrentInteractDevice()
{
	return CurrentInteractDevice;
}

void UNeonInteractionComponent::Server_SendUIStateMessage_Implementation(ANeonInteractDeviceBase* InteractDevice,const FName& Message)
{
}

void UNeonInteractionComponent::Multicast_SendUIStateMessage_Implementation(ANeonInteractDeviceBase* InteractDevice,const FName& Message)
{
}
#pragma endregion Old Interaction

#pragma region New Interaction
bool UNeonInteractionComponent::TryToLockInteraction(const TScriptInterface<INeonInteractorInterface>& Interactor, bool bActive)
{
	const bool bCanInteract = CanInteractWith(Interactor, bActive);
	if (bCanInteract)
	{
		CurrentInteractor = Interactor;
	}

	return bCanInteract;
}

bool UNeonInteractionComponent::TryToReleaseInteraction(const TScriptInterface<INeonInteractorInterface>& Interactor)
{
	if (Interactor!=nullptr && Interactor==CurrentInteractor)
	{
		
		CurrentInteractor = nullptr;
		return true;
	}

	return false;
}


bool UNeonInteractionComponent::K2_CanInteractWith_Implementation(const TScriptInterface<INeonInteractorInterface>& Interactor, bool bActive) const
{
	return true;
}

bool UNeonInteractionComponent::CanInteractWith(const TScriptInterface<INeonInteractorInterface>& Interactor, bool bActive) const
{
	// 先判断Owner接口类能否激活交互 
	if (INeonInteractableInterface* InteractableTarget = Cast<INeonInteractableInterface>(GetOwner()))
	{
		if (!InteractableTarget->CanStartInteracting(Interactor))
		{
			NEON_UE_LOG(this, LogNeonInteract, Warning, TEXT("%hs: InteractableTarget can not start interacting!"), __FUNCTION__);
			return false;
		}
	}
	
	// 判定该交互组件是否已被其他玩家交互
	if (CurrentInteractor != nullptr)
	{
		NEON_UE_LOG(this, LogNeonInteract, Warning, TEXT("%hs: Already interacting with %s"), __FUNCTION__, 
			*GetPathName(CurrentInteractor.GetInterface()->GetInteractingPawn()));
		return false;
	}
	
	// 当前交互者是否正与其他物件交互
	if (!Interactor || Interactor->IsInteracting())
	{
		NEON_UE_LOG(this, LogNeonInteract, Warning, TEXT("%hs: Interactor interacting with other"), __FUNCTION__, 
			*GetPathName(Interactor.GetInterface()->GetInteractingPawn()));
		return false;
	}
	
	return K2_CanInteractWith(Interactor, bActive);
}

bool UNeonInteractionComponent::HandleInteractionInput()
{
	return K2_HandleInteractionInput();
}

bool UNeonInteractionComponent::K2_HandleInteractionInput_Implementation()
{
	return false;
}

FVector UNeonInteractionComponent::GetOwnerInteractLocation() const
{
	if (GetOwner()==nullptr) 
	{
		return FVector::ZeroVector;
	}
	
	if (INeonInteractableInterface* InteractableTarget = Cast<INeonInteractableInterface>(GetOwner()))
	{
		return InteractableTarget->GetInteractEntry().GetLocation();
	}

	return GetOwner()->GetActorLocation();
}

bool UNeonInteractionComponent::GetInteractEntry_Implementation(const TScriptInterface<INeonInteractorInterface>& Interactor, FTransform& EntryPoint)
{
	if (GetOwner() == nullptr)
	{
		return false;
	}
	
	if (INeonInteractableInterface* InteractableTarget = Cast<INeonInteractableInterface>(GetOwner()))
	{
		EntryPoint = InteractableTarget->GetInteractEntry();
	}
	else
	{
		EntryPoint = GetOwner()->GetActorTransform();
	}
	
	return true;
}

void UNeonInteractionComponent::OnInteractionActivate(const TScriptInterface<INeonInteractorInterface>& Interactor, int InteractionId, UObject* CustomParameter)
{
	ReportInteractStata(true);
	NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs: Begin Interacting"), __FUNCTION__);
	
	if (Interactor)
	{
		INeonInteractableInterface* InteractableTarget = Cast<INeonInteractableInterface>(GetOwner());
		if (InteractableTarget != nullptr)
		{
			// 调用可交互物件接口类: 开始交互操作
			InteractableTarget->OnInteractStart(Interactor);
		}
	}
}

void UNeonInteractionComponent::OnInteractionDeactivate(const TScriptInterface<INeonInteractorInterface>& Interactor, UObject* CustomParameter)
{
	ReportInteractStata(false);
	NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs: End Interacting"), __FUNCTION__);
	
	if (Interactor)
	{
		INeonInteractableInterface* InteractableTarget = Cast<INeonInteractableInterface>(GetOwner());
		if (InteractableTarget != nullptr)
		{
			// 调用可交互物件接口类: 结束交互操作
			InteractableTarget->OnInteractEnd(Interactor);
		}
	}
}

void UNeonInteractionComponent::ReportInteractStata(bool bActive) const
{
	if (UNeonInteractionManager* Manager = UNeonInteractionManager::Get(this))
	{
		Manager->OnTargetInteracting(this, bActive);
	}
}
#pragma endregion New Interaction 