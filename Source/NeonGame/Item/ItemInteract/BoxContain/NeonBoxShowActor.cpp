// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonBoxShowActor.h"

#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Net/UnrealNetwork.h"
#include "Character/LyraCharacter.h"
#include "Equipment/LyraEquipmentInstance.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"

ANeonBoxShowActor::ANeonBoxShowActor()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
}

void ANeonBoxShowActor::BeginPlay()
{
	Super::BeginPlay();
}

void ANeonBoxShowActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ANeonBoxShowActor::OnRep_AttachmentReplication()
{
	if (bInitialAttach)
	{
		return;
	}

	Super::OnRep_AttachmentReplication();

	if (ALyraCharacter* Character = Cast<ALyraCharacter>(AttachmentReplication.AttachParent))
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("ANeonBoxShowActor::OnRep_AttachmentReplication First InitialAttach Character %s ShowActor %s"), *Character->GetName(), *GetName());
		bInitialAttach = true;
	}
}

bool ANeonBoxShowActor::GetInitialAttach()
{
	return bInitialAttach;
}

bool ANeonBoxShowActor::GetInitialVisible()
{
	return bInitialVisible;
}

void ANeonBoxShowActor::SetInitialVisible(bool bVisible)
{
	bInitialVisible = bVisible;
}

void ANeonBoxShowActor::AttachToParent(USceneComponent* Parent, const FAttachmentTransformRules& AttachmentRules, FName SocketName)
{
	// 如果比OnRep attach先触发 也视为attach初始化完成
	if (!bInitialAttach)
	{
		bInitialAttach = true;
		//NEON_UE_LOG(this, LogNeonItem, Log, TEXT("ANeonBoxShowActor::AttachToParent, First InitialAttach"));
		//if (Parent && Parent->GetOwner())
		//{
		//	NEON_UE_LOG(this, LogNeonItem, Log, TEXT("ANeonBoxShowActor::AttachToParent First InitialAttach Character %s ShowActor %s"),
		//		*Parent->GetOwner()->GetName(), *GetName());
		//}
	}

	AttachToComponent(Parent, AttachmentRules, SocketName);
}

void ANeonBoxShowActor::ShowEdgeHighLigh_Implementation(bool bShow)
{
}

void ANeonBoxShowActor::ShowOpenBox_Implementation()
{
}

void ANeonBoxShowActor::ShowOpenEndBox_Implementation()
{
}