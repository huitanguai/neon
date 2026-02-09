#include "NeonMeleeTraceComponent.h"

#include "Components/MeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "KismetTraceUtils.h"
#include "Components/PrimitiveComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Components/SkinnedMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"

#include "Physics/LyraCollisionChannels.h"
#include "NeonMeleeTraceCommon.h"
#include "AI/Character/NeonAICharacter.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"

static TAutoConsoleVariable<bool> CVarMeleeTraceShouldDrawDebug(TEXT("NeonMeleeTrace.ShouldDrawDebug"),
                                                                false,
                                                                TEXT("When set to true or 1 will draw debug drawings of melee traces. Set to false or 0 to disable."));

static TAutoConsoleVariable<float> CVarMeleeTraceDrawDebugDuration(TEXT("NeonMeleeTrace.DrawDebugDuration"),
	1.0f,
	TEXT("Defines how long debug drawings will be visible in the viewport."));

uint32 UNeonMeleeTraceComponent::INVALID_HASH = 0;

UNeonMeleeTraceComponent::UNeonMeleeTraceComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	TraceChannel = Lyra_TraceChannel_Weapon;
	WatchedClasses.Add(AActor::StaticClass());

	SupportedNetworkRoles.Add(ENetRole::ROLE_Authority);
}

void UNeonMeleeTraceComponent::TickComponent(float DeltaTime,
	ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonMeleeTraceComponent::TickComponent);

	if (SupportedNetworkRoles.Contains(GetOwnerRole()))
	{
		for (FNeonActiveMeleeTraceInfo& ActiveMeleeTrace : ActiveMeleeTraces)
		{
			ActiveMeleeTrace.TraceTimeCount += DeltaTime;
			if (ActiveMeleeTrace.TraceTimeCount > ActiveMeleeTrace.TraceTimeInterval)
			{
				if (ActiveMeleeTrace.TraceType == ENeonMeleeTraceType::Default)
				{
					MeleeTraceUpdate(ActiveMeleeTrace);
				}
				else if (ActiveMeleeTrace.TraceType == ENeonMeleeTraceType::PhysicsBody)
				{
					MeleeTraceUpdateByPhysicsBody(ActiveMeleeTrace);
				}
				ActiveMeleeTrace.TraceTimeCount = 0.0f;
			}
		}
	}
}

void UNeonMeleeTraceComponent::BeginPlay()
{
	Super::BeginPlay();
	if (SupportedNetworkRoles.Contains(GetOwnerRole()))
	{
		AActor* Owner = GetOwner();
		if (Owner)
		{
			TArray<AActor*> ActorsToCheck = { Owner };
			TArray<AActor*> AttachedActors;

			Owner->GetAttachedActors(AttachedActors);
			ActorsToCheck.Append(AttachedActors);

			for (const AActor* Actor : ActorsToCheck)
			{
				TArray<UActorComponent*> ActorMeshComponents;
				Actor->GetComponents(UMeshComponent::StaticClass(), ActorMeshComponents);
				MeshComponents.Append(ActorMeshComponents);
			}
		}
	}
}

void UNeonMeleeTraceComponent::OnRegister()
{
	Super::OnRegister();
	OwnerCharacter = Cast<ANeonAICharacter>(GetOwner());
}

void UNeonMeleeTraceComponent::OnUnregister()
{
	Super::OnUnregister();
}

void UNeonMeleeTraceComponent::MeleeTraceUpdate(FNeonActiveMeleeTraceInfo& ActiveMeleeTrace)
{
	UWorld* World = GetWorld();
	if (nullptr == World || nullptr == ActiveMeleeTrace.SourceMeshComponent)
		return;

	//判断Socket是否已经断开(隐藏)，如果断开，则不再进行伤害判断
	USkeletalMeshComponent* ActiveSkeletonMesh = Cast<USkeletalMeshComponent>(ActiveMeleeTrace.SourceMeshComponent);
	if(ActiveSkeletonMesh && (ActiveSkeletonMesh->IsBoneHiddenByName(ActiveMeleeTrace.StartBoneOrSocketName) 
	|| ActiveSkeletonMesh->IsBoneHiddenByName(ActiveMeleeTrace.EndBoneOrSocketName)))
		return; 

	const bool bShouldDrawDebug = CVarMeleeTraceShouldDrawDebug.GetValueOnGameThread();
	const float DrawDebugDuration = CVarMeleeTraceDrawDebugDuration.GetValueOnGameThread();
	TArray<FHitResult> HitResults;

	TArray<AActor*> IgnoredActors { GetOwner()};
	for (TSet<TWeakObjectPtr<AActor>>::TIterator It = ActiveMeleeTrace.HitActors.CreateIterator(); It; ++It)
	{
		TWeakObjectPtr<AActor> WeakPtr = *It;
		// Check if actor is valid
		if (!WeakPtr.IsValid())
			It.RemoveCurrent();
		else
			IgnoredActors.Add(WeakPtr.Get());
	}

	FCollisionQueryParams CollisionQueryParams(SCENE_QUERY_STAT(MeleeTraceUpdate), bTraceComplex, GetOwner());
	CollisionQueryParams.bReturnPhysicalMaterial = true;
	CollisionQueryParams.AddIgnoredActors(IgnoredActors);

	TArray<FVector> NewSamples;
	GetTraceSamples(ActiveMeleeTrace.SourceMeshComponent.Get(),
		ActiveMeleeTrace.TraceDensity,
		ActiveMeleeTrace.StartBoneOrSocketName,
		ActiveMeleeTrace.EndBoneOrSocketName,
		NewSamples);
	const FQuat SamplesRotation = ActiveMeleeTrace.SourceMeshComponent->GetSocketRotation(
		ActiveMeleeTrace.StartBoneOrSocketName).Quaternion();
	const FQuat OffsetRotation = ActiveMeleeTrace.RotationOffset * SamplesRotation;
	for (int32 Index = 0; Index < NewSamples.Num(); Index++)
	{
		HitResults.Reset();
		FVector PreviousSampleLocation = ActiveMeleeTrace.PreviousFrameSampleLocations[Index];
		if (PreviousSampleLocation.Equals(NewSamples[Index]))
		{
			PreviousSampleLocation += FVector::UpVector * UE_KINDA_SMALL_NUMBER;
		}
		const bool bHit = GetWorld()->SweepMultiByChannel(HitResults,
			PreviousSampleLocation,
			NewSamples[Index],
			OffsetRotation,
			TraceChannel,
			ActiveMeleeTrace.TraceCollisionShape,
			CollisionQueryParams);

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (bShouldDrawDebug)
		{
			NeonMeleeTrace::DrawDebugTrace(this,
				ActiveMeleeTrace.TraceCollisionShape,
				FTransform(OffsetRotation, ActiveMeleeTrace.PreviousFrameSampleLocations[Index]),
				FTransform(OffsetRotation, NewSamples[Index]),
				EDrawDebugTrace::Type::ForDuration,
				bHit,
				HitResults,
				DrawDebugDuration);
		}
#endif

		if (!bHit)
		{
			continue;
		}

		for (const FHitResult& HitResult : HitResults)
		{
			if (HitResult.GetActor() 
				&& !ActiveMeleeTrace.HitActors.Contains(HitResult.GetActor())
				&& IsWatchedClass(HitResult.GetActor()->GetClass())
				&& !IsIgnoredClass(HitResult.GetActor()->GetClass())
				&& !IsIgnoredProfileName(HitResult.Component->GetCollisionProfileName()))
			{
				ActiveMeleeTrace.HitActors.Add(HitResult.GetActor());
				OnMeleeTraceHit.Broadcast(
					HitResult,
					ActiveMeleeTrace.GameplayTag,
					ActiveMeleeTrace.TraceHandle);
				CollisionQueryParams.AddIgnoredActor(HitResult.GetActor());
			}
		}
	}

	ActiveMeleeTrace.PreviousFrameSampleLocations = MoveTemp(NewSamples);
}


void UNeonMeleeTraceComponent::MeleeTraceUpdateByPhysicsBody(FNeonActiveMeleeTraceInfo& ActiveMeleeTrace)
{
	UWorld* World = GetWorld();

	if (World == nullptr)
	{
		return;
	}

	if (!ActiveMeleeTrace.SourceMeshComponent.IsValid())
	{
		return;
	}

	USkeletalMeshComponent* MeshComp = Cast<USkeletalMeshComponent>(ActiveMeleeTrace.SourceMeshComponent.Get());

	if (MeshComp == nullptr)
	{
		return;
	}
	
	UPhysicsAsset* PhysAsset = MeshComp->GetPhysicsAsset();

	if (PhysAsset == nullptr)
	{
		return;
	}
	
    TMap<FName, TArray<FNeonPhysicsBodyState>> CurrentFrameCapsuleStates;

    // 步骤 1: 收集当前帧的胶囊体状态
    for (const FName& BoneName : ActiveMeleeTrace.PhysicsBodyBoneNames)
    {
        const int32 BodyIndex = PhysAsset->FindBodyIndex(BoneName);
        
        if (BodyIndex == INDEX_NONE) 
        {
        	continue;
        }
    	
        const USkeletalBodySetup* BodySetup = PhysAsset->SkeletalBodySetups[BodyIndex];
    	
        if (BodySetup == nullptr)
        {
	        continue;
        }
    	
        const int32 BoneIndexOnMesh = MeshComp->GetBoneIndex(BodySetup->BoneName);
    	
        if (BoneIndexOnMesh == INDEX_NONE)
        {
	        continue;
        }

        const FTransform BoneWorldTransform = MeshComp->GetBoneTransform(BoneIndexOnMesh);
        TArray<FNeonPhysicsBodyState>& CurrentCapsules = CurrentFrameCapsuleStates.FindOrAdd(BoneName);
    	
        for (const FKSphylElem& CapsuleElem : BodySetup->AggGeom.SphylElems)
        {
            FNeonPhysicsBodyState& NewState = CurrentCapsules.Emplace_GetRef();
            NewState.Transform = CapsuleElem.GetTransform() * BoneWorldTransform;
            NewState.Radius = CapsuleElem.Radius;
            NewState.HalfHeight = CapsuleElem.Length;
        }
    }

    // 如果有上一帧的没有数据，则跳过
    if (ActiveMeleeTrace.PreviousFramePhysicsBodyStates.Num() <= 0)
    {
    	//更新上一帧的状态为当前帧，为下一次Tick做准备
    	ActiveMeleeTrace.PreviousFramePhysicsBodyStates = CurrentFrameCapsuleStates;
    	return;
    }

	
	const bool bShouldDrawDebug = CVarMeleeTraceShouldDrawDebug.GetValueOnGameThread();
	const float DrawDebugDuration = CVarMeleeTraceDrawDebugDuration.GetValueOnGameThread();
	TArray<FHitResult> HitResults;

	TArray<AActor*> IgnoredActors { GetOwner()};
	for (TSet<TWeakObjectPtr<AActor>>::TIterator It = ActiveMeleeTrace.HitActors.CreateIterator(); It; ++It)
	{
		TWeakObjectPtr<AActor> WeakPtr = *It;
		// Check if actor is valid
		if (!WeakPtr.IsValid())
		{
			It.RemoveCurrent();
		}
		else
		{
			IgnoredActors.Add(WeakPtr.Get());			
		}
	}

	FCollisionQueryParams CollisionQueryParams(SCENE_QUERY_STAT(MeleeTraceUpdate), bTraceComplex, GetOwner());
	CollisionQueryParams.bReturnPhysicalMaterial = true;
	CollisionQueryParams.AddIgnoredActors(IgnoredActors);

    for (const TPair<FName, TArray<FNeonPhysicsBodyState>>& Pair: CurrentFrameCapsuleStates)
    {
    	FName BoneName = Pair.Key;
    	const TArray<FNeonPhysicsBodyState> CurrentCapsules = Pair.Value;
    	const TArray<FNeonPhysicsBodyState>* PreviousCapsulesPtr = ActiveMeleeTrace.PreviousFramePhysicsBodyStates.Find(BoneName);

    	bool bSucceed = PreviousCapsulesPtr && PreviousCapsulesPtr->Num() == CurrentCapsules.Num();
    	
    	if (!bSucceed)
    	{
    		continue;
    	}
    	
    	for (int32 i = 0; i < CurrentCapsules.Num(); ++i)
    	{
    		const FNeonPhysicsBodyState& PrevState = (*PreviousCapsulesPtr)[i];
    		const FNeonPhysicsBodyState& CurrState = CurrentCapsules[i];

    		HitResults.Reset();
    		bool bHit = SweepCapsuleWithRotationByPhysicsBody(HitResults, GetWorld(), TraceChannel, PrevState, CurrState, CollisionQueryParams, ActiveMeleeTrace.TraceDensity, bShouldDrawDebug, DrawDebugDuration);

    		if (!bHit)
    		{
    			continue;
    		}

    		for (const FHitResult& HitResult : HitResults)
    		{
    			if (HitResult.GetActor() 
					&& !ActiveMeleeTrace.HitActors.Contains(HitResult.GetActor())
					&& IsWatchedClass(HitResult.GetActor()->GetClass())
					&& !IsIgnoredClass(HitResult.GetActor()->GetClass())
					&& !IsIgnoredProfileName(HitResult.Component->GetCollisionProfileName()))
    			{
    				ActiveMeleeTrace.HitActors.Add(HitResult.GetActor());
    				OnMeleeTraceHit.Broadcast(
						HitResult,
						ActiveMeleeTrace.GameplayTag,
						ActiveMeleeTrace.TraceHandle);
    				CollisionQueryParams.AddIgnoredActor(HitResult.GetActor());
    			}
    			
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    			if (bShouldDrawDebug)
    			{
    				if (HitResult.GetActor())
    				{
    					DrawDebugPoint(World, HitResult.ImpactPoint, 20.f, FColor::Red, false, DrawDebugDuration);
    				}
    			}
#endif
    		}
    	}
	}

	// 步骤 3: 更新上一帧的状态为当前帧，为下一次Tick做准备
	ActiveMeleeTrace.PreviousFramePhysicsBodyStates = CurrentFrameCapsuleStates;
}

// 带旋转的扫描辅助函数
bool UNeonMeleeTraceComponent::SweepCapsuleWithRotationByPhysicsBody(
	TArray<FHitResult>& OutHits,
	UWorld* World,
	TEnumAsByte<ECollisionChannel> TraceChannel,
	const FNeonPhysicsBodyState& StartState,
	const FNeonPhysicsBodyState& EndState,
	const FCollisionQueryParams& Params,
	int32 NumSteps,
	bool bDebug,
	float DebugDuration)
{
	if (World == nullptr)
	{
		return false;
	}
	
	NumSteps = FMath::Max(1, NumSteps);
	FTransform PreviousStepTransform = StartState.Transform;

	TArray<FHitResult> HitResults;
	for (int32 i = 1; i <= NumSteps; ++i)
	{
		const float Alpha = static_cast<float>(i) / static_cast<float>(NumSteps);
		const FVector CurrentLocation = FMath::Lerp(StartState.Transform.GetLocation(), EndState.Transform.GetLocation(), Alpha);
		const FQuat CurrentRotation = FQuat::Slerp(StartState.Transform.GetRotation(), EndState.Transform.GetRotation(), Alpha);

		HitResults.Reset();
		// 执行一个子步骤的扫描
		bool bHasHit = World->SweepMultiByChannel(
			HitResults,
			PreviousStepTransform.GetLocation(),
			CurrentLocation,
			PreviousStepTransform.GetRotation(),
			TraceChannel,
			FCollisionShape::MakeCapsule(StartState.Radius, StartState.HalfHeight),
			Params);

		OutHits.Append(HitResults);
#if WITH_EDITOR && WITH_EDITORONLY_DATA
		if (bDebug)
		{
			DrawDebugCapsuleTraceMulti(
				World,
				PreviousStepTransform.GetLocation(),
				CurrentLocation,
				StartState.Radius,
				StartState.HalfHeight,
				PreviousStepTransform.GetRotation().Rotator(),
				EDrawDebugTrace::ForDuration,
				bHasHit,
				OutHits,
				FLinearColor::Green,
				FLinearColor::Red,
				DebugDuration);
		}
#endif
		
		PreviousStepTransform.SetLocation(CurrentLocation);
		PreviousStepTransform.SetRotation(CurrentRotation);
	}

#if WITH_EDITOR && WITH_EDITORONLY_DATA
	// 绘制最后一个位置的胶囊体
	// if (bDebug)
	// {
	// 	DrawDebugCapsule(
	// 		World,
	// 		EndState.Transform.GetLocation(),
	// 		EndState.HalfHeight,
	// 		EndState.Radius,
	// 		EndState.Transform.GetRotation(),
	// 		FColor::Green,
	// 		false,
	// 		DebugDuration,
	// 		0,
	// 		0.5f);
	// }
#endif

	return OutHits.Num() > 0; // 整个路径都没有碰撞
}

void UNeonMeleeTraceComponent::StartTraceWithContext(const FNeonMeleeTraceInfo& MeleeTraceInfo, const UObject* Context)
{
	if (SupportedNetworkRoles.Contains(GetOwnerRole()))
	{
		if (!ensureMsgf(Context, TEXT("Invalid Context object passed to %s"), StringCast<TCHAR>(__FUNCTION__).Get()))
		{
			return;
		}

		const uint32 ContextHash = GetContextHash(Context);
		const uint32 TraceHash = CalculateNewTraceHashWithContext(ContextHash);
		InternalStartTrace(MeleeTraceInfo, TraceHash);
	}
}

void UNeonMeleeTraceComponent::EndTraceWithContext(const UObject* Context)
{
	if (SupportedNetworkRoles.Contains(GetOwnerRole()))
	{
		if (!ensureMsgf(Context, TEXT("Invalid Context object passed to %s"), StringCast<TCHAR>(__FUNCTION__).Get()))
		{
			return;
		}

		const uint32 ContextHash = GetContextHash(Context);
		const uint32 TraceHash = GetTraceHash(ContextHash);
		InternalEndTrace(TraceHash);
		ReleaseTraceHash(ContextHash);
	}
}

FNeonMeleeTraceInstanceHandle UNeonMeleeTraceComponent::StartTrace(const FNeonMeleeTraceInfo& MeleeTraceInfo)
{
	FNeonMeleeTraceInstanceHandle InstanceHandle;
	if (SupportedNetworkRoles.Contains(GetOwnerRole()))
	{
		InstanceHandle.TraceHash = CalculateNewTraceHash();
		InternalStartTrace(MeleeTraceInfo, InstanceHandle.TraceHash);
	}
	return InstanceHandle;
}

void UNeonMeleeTraceComponent::EndTrace(FNeonMeleeTraceInstanceHandle MeleeTraceInstanceHandle)
{
	if (SupportedNetworkRoles.Contains(GetOwnerRole()))
	{
		InternalEndTrace(MeleeTraceInstanceHandle.TraceHash);
	}
}

void UNeonMeleeTraceComponent::ForceEndAllTraces()
{
	if (SupportedNetworkRoles.Contains(GetOwnerRole()))
	{
		for (const FNeonActiveMeleeTraceInfo& ActiveMeleeTrace : ActiveMeleeTraces)
		{
			OnMeleeTraceEnd.Broadcast(ActiveMeleeTrace.HitActors.Num(), ActiveMeleeTrace.TraceHandle);
		}

		ActiveMeleeTraces.Reset();
	}
}

bool UNeonMeleeTraceComponent::IsAnyTraceActive() const
{
	return ActiveMeleeTraces.Num() > 0;
}

void UNeonMeleeTraceComponent::SetTraceChannel(ECollisionChannel NewTraceChannel)
{
	TraceChannel = NewTraceChannel;
}

ECollisionChannel UNeonMeleeTraceComponent::GetTraceChannel() const
{
	return TraceChannel;
}

TArray<AActor*> UNeonMeleeTraceComponent::GetActorsHitByTraceWithContext(const UObject* Context) const
{
	const uint32 ContextHash = GetContextHash(Context);
	const uint32 TraceHash = GetTraceHash(ContextHash);
	TArray<AActor*> HitActors = InternalGetActorsHitByTrace(TraceHash); 
	return MoveTemp(HitActors);
}

TArray<AActor*> UNeonMeleeTraceComponent::GetActorsHitByTrace(const FNeonMeleeTraceInstanceHandle& Handle) const
{
	TArray<AActor*> HitActors = InternalGetActorsHitByTrace(Handle.TraceHash); 
	return MoveTemp(HitActors);
}

void UNeonMeleeTraceComponent::InvalidateMeleeTraceHandle(FNeonMeleeTraceInstanceHandle& Handle)
{
	Handle.TraceHash = INVALID_HASH;
}

bool UNeonMeleeTraceComponent::IsMeleeTraceHandleValid(const FNeonMeleeTraceInstanceHandle& Handle)
{
	return Handle.TraceHash != INVALID_HASH;
}

void UNeonMeleeTraceComponent::GetTraceSamples(const UMeshComponent* MeshComponent,
	int32 TraceDensity,
	const FName& StartSocketName,
	const FName& EndSocketName,
	TArray<FVector>& OutSamples)
{
	OutSamples.Reset(TraceDensity + 1);
	const FVector StartSampleLocation = MeshComponent->GetSocketLocation(StartSocketName);
	const FVector EndSampleLocation = MeshComponent->GetSocketLocation(EndSocketName);
	for (int32 Index = 0; Index <= TraceDensity; Index++)
	{
		const float Alpha = static_cast<float>(Index) / static_cast<float>(TraceDensity);
		const FVector Sample = FMath::Lerp(StartSampleLocation, EndSampleLocation, Alpha);
		OutSamples.Add(Sample);
	}
}

void UNeonMeleeTraceComponent::InternalStartTrace(const FNeonMeleeTraceInfo& MeleeTraceInfo, uint32 TraceHash)
{
	for (UActorComponent* MeshComponent : MeshComponents)
	{
		UMeshComponent* TypedMeshComponent = Cast<UMeshComponent>(MeshComponent);
		if(nullptr == TypedMeshComponent)
			continue;

		if (MeleeTraceInfo.TraceType == ENeonMeleeTraceType::Default)
		{
			if (TypedMeshComponent->DoesSocketExist(MeleeTraceInfo.StartBoneOrSocketName) 
				&& TypedMeshComponent->DoesSocketExist(MeleeTraceInfo.EndBoneOrSocketName))
			{
				FNeonActiveMeleeTraceInfo& NewMeleeTraceInfo = ActiveMeleeTraces.AddDefaulted_GetRef();
				NewMeleeTraceInfo.TraceHandle = FNeonMeleeTraceInstanceHandle(TraceHash);
				NewMeleeTraceInfo.TraceType = MeleeTraceInfo.TraceType;
				NewMeleeTraceInfo.TraceDensity = MeleeTraceInfo.TraceDensity;
				NewMeleeTraceInfo.StartBoneOrSocketName = MeleeTraceInfo.StartBoneOrSocketName;
				NewMeleeTraceInfo.EndBoneOrSocketName = MeleeTraceInfo.EndBoneOrSocketName;
				NewMeleeTraceInfo.GameplayTag = MeleeTraceInfo.GameplayTag;
				NewMeleeTraceInfo.TraceTimeInterval = MeleeTraceInfo.TraceTimeInterval;
				NewMeleeTraceInfo.TraceTimeCount = 0.0f;
				if (ensureMsgf(MeleeTraceInfo.TraceShape->IsValidLowLevelFast(),
					TEXT("%s: Invalid trace shape definition"),
					*GetNameSafe(GetOwner())))
				{
					NewMeleeTraceInfo.RotationOffset = MeleeTraceInfo.TraceShape->GetRotationOffset();
					NewMeleeTraceInfo.TraceCollisionShape = MeleeTraceInfo.TraceShape->CreateCollisionShape();
				}
				else
				{
					// This is a fallback in case of incorrect user settings
					NewMeleeTraceInfo.RotationOffset = FQuat::Identity;
					NewMeleeTraceInfo.TraceCollisionShape = FCollisionShape();
				}
				NewMeleeTraceInfo.SourceMeshComponent = TypedMeshComponent;
				GetTraceSamples(TypedMeshComponent,
					MeleeTraceInfo.TraceDensity,
					MeleeTraceInfo.StartBoneOrSocketName,
					MeleeTraceInfo.EndBoneOrSocketName,
					NewMeleeTraceInfo.PreviousFrameSampleLocations);
				OnMeleeTraceStart.Broadcast(NewMeleeTraceInfo.TraceHandle, MeleeTraceInfo.bUseCustomHitDirection, MeleeTraceInfo.CustomHitDirection);
				return;
			}
		}
		else if (MeleeTraceInfo.TraceType == ENeonMeleeTraceType::PhysicsBody)
		{
			FNeonActiveMeleeTraceInfo& NewMeleeTraceInfo = ActiveMeleeTraces.AddDefaulted_GetRef();
			NewMeleeTraceInfo.TraceHandle = FNeonMeleeTraceInstanceHandle(TraceHash);
			NewMeleeTraceInfo.TraceType = MeleeTraceInfo.TraceType;
			NewMeleeTraceInfo.GameplayTag = MeleeTraceInfo.GameplayTag;
			NewMeleeTraceInfo.TraceTimeInterval = MeleeTraceInfo.TraceTimeInterval;
			NewMeleeTraceInfo.TraceTimeCount = 0.0f;
			NewMeleeTraceInfo.PhysicsBodyBoneNames = MeleeTraceInfo.PhysicsBodyBoneNames;
			NewMeleeTraceInfo.TraceDensity = MeleeTraceInfo.PhysicsBodyTraceDensity;
			NewMeleeTraceInfo.SourceMeshComponent = TypedMeshComponent;
			MeleeTraceUpdateByPhysicsBody(NewMeleeTraceInfo);
			OnMeleeTraceStart.Broadcast(NewMeleeTraceInfo.TraceHandle, MeleeTraceInfo.bUseCustomHitDirection, MeleeTraceInfo.CustomHitDirection);
			return;
		}

	}
	
	ensureAlwaysMsgf(false,
		TEXT("None of the USkeletalMeshComponents of %s contain bone or socket with names: %s and %s"),
		*GetNameSafe(GetOwner()),
		*MeleeTraceInfo.StartBoneOrSocketName.ToString(),
		*MeleeTraceInfo.EndBoneOrSocketName.ToString());
}

void UNeonMeleeTraceComponent::InternalEndTrace(uint32 TraceHash)
{
	if (!ensureMsgf(TraceHash != INVALID_HASH, TEXT("Invalid TraceHash used to end trace")))
	{
		return;
	}

	const int32 FoundIndex = ActiveMeleeTraces.IndexOfByPredicate(
		[TraceHash](const FNeonActiveMeleeTraceInfo& ActiveMeleeTraceInfo)
		{
			return TraceHash == ActiveMeleeTraceInfo.TraceHandle.TraceHash;
		});

	if (ensureAlwaysMsgf(FoundIndex != INDEX_NONE,
		TEXT("Attemping to end trace with hash: %u but no trace with hash exist"),
		TraceHash))
	{
		OnMeleeTraceEnd.Broadcast(
			ActiveMeleeTraces[FoundIndex].HitActors.Num(),
			ActiveMeleeTraces[FoundIndex].TraceHandle);
		ActiveMeleeTraces.RemoveAtSwap(FoundIndex);
	}
}

TArray<AActor*> UNeonMeleeTraceComponent::InternalGetActorsHitByTrace(uint32 TraceHash) const
{
	const int32 TraceIndex = ActiveMeleeTraces.IndexOfByPredicate([TraceHash](const FNeonActiveMeleeTraceInfo& TraceInfo)
	{
		return TraceInfo.TraceHandle.TraceHash == TraceHash;
	});

	if (TraceIndex == INDEX_NONE)
	{
		return {};
	}

	TArray<AActor*> OutHitActors;
	for (TWeakObjectPtr<AActor> HitActor : ActiveMeleeTraces[TraceIndex].HitActors)
	{
		if (HitActor.IsValid())
		{
			OutHitActors.Add(HitActor.Get());
		}
	}

	return MoveTemp(OutHitActors);
}

uint32 UNeonMeleeTraceComponent::GetContextHash(const UObject* Context) const
{
	return Context->GetUniqueID();
}

uint32 UNeonMeleeTraceComponent::CalculateNewTraceHash()
{
	static uint32 Hash = INVALID_HASH;
	if (Hash == MAX_uint32)
	{
		Hash = INVALID_HASH;
	}

	++Hash;
	return Hash;
}

uint32 UNeonMeleeTraceComponent::CalculateNewTraceHashWithContext(const uint32 ContextID)
{
	ensureMsgf(!ActiveHashes.Contains(ContextID),
		TEXT("Hash for ContextID=%u already exist in the map. Previous hash is going to be overwritten."), ContextID);
	const uint32 Hash = CalculateNewTraceHash();
	ActiveHashes.Add(ContextID, Hash);
	return Hash;
}

void UNeonMeleeTraceComponent::ReleaseTraceHash(const uint32 ContextID)
{
	ensureMsgf(ActiveHashes.Contains(ContextID), TEXT("Attempt to release hash by ContextID=%u that is not tracked"), ContextID);
	ActiveHashes.Remove(ContextID);
}


uint32 UNeonMeleeTraceComponent::GetTraceHash(const uint32 ContextID) const
{
	if (!ActiveHashes.Contains(ContextID))
	{
		return INVALID_HASH;
	}

	return ActiveHashes[ContextID];
}

bool UNeonMeleeTraceComponent::IsIgnoredClass(const TSubclassOf<AActor>& ActorClass)
{
	for (const auto& IgnoredClass : IgnoredClasses)
	{
		if (ActorClass->IsChildOf(IgnoredClass))
			return true;
	}
	return false;
}

bool UNeonMeleeTraceComponent::IsIgnoredProfileName(const FName& ProfileName)
{
	// is profile name in array of ignored profile names
	return IgnoredCollisionProfileNames.Contains(ProfileName);
}

bool UNeonMeleeTraceComponent::IsWatchedClass(const TSubclassOf<AActor>& ActorClass)
{
	for (const auto& WatchedClass : WatchedClasses)
	{
		if (ActorClass->IsChildOf(WatchedClass))
			return true;
	}
	return false;
}