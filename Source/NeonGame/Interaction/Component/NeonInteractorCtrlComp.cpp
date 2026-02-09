
#include "NeonInteractorCtrlComp.h"
#include "NeonInteractionComponent.h"
#include "Interaction/Common/NeonInteractionManager.h"
#include "Net/UnrealNetwork.h"
#include "LyraLogChannels.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Tools/NeonLogSetting.h"
#include "GameFramework/Pawn.h"
#include "Player/LyraPlayerController.h"
#include "Player/LyraPlayerState.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"


UNeonInteractorCtrlComp::UNeonInteractorCtrlComp(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
}

void UNeonInteractorCtrlComp::BeginPlay()
{
	Super::BeginPlay();
	
	if (bEnableInteractions)
	{
		RegisterInteraction();
	}
}

void UNeonInteractorCtrlComp::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bEnableInteractions)
	{
		UnRegisterInteraction();
	}
	
	Super::EndPlay(EndPlayReason);
}

void UNeonInteractorCtrlComp::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UNeonInteractorCtrlComp::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

#pragma region Register
void UNeonInteractorCtrlComp::RegisterInteraction()
{
	if (UNeonInteractionManager* Manager = UNeonInteractionManager::Get(this))
	{
		InteractionManager = Manager;
		Manager->RegisterInteractor(this);
		bRegisteredToInteractionManager = true;
		
		InteractionQueryParams.NeonInteractorInterface = MakeShared<TScriptInterface<INeonInteractorInterface>>(this);
	}
}

void UNeonInteractorCtrlComp::UnRegisterInteraction()
{
	if (UNeonInteractionManager* Manager = UNeonInteractionManager::Get(this))
	{
		Manager->UnRegisterInteractor(GetOwner());
		bRegisteredToInteractionManager = false;
		InteractionManager = nullptr;
	}
}
#pragma endregion

#pragma region Interaction
APlayerController* UNeonInteractorCtrlComp::GetInteractingController()
{
	return GetController<ALyraPlayerController>();
}

APawn* UNeonInteractorCtrlComp::GetInteractingPawn()
{
	return GetPawn<APawn>();
}

int64 UNeonInteractorCtrlComp::GetInteractingUID()
{
	if (auto LyraController = GetController<ALyraPlayerController>())
	{
		if (auto LyraPS = LyraController->GetLyraPlayerState())
		{
			return LyraPS->GetPlayerUID();
		}
	}
	
	return  -1;
}
void UNeonInteractorCtrlComp::TryToActivateInteract(UNeonInteractionComponent* InInteractionComp, int InteractionId, UObject* CustomParameter)
{
	// 调用上游为 GA_InteractTrigger, 主控客户端与权威端均会执行
	if (IsInteracting())
	{
		NEON_UE_LOG(this, LogNeonInteract, Warning, TEXT("%hs, %s Already interacting with %s"), __FUNCTION__, *GetPathName(this), *GetPathName(CurrInteractionComp));
		return;
	}

	if (!InInteractionComp)
	{
		NEON_UE_LOG(this, LogNeonInteract, Warning, TEXT("%hs, %s Invalid interaction"), __FUNCTION__, *GetPathName(this));
		return;
	}

	if (!InInteractionComp->TryToLockInteraction(this, true))
	{
		NEON_UE_LOG(this, LogNeonInteract, Warning, TEXT("%hs, %s Interaction is busy %s"), __FUNCTION__, *GetPathName(this), *GetPathName(InInteractionComp))
		return;
	}
	
	CurrInteractionComp = InInteractionComp;
	
	// 交互组件逻辑
	ActivateInteraction(InInteractionComp, InteractionId, CustomParameter);
}

void UNeonInteractorCtrlComp::TryToDeactivateInteract(UNeonInteractionComponent* InInteractionComp, UObject* CustomParameter)
{
	if (IsInteracting())
	{
		NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs, %s Already interacting with %s"), __FUNCTION__, *GetPathName(this), *GetPathName(CurrInteractionComp));
		return;
	}

	if (!InInteractionComp)
	{
		NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs, %s Invalid interaction"), __FUNCTION__, *GetPathName(this));
		return;
	}

	if (!InInteractionComp->TryToLockInteraction(this, false))
	{
		NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs, %s Interaction is busy %s"), __FUNCTION__, *GetPathName(this), *GetPathName(InInteractionComp));
		return;
	}
	
	CurrInteractionComp = nullptr;
	
	DeactivateInteraction(InInteractionComp, CustomParameter);
}

bool UNeonInteractorCtrlComp::IsInteracting() const
{
	return CurrInteractionComp != nullptr;
}

bool UNeonInteractorCtrlComp::IsInteractingWith(UNeonInteractionComponent* InteractionComp) const
{
	return InteractionComp!=nullptr && CurrInteractionComp==InteractionComp;
}

void UNeonInteractorCtrlComp::UpdateInteractionInfo(float DeltaTime)
{
	auto OwnerController = GetController<APlayerController>();
	if (!OwnerController || !InteractionManager || !bEnableInteractions)
	{
		return;
	}
	
	if (QueryTime+DeltaTime > InteractionQueryParams.QueryInternal)
	{
		auto Pawn = OwnerController->GetPawn();
		if (Pawn && Pawn->IsA<ANeonCharacterBase>())
		{
			InteractionQueryParams.QueryLocation = Pawn->GetActorLocation();
		}
		else
		{
			InteractionQueryParams.QueryLocation = GetOwner()->GetActorLocation();
		}

		// 查询周围可交互的物件
		TSet<UNeonInteractionComponent*> OutInteractions;
		InteractionManager->GetAvailableInteractions(InteractionQueryParams, OutInteractions);
		UpdateInteractionCache(OutInteractions);	
		
		// 时间重置
		QueryTime = 0.0f;
	}
	else
	{
		// 时间累计
		QueryTime += DeltaTime;
	}
}

void UNeonInteractorCtrlComp::ActivateInteraction(UNeonInteractionComponent* InteractionComponent, int InteractionId, UObject* CustomParameter)
{
	if (InteractionComponent)
	{
		InteractionComponent->OnInteractionActivate(this, InteractionId, CustomParameter);
	}
}

void UNeonInteractorCtrlComp::DeactivateInteraction(UNeonInteractionComponent* InteractionComponent, UObject* CustomParameter)
{
	if (InteractionComponent)
	{
		InteractionComponent->OnInteractionDeactivate(this, CustomParameter);
	}
}

void UNeonInteractorCtrlComp::UpdateInteractionCache(TSet<UNeonInteractionComponent*>& OutInteractions)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UpdateInteractionCache);
	// 更新缓存
	CachedInteractionComps = OutInteractions;
}

void UNeonInteractorCtrlComp::AbortInteractLocally(UNeonInteractionComponent* InInteractionComp)
{
	if (IsLocalController())
	{
		// 主控客户端调用
		AbortInteraction(InInteractionComp);
		
		// 权威端执行
		C2SAbortInteract(InInteractionComp);
	}
}

void UNeonInteractorCtrlComp::C2SAbortInteract_Implementation(UNeonInteractionComponent* InInteractionComp)
{
	// 过滤Standalone模式, 避免重复执行
	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(GetWorld()))
	{
		return;
	}
	
	// 权威端再调用一次
	if (HasAuthority())
	{
		NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs Try to AbortInteraction"), __FUNCTION__);
		AbortInteraction(InInteractionComp);
	}
}

void UNeonInteractorCtrlComp::AbortInteraction(UNeonInteractionComponent* InInteractionComp)
{
	NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs Check Condition"), __FUNCTION__);
	if (IsInteracting() && IsInteractingWith(InInteractionComp))
	{
		InInteractionComp->TryToReleaseInteraction(this);
		
		// 调用交互物件的停止交互接口, 例如在AS中SetData(bCanTrigger=XX)
		DeactivateInteraction(InInteractionComp, nullptr);
		
		// 将当前交互组件置空
		CurrInteractionComp = nullptr;
		
		NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs Clear CurrInteractionComp"), __FUNCTION__);
	}
}
#pragma endregion