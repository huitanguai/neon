// Fill out your copyright notice in the Description page of Project Settings.


#include "UltimateLaunchInstanceBase.h"

#include "Net/UnrealNetwork.h"


// Sets default values
AUltimateLaunchInstanceBase::AUltimateLaunchInstanceBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
}

void AUltimateLaunchInstanceBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	FDoRepLifetimeParams DoRepLifetimeParams;
	DoRepLifetimeParams.bIsPushBased = true;
	DoRepLifetimeParams.Condition = COND_InitialOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass,PolicyInstanceHandle,DoRepLifetimeParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass,LaunchIndex,DoRepLifetimeParams);
}

// Called when the game starts or when spawned
void AUltimateLaunchInstanceBase::BeginPlay()
{
	Super::BeginPlay();
	
	if (PolicyInstanceHandle.GetTrainBase())
	{
		if (GetLocalRole() == ROLE_SimulatedProxy)
		{
			PolicyInstanceHandle.GetTrainBase()->GetTrainLaunchPolicyContainer()->RegisterLaunchInstance(PolicyInstanceHandle,this);
		}
	}
}

// Called every frame
void AUltimateLaunchInstanceBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AUltimateLaunchInstanceBase::InitInstanceData(FTrainLaunchPolicyInstanceHandle NewPolicyInstanceHandle, int32 Index)
{
	PolicyInstanceHandle = NewPolicyInstanceHandle;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass,PolicyInstanceHandle,this);
	if (LaunchIndex != Index)
	{
		LaunchIndex = Index;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass,LaunchIndex,this);
	}
}

void AUltimateLaunchInstanceBase::OnRep_PolicyInstanceHandle()
{

}
