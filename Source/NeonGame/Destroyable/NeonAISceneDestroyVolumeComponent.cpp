// Fill out your copyright notice in the Description page of Project Settings.


#include "Destroyable/NeonAISceneDestroyVolumeComponent.h"

#include "GameFramework/GameStateBase.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/Character.h"
#include "AI/Character/NeonAICharacter.h"
#include "Animation/Skeleton.h"
// #include "Character/LyraHealthComponent.h"
// #include "Components/AudioComponent.h"
// #include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Base/Character/NeonCharacterBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Teams/LyraTeamSubsystem.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
// #include "Components/SkinnedMeshComponent.h"
// #include "DrawDebugHelpers.h"
// #include "Engine/GameEngine.h"
// #include "Engine/World.h"
// #include "GameFramework/GameStateBase.h"
// #include "Kismet/GameplayStatics.h"
// #include "Kismet/KismetMathLibrary.h"
// #include "LyraLogChannels.h"
// #include "Rendering/SkeletalMeshRenderData.h"
// #include "SkeletalRenderPublic.h"
// #include "TimerManager.h"
#include "Animation/AnimInstance.h"
// #include "Components/DecalComponent.h"
// #include "Materials/MaterialInstanceDynamic.h"
// #include "DrawDebugHelpers.h"
// #include "Engine/DecalActor.h"
// #include "Equipment/LyraEquipmentInstance.h"
// #include "Weapons/LyraWeaponInstance.h"
// #include "Weapons/NeonWeaponDataAsset.h"

#include "Destroyable/SceneDestroyable.h"
#include "Tools/NeonLogSetting.h"

// Sets default values for this component's properties
UNeonAISceneDestroyVolumeComponent::UNeonAISceneDestroyVolumeComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
}


// Called when the game starts
void UNeonAISceneDestroyVolumeComponent::BeginPlay()
{
	Super::BeginPlay();
	InitShapeCompList();
}

void UNeonAISceneDestroyVolumeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (auto& Comp : ShapeCompList)
	{
		Comp->OnComponentBeginOverlap.RemoveDynamic(this, &ThisClass::OnBeginOverlap);
	}
	ShapeCompList.Empty();
	Super::EndPlay(EndPlayReason);	
}

void UNeonAISceneDestroyVolumeComponent::OnRegister()
{
	Super::OnRegister();
	OwnerCharacter = Cast<ANeonAICharacter>(GetOwner());
}

void UNeonAISceneDestroyVolumeComponent::OnUnregister()
{
	Super::OnUnregister();
}

// Called every frame
void UNeonAISceneDestroyVolumeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ANeonAICharacter* Owner = Cast< ANeonAICharacter>(GetOwner());
	// ProcessingSceneDestroyable 里面的东西可能会失效
	for (auto SceneDestroyable : ProcessingSceneDestroyable)
	{
		if (SceneDestroyable && SceneDestroyable->IsValidLowLevelFast() && Owner)
		{
			SceneDestroyable->OnBeginOverlap(Owner, SceneDestroyableMagnitude);
		}
	}
	ProcessingSceneDestroyable.Empty();
}

void UNeonAISceneDestroyVolumeComponent::InitShapeCompList()
{
	ANeonAICharacter* Owner = Cast< ANeonAICharacter>(GetOwner());
	if (!Owner) return;
	// 收集Volume
	ShapeCompList.Empty();
	const TSet<UActorComponent*> &AllComps = Owner->GetComponents();
	for (auto& Comp : AllComps)
	{
		if (UShapeComponent* ShapeComp = Cast<UShapeComponent>(Comp))
		{
			// 名字判断, 或者改TArray,策划自己配置？
			if (ShapeComp->GetName().StartsWith("DestroyScene_"))
			{
				ShapeCompList.Add(ShapeComp);
			}
		}
	}
	
	// 绑定overlape事件
	for (auto& Comp : ShapeCompList)
	{
		Comp->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::OnBeginOverlap);
	}
}

void UNeonAISceneDestroyVolumeComponent::OnBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepHitResult)
{
	// NEON_UE_LOG(this, LogNeonAIVolume, Log, TEXT("UNeonAIVolumeComponent::OnBeginOverlap OverlappedComponent[%s], OtherActor[%s] OtherComp[%s] Location: [%s]"), *OverlappedComponent->GetName(), *OtherActor->GetName(), *OtherComp->GetName(), *SweepHitResult.Location.ToString());
	// 转给场景可破坏物自己处理
	// 这里Overlap没法拿到 碰撞点，可以通过怪物本地的速度，打射线来回算受击坐标，目前第一版没做那么精细，直接拿破坏物坐标和怪物坐标去算吧
	ASceneDestroyable* SceneDestroyable = Cast< ASceneDestroyable>(OtherActor);

	// 去重处理+破坏等级判断
	if (SceneDestroyable && SceneDestroyable->GetSceneDestroyableLevel() <= SceneDestroyableLevel)
	{
		ProcessingSceneDestroyable.Add(SceneDestroyable);
	}
	
}
