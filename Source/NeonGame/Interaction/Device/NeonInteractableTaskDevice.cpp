
#include "NeonInteractableTaskDevice.h"
#include "Interaction/Component/NeonInteractionComponent.h"
#include "Interaction/Common/NeonInteractorInterface.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"
#include "TimerManager.h"


ANeonInteractableTaskDevice::ANeonInteractableTaskDevice()
{
	PrimaryActorTick.bCanEverTick = true;
	InteractionComp = CreateDefaultSubobject<UNeonInteractionComponent>(TEXT("InteractionComp"));
}

void ANeonInteractableTaskDevice::BeginPlay()
{
	Super::BeginPlay();
}

void ANeonInteractableTaskDevice::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ANeonInteractableTaskDevice::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ANeonInteractableTaskDevice::OnInteractStart(const TScriptInterface<INeonInteractorInterface>& Interactor)
{
	// 权威端 与 当前正在交互的玩家主控端 执行
	if (!Interactor)
	{
		return;
	}
	
	NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs, InteractorUID: %lld"), __FUNCTION__, Interactor->GetInteractingUID());
	CurrInteractor = Interactor;
	
	if (bEnableDebug)
	{
		// 临时使用, 通过定时器主动退出交互, 仅用于测试完整交互流程
		GetWorldTimerManager().SetTimer(StartTimerHandle, this, &ThisClass::HandleAbortTaskDevice, 5.0f, false);
	}
	
	K2_OnInteractStart(Interactor->GetInteractingUID());
}

void ANeonInteractableTaskDevice::OnInteractEnd(const TScriptInterface<INeonInteractorInterface>& Interactor)
{
	// 权威端 与 当前正在交互的玩家主控端 执行
	if (!Interactor)
	{
		return;
	}
	
	NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs InteractorUID: %lld"), __FUNCTION__, Interactor->GetInteractingUID());
	CurrInteractor = nullptr;
	
	K2_OnInteractEnd(Interactor->GetInteractingUID());
}


void ANeonInteractableTaskDevice::K2_OnInteractStart_Implementation(int64 PlayerUID)
{
}
	

void ANeonInteractableTaskDevice::K2_OnInteractEnd_Implementation(int64 PlayerUID)
{
}

bool ANeonInteractableTaskDevice::CanStartInteracting(const TScriptInterface<INeonInteractorInterface>& Interactor)
{
	if (!Interactor)
	{
		return false;
	}
	
	return K2_CanStartInteracting(Interactor->GetInteractingUID());
}

bool ANeonInteractableTaskDevice::K2_CanStartInteracting_Implementation(int64 PlayerUID)
{
	return true;
}

void ANeonInteractableTaskDevice::TryToEndInteract()
{
	if (InteractionComp && CurrInteractor)
	{
		// 主控客户端调用
		auto Controller = CurrInteractor->GetInteractingController();
		if (Controller && Controller->IsLocalController())
		{
			NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs AbortInteractLocally InteractorUID: %lld"), __FUNCTION__, CurrInteractor->GetInteractingUID());
			// 尝试退出交互
			CurrInteractor->AbortInteractLocally(InteractionComp);
		}
	}
}

void ANeonInteractableTaskDevice::HandleAbortTaskDevice()
{
	TryToEndInteract();
}

FTransform ANeonInteractableTaskDevice::GetInteractEntry() const
{
	return K2_GetInteractEntry();
}

FTransform ANeonInteractableTaskDevice::K2_GetInteractEntry_Implementation() const
{
	// 默认是actor中心位置
	return GetTransform();
}