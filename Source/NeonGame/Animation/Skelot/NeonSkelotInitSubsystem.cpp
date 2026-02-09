// Copyright 2024 Lazy Marmot Games. All Rights Reserved.

#include "NeonSkelotInitSubsystem.h"

#include "SkelotSubsystem.h"
#include "SkelotWorld.h"
#include "AI/Spawn/Hive/NeonAISpawnHiveActor.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

void UNeonSkelotInitSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	PostWorldInitHandle = FWorldDelegates::OnPostWorldInitialization.AddUObject(
		this, &UNeonSkelotInitSubsystem::HandlePostWorldInitialization);
}

void UNeonSkelotInitSubsystem::Deinitialize()
{
	if (PostWorldInitHandle.IsValid())
	{
		FWorldDelegates::OnPostWorldInitialization.Remove(PostWorldInitHandle);
		PostWorldInitHandle.Reset();
	}
	for (auto& KVP : SkelotHiveInstances)
	{
		if (KVP.Key.IsValid())
		{
			USkelotWorldSubsystem::Skelot_DestroyInstance(this, KVP.Key);
		}
	}
	SkelotHiveInstances.Empty();

	Super::Deinitialize();
}

void UNeonSkelotInitSubsystem::HandlePostWorldInitialization(UWorld* World, const UWorld::InitializationValues IVS)
{
	if (!World || !World->IsGameWorld() || World->IsNetMode(NM_DedicatedServer))
	{
		return;
	}

	ASkelotWorld* SkelotWorld = ASkelotWorld::Get(World, true);
	if (IsValid(SkelotWorld))// && UNeonBlueprintFunctionLibrary::IsClientOrStandalone(this))
	{
		SkelotWorld->bEnableAnimNotifyObjects = true;
	}
}

void UNeonSkelotInitSubsystem::SKMComponentToSkelot(FSkelotInstanceHandle H)
{
	ASkelotWorld* SKWorld = ASkelotWorld::Get(GetWorld());
	USkeletalMeshComponent* Comp = SKWorld->UntieDynamicPoseFromComponent(H.InstanceIndex);
	SKWorld->EnableInstanceDynamicPose(H.InstanceIndex, false);

	//take the data from USkeletalMeshComponent and sync the Skelot with it. 
	FSkelotAnimPlayParams PlayParams;
	if (UAnimSingleNodeInstance* SNI = Comp->GetSingleNodeInstance())
	{
		PlayParams.Animation = Cast<UAnimSequenceBase>(SNI->GetCurrentAsset());
		PlayParams.StartAt = SNI->GetCurrentTime();
		PlayParams.PlayScale = SNI->GetPlayRate();
		PlayParams.bLoop = false;
		PlayParams.TransitionDuration = 0;
	}

	SKWorld->InstancePlayAnimation(H.InstanceIndex, PlayParams);
	SKWorld->DebugDrawInstanceBound(H.InstanceIndex, 0, FColor::Blue, false, 2);

	TArray<USceneComponent*> AllComps;
	AllComps.Add(Comp);
	const TArray<USceneComponent*>& AttachedChildren = Comp->GetAttachChildren();
	for (USceneComponent* ChildComp : AttachedChildren)
		AllComps.Add(ChildComp);

	for (USceneComponent* C : AllComps)
		C->DestroyComponent();
}

void UNeonSkelotInitSubsystem::SkelotToSKMComponent(FSkelotInstanceHandle H)
{
	ASkelotWorld* SKWorld = ASkelotWorld::Get(GetWorld());

	SKWorld->SetAnimationLooped(H.InstanceIndex, true);
	//here we spawn USkeletalMeshComponents that are visually similar to Skelot instances. more complex system may use its own classes and UAnimInstance.
	USkeletalMeshComponent* SKMComp = USkelotFunctionLib::ConstructSkeletalMeshComponents(GetWorld(), H, this, true);
	SKMComp->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	SKMComp->SetHiddenInGame(true, true);	//hide the component, we take pose and give it to SKelot

	SKWorld->DebugDrawInstanceBound(H.InstanceIndex, 0, FColor::Red, false, 2);

	SKWorld->EnableInstanceDynamicPose(H.InstanceIndex, true);
	SKWorld->TieDynamicPoseToComponent(H.InstanceIndex, SKMComp, -1, true);

	CloseInstances.Add(H);
}

void UNeonSkelotInitSubsystem::FindCloseInstances()
{
	ASkelotWorld* SKWorld = ASkelotWorld::Get(GetWorld());
	if (!SKWorld) return;

	FVector EyeLoc = FVector::Zero();
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC)
	{
		EyeLoc = PC->GetViewTarget()->GetActorLocation();
	}
	float MaxDistance = 800;
	//remove out of range instances
	CloseInstances.RemoveAllSwap([&, this](FSkelotInstanceHandle H) {
		auto D = FVector::Dist(SKWorld->GetInstanceLocation(H.InstanceIndex), EyeLoc);
		if (D > (MaxDistance + 400))
		{
			SKMComponentToSkelot(H);
			return true;
		}
		return false;
	});

	//find close instances
	TArray<FSkelotInstanceHandle> NewCloseInstances;
	SKWorld->QueryLocationOverlappingSphere(EyeLoc, MaxDistance, NewCloseInstances);

	//init close instances
	for (FSkelotInstanceHandle H : NewCloseInstances)
	{
		if (!CloseInstances.Contains(H))
			SkelotToSKMComponent(H);
	}
}

UNeonSkelotInitSubsystem* UNeonSkelotInitSubsystem::GetSkelotInitSubsystem(const UObject* WorldContextObject)
{
	if (!WorldContextObject) return nullptr;
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetGameInstance()->GetSubsystem<UNeonSkelotInitSubsystem>() : nullptr;
}

FSkelotInstanceHandle UNeonSkelotInitSubsystem::CreateInstance(const UObject* WorldContextObject, const FTransform& Transform, USkelotRenderParams* RenderParams, UObject* UserObject)
{
	CleanupInvalidInstances();

	if (!IsValid(UserObject) || !IsValid(RenderParams))
	{
		return FSkelotInstanceHandle{};
	}
	
	const UObject* Context = WorldContextObject ? WorldContextObject : this;
	FSkelotInstanceHandle InstanceHandle = USkelotWorldSubsystem::Skelot_CreateInstance(Context, Transform, RenderParams, UserObject);
    
	if (InstanceHandle.IsValid())
	{
		if (ANeonAISpawnHiveActor* HiveActor = Cast<ANeonAISpawnHiveActor>(UserObject))
		{
			SkelotHiveInstances.FindOrAdd(InstanceHandle) = HiveActor;
		}
		return InstanceHandle;
	}
	return FSkelotInstanceHandle{};
}

void UNeonSkelotInitSubsystem::DestroyInstance(const UObject* WorldContextObject, FSkelotInstanceHandle Handle, UObject* UserObject)
{
	if (!Handle.IsValid())
	{
		return;
	}
	SkelotHiveInstances.Remove(Handle);
	const UObject* Context = WorldContextObject ? WorldContextObject : this;
	USkelotWorldSubsystem::Skelot_DestroyInstance(Context, Handle);
}

ANeonAISpawnHiveActor* UNeonSkelotInitSubsystem::GetHiveActorByHandle(const UObject* WorldContextObject, FSkelotInstanceHandle Handle) const
{
	if (!IsValid(WorldContextObject) || !Handle.IsValid())
	{
		return nullptr;
	}
	
	if (const TWeakObjectPtr<ANeonAISpawnHiveActor>* Found = SkelotHiveInstances.Find(Handle))
	{
		ANeonAISpawnHiveActor* Hive = Found->Get();
		if (IsValid(Hive))
		{
			return Hive;
		}
	}
	return nullptr;
}

void UNeonSkelotInitSubsystem::CleanupInvalidInstances()
{
	for (auto It = SkelotHiveInstances.CreateIterator(); It; ++It)
	{
		if (!It.Value().IsValid())
		{
			USkelotWorldSubsystem::Skelot_DestroyInstance(this, It.Key());
			It.RemoveCurrent();
		}
	}
}
