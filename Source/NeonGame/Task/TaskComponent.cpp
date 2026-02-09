// Fill out your copyright notice in the Description page of Project Settings.

#include "Kismet/GameplayStatics.h"
#include "AI/Spawn/POI/NeonAIProcessPOIActor.h"
#include "Task/TaskComponent.h"

#include "LocationActorSubsystem.h"
//#include "UnLua.h"
#include "Player/LyraPlayerController.h"
#include "Character/LyraCharacter.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonDataReportSubsystem.h"


// Sets default values for this component's properties
UTaskComponent::UTaskComponent(const FObjectInitializer& ObjectInitializer)
: Super(ObjectInitializer)
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
	// ...
}


// Called when the game starts
void UTaskComponent::BeginPlay()
{
	Super::BeginPlay();
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	InventoryStackEventHandle = MessageSubsystem.RegisterListener(FGameplayTag::RequestGameplayTag(FName(TEXT("Lyra.Inventory.Message.StackChanged"))), this, &ThisClass::OnInventoryStackChanged);
	// ...
	
}


// Called every frame
void UTaskComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	/*if (UNeonBlueprintFunctionLibrary::ActorInClient(this->GetOwner()))
	{
		//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "EventToLua", "EVENT_TASK_TICK", DeltaTime);
	}*/
	
	// ...
}

void UTaskComponent::SetAIActorActive_Implementation(int ActorId, bool bActive)
{
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(this, ANeonAIBasePOIActor::StaticClass(), FoundActors);
	for (AActor* UncastedActor : FoundActors) 
	{
		ANeonAIBasePOIActor* aiActor = Cast<ANeonAIBasePOIActor>(UncastedActor);
		if (aiActor)
		{
			if (aiActor->ActorId == ActorId)
			{
				aiActor->SetActive(bActive);
			}
		}
	}
}


void UTaskComponent::SetActorActive(int ActorId, bool bActive)
{
	SetAIActorActive(ActorId, bActive);
}

void UTaskComponent::SetAIActorPause_Implementation(int ActorId, bool bActive)
{
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(this, ANeonAIBasePOIActor::StaticClass(), FoundActors);
	for (AActor* UncastedActor : FoundActors)
	{
		ANeonAIBasePOIActor* aiActor = Cast<ANeonAIBasePOIActor>(UncastedActor);
		if (aiActor)
		{
			if (aiActor->ActorId == ActorId)
			{
				aiActor->SetPause(bActive);
			}
		}
	}
}

void UTaskComponent::SetActorPause(int ActorId, bool bPause)
{
	SetAIActorPause(ActorId, bPause);
}

void UTaskComponent::OnInventoryStackChanged(FGameplayTag Channel, const FLyraInventoryChangeMessage& Payload)
{
	//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "EventToLua", "EVENT_BAG_ITEMUPDATE", Payload);
}

TArray<AActor*> UTaskComponent::GetLocationActorList(int32 ActorId)
{
	// TArray<AActor*> FoundActors;
	// TArray<ALocationActorBase*> BackData2;
	// UGameplayStatics::GetAllActorsOfClass(this, ALocationActorBase::StaticClass(), FoundActors);
	// for (AActor* UncastedActor : FoundActors)
	// {
	// 	ALocationActorBase* LocationActor = Cast<ALocationActorBase>(UncastedActor);
	// 	if (LocationActor)
	// 	{
	// 		if (LocationActor->ActorId == ActorId)
	// 		{
	// 			BackData2.Add(LocationActor);
	// 		}
	// 	}
	// }

	TArray<AActor*> BackData;
	if (ULocationActorSubsystem* LocationActorSubsystem = GetWorld()->GetSubsystem<ULocationActorSubsystem>())
	{
		BackData = LocationActorSubsystem->GetLocationActorsByActorId(ActorId);
	}

	return BackData;
}

void UTaskComponent::AwardItem_Implementation(int32 ItemID, int32 Count)
{
	AActor * Oer = this->GetOwner();
	ALyraPlayerController* pController = Cast<ALyraPlayerController>(Oer);
	if (!IsValid(pController))
	{
		return;
	}
	ALyraCharacter* PlayerCharacter = Cast<ALyraCharacter>(pController->GetPawn());
	if (!IsValid(PlayerCharacter))
	{
		return;
	}
	ULyraInventoryManagerComponent* IMC = PlayerCharacter->GetInventoryManagerComponent();
	if (IsValid(IMC))
	{
		IMC->AddItemByConfigID(ItemID, Count, EInventoryChangeReason::Task);
	}
}

void UTaskComponent::AwardItemFromTask(int32 ItemID, int32 Count)
{
	AwardItem(ItemID, Count);
}

void UTaskComponent::SetGamePaused_Implementation(bool bPaused)
{
	//UGameplayStatics::SetGamePaused(this,bPaused);
	AActor* Oer = this->GetOwner();
	if (Oer)
	{
		ALyraPlayerController * pController = Cast<ALyraPlayerController>(Oer);
		if (pController)
		{
			pController->SetPause(bPaused);
		}
	}
	if (bPaused)
	{
		if (UWorld* World = GetWorld())
		{
			if (UNeonDataReportSubsystem* DataReport = World->GetSubsystem<UNeonDataReportSubsystem>())
			{
				DataReport -> SaveAndClearStats();
			}
		}
		
	}
}

void UTaskComponent::TaskSetGamePaused(bool bPaused)
{
	ENetMode netmode = GetNetMode();
	if (netmode == ENetMode::NM_Client)
	{
		SetGamePaused(bPaused);
	}
	else
	{
		UGameplayStatics::SetGamePaused(this,bPaused);
	}
	
}

void UTaskComponent::AddWardWeaponToPlayer_Implementation(int32 SlotIndex)
{
	AActor* Oer = this->GetOwner();
	if (Oer)
	{
		ALyraPlayerController* pController = Cast<ALyraPlayerController>(Oer);
		if (pController)
		{
			ALyraCharacter* PlayerCharacter = Cast<ALyraCharacter>(pController->GetPawn());
			UNeonBlueprintFunctionLibrary::AddWardWeaponToPlayer(PlayerCharacter, SlotIndex);
		}
	}
}

void UTaskComponent::CPPTaskTargetUpdateRPC_Implementation(int32 TaskId, const FString& TaskInfo)
{
	if (UNeonBlueprintFunctionLibrary::ActorInClient(this->GetOwner()))
	{
		//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "EventToLua", "EVENT_TASK_CPPTASKTARGETUPDATERPC", TaskId, TaskInfo);
	}
}

void UTaskComponent::CPPTaskHasPreDoneMulticastRPC_Implementation(int32 TaskId)
{
	if (UNeonBlueprintFunctionLibrary::ActorInClient(this->GetOwner()))
	{
		//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "EventToLua", "EVENT_TASK_DONE_RES", TaskId);
	}
}

void UTaskComponent::CPPAcceptTaskMulticastRPC_Implementation(const FString& TaskServerData)
{
	if (UNeonBlueprintFunctionLibrary::ActorInClient(this->GetOwner()))
	{
		//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "EventToLua", "EVENT_TASK_CPPACCEPTTASKMULTICASTRPC", TaskServerData);
	}
}

void UTaskComponent::CPPSubmitTaskMulticastRPC_Implementation(int32 TaskId, const FString& addAcceptList)
{
	if (UNeonBlueprintFunctionLibrary::ActorInClient(this->GetOwner()))
	{
		//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "EventToLua", "EVENT_TASK_CPPSUBMITTASKMULTICASTRPC", TaskId, addAcceptList);
	}
}
