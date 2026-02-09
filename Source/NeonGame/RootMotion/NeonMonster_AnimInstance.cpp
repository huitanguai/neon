// VMM_NEON_AI_AnimInstance.cpp

#include "NeonMonster_AnimInstance.h"
#include "NeonGame/AI/Character/NeonAICharacter.h" 
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Animation/AnimSequence.h"
// Anim Node Reference Libraries（对应你蓝图的 Convert / Set 节点）
// #include "Runtime/AnimGraphRuntime/Public/AnimNodeReferenceLibrary.h"
#include "Runtime/AnimGraphRuntime/Public//SequenceEvaluatorLibrary.h"
#include "Runtime/AnimGraphRuntime/Public//LayeredBoneBlendLibrary.h"
#include "Tools/NeonLogSetting.h"

UNeonMonster_AnimInstance::UNeonMonster_AnimInstance()
{
}
void UNeonMonster_AnimInstance::TryLinkIKLayer()
{
	NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("[xcAnim] TryLinkIKLayer ENTER, bLinked=%d, IKLayerABP=%s"),
		bLinkedIKLayer ? 1 : 0,
		*GetNameSafe(IKLayerABP));

	if (bLinkedIKLayer) { NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("[xcAnim] return: already linked")); return; }
	if (!IKLayerABP)    { NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("[xcAnim] return: IKLayerABP is null")); return; }

	USkeletalMeshComponent* SkelComp = GetSkelMeshComponent();
	if (!IsValid(SkelComp)) { NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("[xcAnim] return: SkelComp invalid")); return; }

	NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("[xcAnim] before LinkAnimClassLayers"));
	SkelComp->LinkAnimClassLayers(IKLayerABP);
	NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("[xcAnim] after LinkAnimClassLayers"));

	bLinkedIKLayer = true;
}


void UNeonMonster_AnimInstance::UpdateCharacterStateData()
{
	if (!AIChar)
	{
		bIsDeathRagdoll = false;
		bIsTargetedRotationMode = false;
		bIsCloseWeakpoint = false;
		return;
	}

	// 1) IsDeathRagdoll = AICharacter.bDeathRagdoll
	bIsDeathRagdoll = AIChar->IsDeathRagdoll();
	
	// 2) IsTargetedRotationMode —— 你说先不管
	// 如果你不想每帧清它，也可以不改它；这里按“先不管=默认false”处理
	bIsTargetedRotationMode = AIChar->IsTargetedRotationMode4GameplayTag();

	// 3) IsCloseWeakpoint = AllowCloseWeakpoint AND NOT IsInjured AND (LocomotionStatus == Stop)
	const bool bIsInjured = AIChar->IsInjured();
	const bool bLocomotionAllow = (LocomotionStatus == ELocomotionStatus::STOP||
	LocomotionStatus ==ELocomotionStatus::MOVING||
	LocomotionStatus ==ELocomotionStatus::START
	);

	bIsCloseWeakpoint = bAllowCloseWeakpoint && bIsInjured && bLocomotionAllow;

	
	// 4) Look At status
	UpdateAimLookAtStatus();
	
}

#pragma region [Look At]
void UNeonMonster_AnimInstance::UpdateAimLookAtStatus()
// 每个不同的怪物，都需要根据自己的情况，来判断是否允许 Look At 目标，可在蓝图中重写该函数
{
	// 是否允许 Look At 目标，以及AIChar是否有效
	if (!bAllowAimLookAt or !IsValid(AIChar))
	{
		bStartAimLookAtTarget = false;
	}
	K2_UpdateAimLookAtStatus(); // 如果需要激活Aim Look At，请在蓝图中继承该方法并撰写事件逻辑。
}
#pragma endregion

void UNeonMonster_AnimInstance::NativeInitializeAnimation()
{
	// NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("[xcAnim] NativeInitializeAnimation"));
	Super::NativeInitializeAnimation();
	//
	// bLinkedIKLayer = false; 
	// TryLinkIKLayer();
}

void UNeonMonster_AnimInstance::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);
	UpdateCharacterStateData();
	
	// ✅ 包含 Trace 的坡度计算：放在这里（GameThread）安全
	// 如果你 ABP 原来每帧算坡度，就在这儿调用
	//CalculateSlopeAngle(); 当前不需要 @muchen
}

ANeonAICharacter* UNeonMonster_AnimInstance::GetAICharacterBP() const
{
	APawn* PawnOwner = TryGetPawnOwner();
	if (!PawnOwner)
	{
		return nullptr;
	}

	return Cast<ANeonAICharacter>(PawnOwner);
}

void UNeonMonster_AnimInstance::CalculateSlopeAngle()
{
	APawn* PawnOwner = TryGetPawnOwner();
	if (!PawnOwner)
	{
		ImpactNormal = FVector::UpVector;
		return;
	}

	UWorld* World = PawnOwner->GetWorld();
	if (!World)
	{
		ImpactNormal = FVector::UpVector;
		return;
	}

	const FVector ActorLoc = PawnOwner->GetActorLocation();

	const FVector Start = ActorLoc + FVector(0.f, 0.f, TraceStartZ);
	const FVector End   = ActorLoc + FVector(0.f, 0.f, TraceEndZ);

	FHitResult Hit;
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(PawnOwner);

	const bool bHit = UKismetSystemLibrary::SphereTraceSingle(
		World,
		Start,
		End,
		TraceRadius,
		UEngineTypes::ConvertToTraceType(TraceChannel),
		false,
		ActorsToIgnore,
		EDrawDebugTrace::None,
		Hit,
		true
	);

	ImpactNormal = bHit ? Hit.ImpactNormal : FVector::UpVector;
	const FVector N = ImpactNormal.GetSafeNormal();

	// === Pitch（上/下坡）
	const FVector Right = PawnOwner->GetActorRightVector();
	const FVector SlopeForwardDir = FVector::CrossProduct(Right, N).GetSafeNormal();

	const float DotPitch = FMath::Clamp(FVector::DotProduct(SlopeForwardDir, FVector::UpVector), -1.f, 1.f);
	float PitchDeg = FMath::RadiansToDegrees(FMath::Acos(DotPitch));
	PitchDeg += PitchAngleOffset; // 对应你蓝图 ACOSd 后的 +90 / -90

	RawPitchAngle = PitchDeg;

	SlopeUDExplicitTime = FMath::GetMappedRangeValueClamped(
		FVector2D(PitchInMin, PitchInMax),
		FVector2D(0.f, 1.f),
		RawPitchAngle
	);

	// === Roll（左/右坡）
	const FVector Forward = PawnOwner->GetActorForwardVector();
	const FVector SlopeRightDir = FVector::CrossProduct(Forward, N).GetSafeNormal();

	const float DotRoll = FMath::Clamp(FVector::DotProduct(SlopeRightDir, FVector::UpVector), -1.f, 1.f);
	float RollDeg = FMath::RadiansToDegrees(FMath::Acos(DotRoll));

	RawRollAngle = RollDeg;

	SlopeLRExplicitTime = FMath::GetMappedRangeValueClamped(
		FVector2D(RollInA, RollInB),
		FVector2D(0.f, 1.f),
		RawRollAngle
	);
}

void UNeonMonster_AnimInstance::NativeBeginPlay()
{
	Super::NativeBeginPlay();
	bLinkedIKLayer = false; 
	TryLinkIKLayer();
	
	AIChar = GetAICharacterBP();
	if (!AIChar)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Error, TEXT("[%s]: 获取角色蓝图类失败"), *GetNameSafe(this));
	}
	
}

void UNeonMonster_AnimInstance::InitialSlopeUpDownSequence(
	const FAnimUpdateContext& Context,
	const FAnimNodeReference& Node)
{
	FSequenceEvaluatorReference SeqEval;
	bool bOK = false;

	USequenceEvaluatorLibrary::ConvertToSequenceEvaluatorPure(Node, SeqEval, bOK);
	if (!bOK) return;

	if (SlopeUDSequence)
	{
		USequenceEvaluatorLibrary::SetSequence(SeqEval, SlopeUDSequence.Get());
	}
}



void UNeonMonster_AnimInstance::InitialSlopeLeftRightSequence(
	const FAnimUpdateContext& Context,
	const FAnimNodeReference& Node)
{
	FSequenceEvaluatorReference SeqEval;
	bool bOK = false;

	USequenceEvaluatorLibrary::ConvertToSequenceEvaluatorPure(Node, SeqEval, bOK);
	if (!bOK) return;

	if (SlopeLRSequence)
	{
		USequenceEvaluatorLibrary::SetSequence(SeqEval, SlopeLRSequence.Get());
	}
}


void UNeonMonster_AnimInstance::InitialCloseWealpointSequence(
	const FAnimUpdateContext& Context,
	const FAnimNodeReference& Node)
{
	EAnimNodeReferenceConversionResult ConvResult = EAnimNodeReferenceConversionResult::Failed;

	const FSequenceEvaluatorReference SeqEval =
		USequenceEvaluatorLibrary::ConvertToSequenceEvaluator(Node, ConvResult);

	if (ConvResult != EAnimNodeReferenceConversionResult::Succeeded)
		return;

	if (CloseWeakpointSequence)
	{
		USequenceEvaluatorLibrary::SetSequence(SeqEval, CloseWeakpointSequence.Get());
	}
}


void UNeonMonster_AnimInstance::Initial_UpperBodyBlendMask(
	const FAnimUpdateContext& Context,
	const FAnimNodeReference& Node)
{
	EAnimNodeReferenceConversionResult ConvResult = EAnimNodeReferenceConversionResult::Failed;

	const FLayeredBoneBlendReference LBB =
		ULayeredBoneBlendLibrary::ConvertToLayeredBoneBlend(Node, ConvResult);

	if (ConvResult != EAnimNodeReferenceConversionResult::Succeeded)
		return;

	// PoseIndex=0, BlendMaskName="UpperBody"
	ULayeredBoneBlendLibrary::SetBlendMask(Context, LBB, 0, UpperBodyBlendMaskName);
}


USkeleton* UNeonMonster_AnimInstance::GetSkeleton(bool& bInvalidSkeletonIsError)
{
	bInvalidSkeletonIsError = false;

	if (USkeletalMeshComponent* SkelComp = GetSkelMeshComponent())
	{
		if (USkeletalMesh* SkelMesh = SkelComp->GetSkeletalMeshAsset())
		{
			return SkelMesh->GetSkeleton();
		}
	}

	return nullptr;
}


// --------------------------
// LocomotionMontages 接口实现
// --------------------------
void UNeonMonster_AnimInstance::SetLocomotionMontage(ELocomotionStatus Status, UAnimMontage* Montage, int32 NetworkID)
{
	LocomotionMontages.Add(Status, { Montage, NetworkID });
}

TPair<TObjectPtr<UAnimMontage>, int32> UNeonMonster_AnimInstance::GetLocomotionMontagePair(ELocomotionStatus Status) const
{
	if (const TPair<TObjectPtr<UAnimMontage>, int32>* Found = LocomotionMontages.Find(Status))
	{
		return *Found;
	}
	return TPair<TObjectPtr<UAnimMontage>, int32>(nullptr, INDEX_NONE);
}

UAnimMontage* UNeonMonster_AnimInstance::GetLastLocomotionMontage() const
{
	return GetLocomotionMontage(LocomotionStatus);
}

UAnimMontage* UNeonMonster_AnimInstance::GetLocomotionMontage(ELocomotionStatus Status) const
{
	TPair<TObjectPtr<UAnimMontage>, int32> Pair = GetLocomotionMontagePair(Status);
	return Pair.Key.Get();
}

int32 UNeonMonster_AnimInstance::GetLocomotionMontageNetworkID(ELocomotionStatus Status) const
{
	TPair<TObjectPtr<UAnimMontage>, int32> Pair = GetLocomotionMontagePair(Status);
	return Pair.Value;
}
