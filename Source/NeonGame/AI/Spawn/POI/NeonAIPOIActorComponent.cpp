// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/NeonAILog.h"
#include "NeonAIPOIActorComponent.h"
#include "NeonAISpawnPOIActor.h"
#include "NeonAIProcessPOIActor.h"
#include "Tools/NeonLogSetting.h"


// Sets default values for this component's properties
UNeonAIPOIActorComponent::UNeonAIPOIActorComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;

	// ...
}

void UNeonAIPOIActorComponent::OnNeonAIRequestSupport()
{
	if (POIActor)
	{
		POIActor->OnCallDealTrackableRequestSupport(this);
	}
}

FString UNeonAIPOIActorComponent::InfoToString()
{
	// TODO: 在此处插入 return 语句
	const TCHAR* POIActorName = POIActor ? *POIActor->GetPathName() : TEXT("null");
	const TCHAR* EntryStateName = EntryState ? *EntryState->GetPathName() : TEXT("null");
	const TCHAR* ProcessPOIName = ProcessPOI ? *ProcessPOI->GetPathName() : TEXT("null");
	const TCHAR* SpawnableActorName = Cast<UObject>(SpawnableActor.GetObject()) ? *Cast<UObject>(SpawnableActor.GetObject())->GetPathName() : TEXT("null");

	return FString::Printf(TEXT("POIActor = %s EntryStateName=%s ProcessPOIName=%s SpawnableActor=%s"), POIActorName, EntryStateName, ProcessPOIName, SpawnableActorName);
}

// Called when the game starts
void UNeonAIPOIActorComponent::BeginPlay()
{
	Super::BeginPlay();
	// ...
}

void UNeonAIPOIActorComponent::OnRegister()
{
	Super::OnRegister();
	NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] UNeonAIPOIActorComponent::OnRegister: "), *InfoToString());
}

void UNeonAIPOIActorComponent::OnUnregister()
{
	Super::OnUnregister();
	NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] UNeonAIPOIActorComponent::OnUnregister:"), *InfoToString());
}


// Called every frame
void UNeonAIPOIActorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

