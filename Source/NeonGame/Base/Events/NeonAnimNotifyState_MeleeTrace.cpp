#include "NeonAnimNotifyState_MeleeTrace.h"

#include "DrawDebugHelpers.h"
#include "KismetTraceUtils.h"
#include "AbilitySystem/Abilities/AI/NeonAIAbilitySettings.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Base/Components/NeonMeleeTraceCommon.h"
#include "Base/Components/NeonMeleeTraceComponent.h"
#include "Character/CharacterComponent/NeonHeroHitComponent.h"
#include "Character/CharacterComponent/NeonHeroUIComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "PhysicsEngine/SphylElem.h"

static TAutoConsoleVariable<bool> CVarNeonEnableHitMissedDebug(TEXT("Neon.EnableHitMissedDebug"), false, TEXT("Enable Debug on Hit-Missed."));

void UNeonAnimNotifyState_MeleeTrace::NotifyBegin(USkeletalMeshComponent* MeshComp,
                                                  UAnimSequenceBase* Animation,
                                                  float TotalDuration,
                                                  const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if(MeshComp == nullptr)
		return;

	if (const AActor* OwnerActor = MeshComp->GetOwner())
	{
		if (UNeonMeleeTraceComponent* MeleeTraceComponent = OwnerActor->FindComponentByClass<UNeonMeleeTraceComponent>())
		{
			if (!ensure(MeleeTraceInfo.TraceShape->IsValidLowLevelFast()))
			{
				UE_LOG(LogNeonMeleeTrace,
					Error,
					TEXT("Invalid trace shape defined in a MeleeTrace anim notify for animation %s"),
					*Animation->GetName());
			}

			MeleeTraceComponent->StartTraceWithContext(MeleeTraceInfo, this);

			UE_LOG(LogNeonMeleeTrace, Log,
				TEXT("UNeonAnimNotifyState_MeleeTrace NotifyBegin: Owner: %s, Animation: %s VisibilityBasedAnimTickOption: %d"),
				*OwnerActor->GetName(), *Animation->GetName(), MeshComp->VisibilityBasedAnimTickOption);
		}
#if WITH_EDITOR
		else if (bShouldDrawDebugInEditor)
		{
			if (MeshComp->DoesSocketExist(MeleeTraceInfo.StartBoneOrSocketName)
				&& MeshComp->DoesSocketExist(MeleeTraceInfo.EndBoneOrSocketName))
			{
				DebugMeshComponent = MeshComp;
			}
			else
			{
				TArray<USceneComponent*> ChildrenComponents;
				MeshComp->GetChildrenComponents(true, ChildrenComponents);
				for (USceneComponent* ChildComponent : ChildrenComponents)
				{
					if (auto* TypedMeshComponent = Cast<UMeshComponent>(ChildComponent))
					{
						if (TypedMeshComponent->DoesSocketExist(MeleeTraceInfo.StartBoneOrSocketName)
							&& TypedMeshComponent->DoesSocketExist(MeleeTraceInfo.EndBoneOrSocketName))
						{
							DebugMeshComponent = TypedMeshComponent;
						}
					}
				}
			}

		}
#endif
	}
}

void UNeonAnimNotifyState_MeleeTrace::NotifyEnd(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (const AActor* OwnerActor = MeshComp->GetOwner())
	{
		if (UNeonMeleeTraceComponent* MeleeTraceComponent = OwnerActor->FindComponentByClass<UNeonMeleeTraceComponent>())
		{
			MeleeTraceComponent->EndTraceWithContext(this);
		}
	}

#if WITH_EDITOR
	DebugMeshComponent.Reset();
	PreviousFrameSamples.Reset();
	PreviousFramePhysicsBodyStates.Reset();
#endif

	if (MeshComp && MeshComp->GetOwner())
	{
		NotifyDatas.RemoveAll(FNotifyData::Predicate(MeshComp->GetOwner()->GetUniqueID(), GetUniqueID()));
	}
}

void UNeonAnimNotifyState_MeleeTrace::NotifyTick(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	float FrameDeltaTime,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

#if WITH_EDITOR
	if (DebugMeshComponent.IsValid() && bShouldDrawDebugInEditor)
	{
		if (MeleeTraceInfo.TraceType == ENeonMeleeTraceType::Default)
		{
			const UWorld* World = MeshComp->GetWorld();
			FCollisionShape CollisionShape;
			if (MeleeTraceInfo.TraceShape)
			{
				CollisionShape = MeleeTraceInfo.TraceShape->CreateCollisionShape();
			}
		
			TArray<FVector> Samples;
			const FQuat Rotation = DebugMeshComponent->GetSocketQuaternion(MeleeTraceInfo.StartBoneOrSocketName);
			UNeonMeleeTraceComponent::GetTraceSamples(DebugMeshComponent.Get(),
				MeleeTraceInfo.TraceDensity,
				MeleeTraceInfo.StartBoneOrSocketName,
				MeleeTraceInfo.EndBoneOrSocketName,
				Samples);
			if (PreviousFrameSamples.Num() == Samples.Num())
			{
				for (int32 Index = 0; Index < Samples.Num(); Index++)
				{
					NeonMeleeTrace::DrawDebugTrace(World,
						CollisionShape,
						FTransform(Rotation, PreviousFrameSamples[Index]),
						FTransform(Rotation, Samples[Index]),
						EDrawDebugTrace::ForDuration,
						false,
						{},
						DebugDrawDuration);	
				}
			}

			PreviousFrameSamples = MoveTemp(Samples);
		}
	}

	if (MeleeTraceInfo.TraceType == ENeonMeleeTraceType::PhysicsBody)
	{
		if (bShouldDrawDebugInEditor)
		{
			if (MeshComp->GetWorld() && (MeshComp->GetWorld()->WorldType == EWorldType::EditorPreview))
			{
				DrawDebugByPhysicsBody(MeshComp);
			}
		}
	}
#endif

	ProcessingHitMissLogic(MeshComp, FrameDeltaTime);
}

void UNeonAnimNotifyState_MeleeTrace::ProcessingHitMissLogic(USkeletalMeshComponent* MeshComp, float FrameDeltaTime)
{
	if (MeshComp == nullptr)
	{
		return;
	}

	if (MeshComp->GetWorld() == nullptr)
	{
		return;
	}
	
	if (MeshComp->GetOwner() == nullptr)
	{
		return;
	}

	ACharacter* LocalPlayerCharacter = UGameplayStatics::GetPlayerCharacter(MeshComp, 0);
	
	if (LocalPlayerCharacter == nullptr)
	{
		return;
	}
	
	if (!(LocalPlayerCharacter->IsLocallyControlled() || LocalPlayerCharacter->GetNetMode() == NM_Standalone))
	{
		return;
	}
	
	UNeonHeroHitComponent* HeroHitComponent = LocalPlayerCharacter->FindComponentByClass<UNeonHeroHitComponent>();
	UNeonHeroUIComponent* HeroUIComponent = LocalPlayerCharacter->FindComponentByClass<UNeonHeroUIComponent>();

	if (HeroHitComponent == nullptr)
	{
		return;
	}

	if (HeroHitComponent->GetHitConfig() == nullptr)
	{
		return;
	}
	
	if (HeroUIComponent == nullptr)
	{
		return;
	}
	
	if (!HeroHitComponent->GetHitConfig()->bEnableHitMissed)
	{
		return;
	}
	
	if (LocalPlayerCharacter->GetCapsuleComponent() == nullptr)
	{
		return;
	}
	
	FNotifyData* NotifyDataPtr = NotifyDatas.FindByPredicate(FNotifyData::Predicate(MeshComp->GetOwner()->GetUniqueID(), GetUniqueID()));
	
	/** 已经触发过受击未命中，无需在触发 */
	if (NotifyDataPtr && NotifyDataPtr->bMissHitActivates)
	{
		return;
	}
	
	FVector StartBoneLocation = MeshComp->GetSocketLocation(MeleeTraceInfo.StartBoneOrSocketName);
	FVector EndBoneLocation = MeshComp->GetSocketLocation(MeleeTraceInfo.EndBoneOrSocketName);

	FVector BoxExtent = HeroHitComponent->GetHitConfig()->HitMissedBoxExtent;
	FVector MidPoint = (StartBoneLocation + EndBoneLocation) * 0.5f;

	if (NotifyDataPtr == nullptr)
	{
		/** 跳过第一帧检测，用于缓存数据 */
		FNotifyData NotifyData;
		NotifyData.ActorUniqueID = MeshComp->GetOwner()->GetUniqueID();
		NotifyData.AnimNotifyStateUniqueID = GetUniqueID();
		NotifyDataPtr = &NotifyDatas.Add_GetRef(NotifyData);
		NotifyDataPtr->PreviousTraceMidPoint = MidPoint;
		return;
	}

#if WITH_EDITOR
	if (CVarNeonEnableHitMissedDebug.GetValueOnGameThread())
	{
		DrawDebugSphere(MeshComp->GetWorld(), MidPoint, 5.f, 10, FColor::Yellow, false, FrameDeltaTime + 1.f, 0, 0); 
		DrawDebugBox(MeshComp->GetWorld(), LocalPlayerCharacter->GetActorLocation(), BoxExtent, FColor::Red, false, FrameDeltaTime + 1.f, 0, 1.f);
	}
#endif
	
	if (UKismetMathLibrary::IsPointInBox(MidPoint, LocalPlayerCharacter->GetActorLocation(), BoxExtent))
	{
		FVector PlayerBoxExtent;
		PlayerBoxExtent.X = LocalPlayerCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius();
		PlayerBoxExtent.Y = LocalPlayerCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius();
		PlayerBoxExtent.Z = LocalPlayerCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

#if WITH_EDITOR
		if (CVarNeonEnableHitMissedDebug.GetValueOnGameThread())
		{
			DrawDebugBox(MeshComp->GetWorld(), LocalPlayerCharacter->GetActorLocation(), PlayerBoxExtent, FColor::Red, false, FrameDeltaTime + 1.f, 0, 1.f);
		}
#endif
		
		// 命中玩家范围框无效命中
		if (UKismetMathLibrary::IsPointInBox(MidPoint, LocalPlayerCharacter->GetActorLocation(), PlayerBoxExtent))
		{
			return;
		}

		// 3D世界空间方向（例如：角色的前进方向）
		FVector WorldDirection = (MidPoint - NotifyDataPtr->PreviousTraceMidPoint).GetSafeNormal(); // 或者任何3D方向向量

		// 缓存上一帧的检测点
		NotifyDataPtr->PreviousTraceMidPoint = MidPoint;

		// 将世界方向转换到摄像机局部空间
		FVector CameraSpaceDirection = LocalPlayerCharacter->GetActorRotation().UnrotateVector(WorldDirection);

		// 忽略Z轴，得到2D方向
		FVector2D ScreenDirection = FVector2D(CameraSpaceDirection.Y, CameraSpaceDirection.X).GetSafeNormal();
		HeroUIComponent->HandleHitMissedHUD(ScreenDirection);
		NotifyDataPtr->bMissHitActivates = true;
	}
}

#if WITH_EDITOR
void UNeonAnimNotifyState_MeleeTrace::DrawDebugByPhysicsBody(USkeletalMeshComponent* MeshComp)
{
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
    for (const FName& BoneName : MeleeTraceInfo.PhysicsBodyBoneNames)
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
    if (PreviousFramePhysicsBodyStates.Num() <= 0)
    {
    	//更新上一帧的状态为当前帧，为下一次Tick做准备
    	PreviousFramePhysicsBodyStates = CurrentFrameCapsuleStates;
    	return;
    }

	
	FCollisionQueryParams CollisionQueryParams(SCENE_QUERY_STAT(MeleeTraceUpdate), true, MeshComp->GetOwner());
	CollisionQueryParams.bReturnPhysicalMaterial = true;

	TArray<FHitResult> HitResults;
    for (const TPair<FName, TArray<FNeonPhysicsBodyState>> Pair: CurrentFrameCapsuleStates)
    {
    	FName BoneName = Pair.Key;
    	const TArray<FNeonPhysicsBodyState> CurrentCapsules = Pair.Value;
    	const TArray<FNeonPhysicsBodyState>* PreviousCapsulesPtr = PreviousFramePhysicsBodyStates.Find(BoneName);

    	bool bSucceed = PreviousCapsulesPtr && PreviousCapsulesPtr->Num() == CurrentCapsules.Num();
    	
    	if (!bSucceed)
    	{
    		continue;
    	}

    	HitResults.Reset();
    	for (int32 i = 0; i < CurrentCapsules.Num(); ++i)
    	{
    		const FNeonPhysicsBodyState& PrevState = (*PreviousCapsulesPtr)[i];
    		const FNeonPhysicsBodyState& CurrState = CurrentCapsules[i];
    		
    		bool bHit = UNeonMeleeTraceComponent::SweepCapsuleWithRotationByPhysicsBody(
    			HitResults,
    			MeshComp->GetWorld(),
    			ECC_Visibility,
    			PrevState,
    			CurrState,
    			CollisionQueryParams,
    			MeleeTraceInfo.PhysicsBodyTraceDensity,
    			bShouldDrawDebugInEditor,
    			DebugDrawDuration);
    	}
	}

	//更新上一帧的状态为当前帧，为下一次Tick做准备
	PreviousFramePhysicsBodyStates = CurrentFrameCapsuleStates;
}
#endif
