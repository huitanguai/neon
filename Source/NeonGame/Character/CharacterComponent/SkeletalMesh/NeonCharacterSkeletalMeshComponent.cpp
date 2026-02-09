// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonCharacterSkeletalMeshComponent.h"

#include "Character/CharacterComponent/Appearance/CharacterAppearanceComponent.h"
#include "GameFramework/Character.h"

UNeonCharacterSkeletalMeshComponent::UNeonCharacterSkeletalMeshComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	
}

void UNeonCharacterSkeletalMeshComponent::OnChildAttached(USceneComponent* ChildComponent)
{
	Super::OnChildAttached(ChildComponent);

	HandleMeshAttachedForMaterialOverride(ChildComponent);
}

void UNeonCharacterSkeletalMeshComponent::OnChildDetached(USceneComponent* ChildComponent)
{
	Super::OnChildDetached(ChildComponent);

	HandleMeshDetachedForMaterialOverride(ChildComponent);
}

void UNeonCharacterSkeletalMeshComponent::HandleMeshAttachedForMaterialOverride(USceneComponent* ChildComponent)
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
		return;
	
	if (GetNetMode() != NM_Client)
		return;
	
	// CharacterMesh有新附加的组件, 需要检测当前是否处于隐身/迷彩状态下, 如果是则需要将新附加的组件也设置为隐身/迷彩状态
	if (GetFName() == ACharacter::MeshComponentName)
	{
		if (UMeshComponent* MeshComp = Cast<UMeshComponent>(ChildComponent))
		{
			if (UCharacterAppearanceComponent* AppearanceComp = GetOwner()->FindComponentByClass<UCharacterAppearanceComponent>())
			{
				AppearanceComp->NotifyMeshAttachedAndApplyMaterial(MeshComp);
			}
		}
	}
}

void UNeonCharacterSkeletalMeshComponent::HandleMeshDetachedForMaterialOverride(USceneComponent* ChildComponent)
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
		return;
	
	if (GetNetMode() != NM_Client)
		return;
	
	// CharacterMesh有移除附加的组件, 如果当前处于隐身/迷彩状态下, 则需要移除该组件的隐身/迷彩状态
	if (GetFName() == ACharacter::MeshComponentName)
	{
		if (UMeshComponent* MeshComp = Cast<UMeshComponent>(ChildComponent))
		{
			if (UCharacterAppearanceComponent* AppearanceComp = GetOwner()->FindComponentByClass<UCharacterAppearanceComponent>())
			{
				AppearanceComp->NotifyMeshDetachedAndRestoreMaterial(MeshComp);
			}
		}
	}
}
