#include "MontageBlendEditorViewportClient.h"
#include "PreviewScene.h"
#include "SEditorViewport.h"

#include "Animation/AnimBlueprint.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/Skeleton.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "MontageBlendEditorViewport"

// 默认资源路径（后面你可以做 UI 选择，这里先硬编码）
static const TCHAR* GDefaultMontagePath =
	TEXT("/Game/Characters/Heroes/Male/Common/Animations/Rifle/Stand/Actions/Skill/1003/M_AR_ST_rix_drone_release_Stealth_Montage.M_AR_ST_rix_drone_release_Stealth_Montage");

static const TCHAR* GDefaultAnimBPPath =
	TEXT("/Game/Characters/Heroes/Female/Common/Blueprints/ABP_NeonHeroCharacter_Template_New.ABP_NeonHeroCharacter_Template_New");

static float ClampTime01(float T, float MinT, float MaxT)
{
	return FMath::Clamp(T, MinT, MaxT);
}

FMontageBlendEditorViewportClient::FMontageBlendEditorViewportClient(
	FPreviewScene* InPreviewScene,
	const TSharedRef<SEditorViewport>& InEditorViewportWidget)
	: FEditorViewportClient(nullptr, InPreviewScene, InEditorViewportWidget)
	, PreviewScene(InPreviewScene)
{
	AdvancedScene = static_cast<FAdvancedPreviewScene*>(InPreviewScene);
	UE_LOG(LogTemp, Log, TEXT("[MBE] ViewportClient ctor"));

	SetViewLocation(FVector(0.f, -200.f, 120.f));
	SetViewRotation(FRotator(-10.f, 0.f, 0.f));
	InitializePreviewContent();
}

void FMontageBlendEditorViewportClient::Draw(FViewport* InViewport, FCanvas* Canvas)
{
	FEditorViewportClient::Draw(InViewport, Canvas);
}

void FMontageBlendEditorViewportClient::Tick(float DeltaSeconds)
{
	FEditorViewportClient::Tick(DeltaSeconds);

	if (!PreviewScene)
	{
		return;
	}

	// 1) 预览世界必须 Tick（AnimBP/骨骼刷新依赖它）
	if (UWorld* World = PreviewScene->GetWorld())
	{
		World->Tick(LEVELTICK_All, DeltaSeconds);
	}

	// ✅ 关键：不要在 ViewportClient 内部再推进 CurrentTimeSeconds
	// 时间推进统一由 Tool -> SetPreviewTimeSeconds 驱动（避免双时间源互相覆盖）
	ApplyTimelineAtTime(CurrentTimeSeconds, /*bForceEvaluatePose=*/false);
}


void FMontageBlendEditorViewportClient::InitializePreviewContent()
{
	UE_LOG(LogTemp, Log, TEXT("[MBE] ===== InitializePreviewContent ====="));

	if (!PreviewScene)
	{
		UE_LOG(LogTemp, Error, TEXT("[MBE] PreviewScene is null."));
		return;
	}

	UWorld* PreviewWorld = PreviewScene->GetWorld();
	if (!PreviewWorld)
	{
		UE_LOG(LogTemp, Error, TEXT("[MBE] PreviewWorld is null."));
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("[MBE] PreviewWorld: %s"), *PreviewWorld->GetName());

	// 1) Load Montage（用于拿 Skeleton/PreviewMesh）
	// const TCHAR* MontagePath =
	// 	TEXT("/Game/Characters/Heroes/Male/Common/Animations/Rifle/Stand/Actions/Skill/1003/M_AR_ST_rix_drone_release_Stealth_Montage.M_AR_ST_rix_drone_release_Stealth_Montage");

	UAnimMontage* Montage = LoadObject<UAnimMontage>(nullptr, GDefaultMontagePath);
	if (!Montage)
	{
		UE_LOG(LogTemp, Error, TEXT("[MBE] Failed to load montage: %s"), GDefaultMontagePath);
		return;
	}

	const float MontageLen = Montage->GetPlayLength();
	UE_LOG(LogTemp, Log, TEXT("[MBE] Loaded Montage: %s  Len=%.3f"), *Montage->GetFullName(), MontageLen);

	USkeleton* MontageSkeleton = Montage->GetSkeleton();
	UE_LOG(LogTemp, Log, TEXT("[MBE] Montage Skeleton: %s"), MontageSkeleton ? *MontageSkeleton->GetName() : TEXT("NULL"));

	// 2) Load AnimBP
	// const TCHAR* AnimBPPath =
	// 	TEXT("/Game/Characters/Heroes/Female/Common/Blueprints/ABP_NeonHero_MontageBlend.ABP_NeonHero_MontageBlend");

	UAnimBlueprint* AnimBP = LoadObject<UAnimBlueprint>(nullptr, GDefaultAnimBPPath);
	if (!AnimBP || !AnimBP->GeneratedClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[MBE] Failed to load AnimBP or GeneratedClass null: %s"), GDefaultAnimBPPath);
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("[MBE] Loaded AnimBlueprint: %s"), *AnimBP->GetFullName());
	UE_LOG(LogTemp, Log, TEXT("[MBE] AnimBP GeneratedClass: %s"), *AnimBP->GeneratedClass->GetClassPathName().ToString());

	// 3) 找 PreviewMesh：优先 Montage / Skeleton / AnimBP
	USkeletalMesh* PreviewMesh = nullptr;
	if (Montage) PreviewMesh = Montage->GetPreviewMesh(true);
	if (!PreviewMesh && MontageSkeleton) PreviewMesh = MontageSkeleton->GetPreviewMesh(true);
	if (!PreviewMesh && AnimBP) PreviewMesh = AnimBP->GetPreviewMesh(true);

	if (!PreviewMesh)
	{
		UE_LOG(LogTemp, Error, TEXT("[MBE] Failed to find PreviewMesh."));
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("[MBE] PreviewMesh: %s"), *PreviewMesh->GetName());

	// 4) 创建 PreviewMeshComponent（直接挂 PreviewScene）
	if (PreviewMeshComponent)
	{
		PreviewScene->RemoveComponent(PreviewMeshComponent);
		PreviewMeshComponent->DestroyComponent();
		PreviewMeshComponent = nullptr;
	}

	PreviewMeshComponent = NewObject<USkeletalMeshComponent>(GetTransientPackage(), USkeletalMeshComponent::StaticClass());
	check(PreviewMeshComponent);

	PreviewMeshComponent->SetSkeletalMesh(PreviewMesh);
	PreviewMeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	PreviewMeshComponent->SetVisibility(true);
	PreviewMeshComponent->SetHiddenInGame(false);

	PreviewMeshComponent->RegisterComponentWithWorld(PreviewWorld);
	PreviewScene->AddComponent(PreviewMeshComponent, FTransform::Identity);

	PreviewMeshComponent->SetComponentTickEnabled(true);
	PreviewMeshComponent->PrimaryComponentTick.bCanEverTick = true;
	PreviewMeshComponent->MeshComponentUpdateFlag = EMeshComponentUpdateFlag::AlwaysTickPoseAndRefreshBones;
	PreviewMeshComponent->bPauseAnims = false;

	PreviewMeshComponent->SetAnimInstanceClass(AnimBP->GeneratedClass);

	UE_LOG(LogTemp, Log, TEXT("[MBE] PreviewMeshComponent ready. Skeleton=%s"),
		PreviewMeshComponent->GetSkeletalMeshAsset() && PreviewMeshComponent->GetSkeletalMeshAsset()->GetSkeleton()
			? *PreviewMeshComponent->GetSkeletalMeshAsset()->GetSkeleton()->GetName()
			: TEXT("NULL"));

	// 5) 默认塞一个 clip（后续由 UI 拖入替换）
	RuntimeClips.Reset();

	FMBERuntimeClip C;
	C.Montage   = Montage;
	C.StartTime = 0.f;
	C.Duration  = Montage->GetPlayLength();
	C.PlayRate  = 1.f;
	C.SlotName  = NAME_None;
	C.bEnabled  = true;
	RuntimeClips.Add(C);

	CurrentPreviewMontage = Montage;

	// 6) 初始化总时长
	TotalRangeSeconds = FMath::Max(1.f, C.StartTime + C.Duration);
	CurrentTimeSeconds = 0.f;
	bPlaying = false;

	// 7) “先把 montage instance 建起来”，但不靠它自己跑（我们靠时间轴驱动）
	if (UAnimInstance* AnimInstance = PreviewMeshComponent->GetAnimInstance())
	{
		EnsureMontageInstancePlaying(AnimInstance, Montage);

		UE_LOG(LogTemp, Log, TEXT("[MBE] AnimInstance created: %s"), *AnimInstance->GetName());
		UE_LOG(LogTemp, Log, TEXT("[MBE] EnsureMontageInstancePlaying done."));
	}

	// 8) 强制评估 0 秒 pose
	ApplyTimelineAtTime(0.f, /*bForceEvaluatePose=*/true);

	UE_LOG(LogTemp, Log, TEXT("[MBE] InitializePreviewContent finished. TotalRange=%.3f"), TotalRangeSeconds);
}

float FMontageBlendEditorViewportClient::GetPreviewMontageLength() const
{
	if (CurrentPreviewMontage)
	{
		return CurrentPreviewMontage->GetPlayLength();
	}
	return TotalRangeSeconds;
}

void FMontageBlendEditorViewportClient::SetIsPlaying(bool bInPlaying)
{
	bPlaying = bInPlaying;
	UE_LOG(LogTemp, Log, TEXT("[MBE] SetIsPlaying=%d"), bPlaying ? 1 : 0);
}

void FMontageBlendEditorViewportClient::SetRuntimeClips(const TArray<FMBERuntimeClip>& InClips)
{
	RuntimeClips = InClips;

	// 重新算总范围
	TotalRangeSeconds = 1.f;
	for (const FMBERuntimeClip& C : RuntimeClips)
	{
		if (C.Montage.IsValid())
		{
			const float End = C.StartTime + FMath::Max(0.f, C.Duration);
			TotalRangeSeconds = FMath::Max(TotalRangeSeconds, End);
		}
	}

	CurrentTimeSeconds = ClampTime01(CurrentTimeSeconds, 0.f, TotalRangeSeconds);

	UE_LOG(LogTemp, Log, TEXT("[MBE] SetRuntimeClips: Num=%d TotalRange=%.3f"), RuntimeClips.Num(), TotalRangeSeconds);
}

void FMontageBlendEditorViewportClient::SetPreviewTimeSeconds(float InSeconds)
{
	// 这里直接 Clamp + 顺便暂停（跟官方体验一致）
	if (InSeconds < 0.f)
	{
		InSeconds = 0.f;
		bPlaying = false;
	}

	CurrentTimeSeconds = ClampTime01(InSeconds, 0.f, TotalRangeSeconds);

	// ✅ scrub 时立刻对齐 pose
	ApplyTimelineAtTime(CurrentTimeSeconds, /*bForceEvaluatePose=*/true);

	UE_LOG(LogTemp, Verbose, TEXT("[MBE] SetPreviewTimeSeconds=%.3f (forced evaluate)"), CurrentTimeSeconds);
}

void FMontageBlendEditorViewportClient::SetPreviewMontagePositionSeconds(float InSeconds)
{
	// 旧接口保留：只控制一个 montage
	if (!PreviewMeshComponent || !CurrentPreviewMontage)
	{
		return;
	}

	if (UAnimInstance* AnimInstance = PreviewMeshComponent->GetAnimInstance())
	{
		AnimInstance->Montage_SetPosition(CurrentPreviewMontage, InSeconds);
		ForceEvaluatePoseThisFrame();
	}
}

// void FMontageBlendEditorViewportClient::EnsureMontageInstancePlaying(UAnimInstance* AnimInstance, UAnimMontage* Montage)
// {
// 	if (!AnimInstance || !Montage) return;
//
// 	// ✅ 只在未激活时 Play 一次，避免每帧 Montage_Play 重置实例/触发互斥
// 	if (!AnimInstance->Montage_IsActive(Montage))
// 	{
// 		constexpr float PlayRateZero = 0.f;
//
// 		const float Result = AnimInstance->Montage_Play(
// 			Montage,
// 			PlayRateZero,
// 			EMontagePlayReturnType::MontageLength,
// 			/*InTimeToStartMontageAt*/0.f,
// 			/*bStopAllMontages*/false
// 		);
//
// 		if (Result <= 0.f)
// 		{
// 			UE_LOG(LogTemp, Warning, TEXT("[MBE] Montage_Play failed: %s"), *Montage->GetName());
// 			return;
// 		}
//
// 		// 让它保持“可 SetPosition 的 Active 状态”，但不自动走
// 		AnimInstance->Montage_Pause(Montage);
// 	}
//
// 	// 再保险：永远 0 倍速（防止外部逻辑改掉）
// 	AnimInstance->Montage_SetPlayRate(Montage, 0.f);
// }
void FMontageBlendEditorViewportClient::EnsureMontageInstancePlaying(UAnimInstance* AnimInstance, UAnimMontage* Montage)
{
	if (!AnimInstance || !Montage)
	{
		return;
	}

	// ✅ 关键：防止重入（Montage_Play -> OnMontageStarted -> 你的回调里又触发 Montage_Play/Ensure）
	// 这个重入就是你截图里卡死的典型原因
	static bool bInEnsure = false;
	if (bInEnsure)
	{
		return;
	}
	TGuardValue<bool> ReentryGuard(bInEnsure, true);

	// ✅ 已经 Active 了就不要再 Play（避免反复触发 Started）
	if (!AnimInstance->Montage_IsActive(Montage))
	{
		constexpr float PlayRateZero = 0.f;

		const float Result = AnimInstance->Montage_Play(
			Montage,
			PlayRateZero,
			EMontagePlayReturnType::MontageLength,
			/*InTimeToStartMontageAt*/0.f,
			/*bStopAllMontages*/false
		);

		if (Result <= 0.f)
		{
			UE_LOG(LogTemp, Warning, TEXT("[MBE] Montage_Play failed: %s"), *Montage->GetName());
			return;
		}

		// 保持可 SetPosition 的 Active 状态，但不自动走
		AnimInstance->Montage_Pause(Montage);
	}

	// 再保险：永远 0 倍速（防止外部逻辑改掉）
	AnimInstance->Montage_SetPlayRate(Montage, 0.f);
}


void FMontageBlendEditorViewportClient::ApplyTimelineAtTime(float GlobalTimeSeconds, bool bForceEvaluatePose)
{
	if (!PreviewMeshComponent) return;

	UAnimInstance* AnimInstance = PreviewMeshComponent->GetAnimInstance();
	if (!AnimInstance) return;

	bool bAnyHit = false;

	for (const FMBERuntimeClip& C : RuntimeClips)
	{
		if (!C.bEnabled) continue;

		UAnimMontage* M = C.Montage.Get();
		if (!M) continue;

		const float ClipStart = C.StartTime;
		const float ClipDur   = FMath::Max(0.f, C.Duration);
		const float ClipEnd   = ClipStart + ClipDur;

		const bool bHit = (GlobalTimeSeconds >= ClipStart && GlobalTimeSeconds <= ClipEnd);

		if (!bHit)
		{
			// ✅ 未命中：必须 Stop，才能保证“不参与 ABP 计算”
			if (AnimInstance->Montage_IsActive(M))
			{
				AnimInstance->Montage_Stop(0.f, M);
			}
			continue;
		}

		bAnyHit = true;

		// ✅ 命中：参与计算
		EnsureMontageInstancePlaying(AnimInstance, M);

		float LocalT = (GlobalTimeSeconds - ClipStart) * FMath::Max(0.0001f, C.PlayRate);
		LocalT = FMath::Clamp(LocalT, 0.f, M->GetPlayLength());

		AnimInstance->Montage_SetPosition(M, LocalT);

		// 保证不会自己推进
		AnimInstance->Montage_SetPlayRate(M, 0.f);
		AnimInstance->Montage_Pause(M);
	}

	// 图三：一个都没命中 => 已经在循环里把所有 Active 的都 Stop 了
	if (bForceEvaluatePose)
	{
		ForceEvaluatePoseThisFrame();
	}
}



void FMontageBlendEditorViewportClient::ForceEvaluatePoseThisFrame()
{
	// ✅ 这一步就是你“时间和 pose 对不上”的根因修复
	if (!PreviewMeshComponent)
	{
		return;
	}

	// 0 秒 tick，强制把当前 AnimInstance 的状态评估到骨骼
	PreviewMeshComponent->TickAnimation(0.f, false);
	PreviewMeshComponent->RefreshBoneTransforms();
	PreviewMeshComponent->FinalizeBoneTransform();
	PreviewMeshComponent->UpdateComponentToWorld();
	PreviewMeshComponent->MarkRenderTransformDirty();
	PreviewMeshComponent->MarkRenderDynamicDataDirty();

	UE_LOG(LogTemp, Verbose, TEXT("[MBE] ForceEvaluatePoseThisFrame"));
}

void FMontageBlendEditorViewportClient::SetPreviewMesh(USkeletalMesh* NewMesh)
{
}

void FMontageBlendEditorViewportClient::SetPreviewMontage(UAnimMontage* InMontage)
{
	if (!InMontage)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MBE] SetPreviewMontage: InMontage is null"));
		return;
	}

	if (!PreviewScene || !PreviewScene->GetWorld())
	{
		UE_LOG(LogTemp, Error, TEXT("[MBE] SetPreviewMontage: PreviewScene/World invalid"));
		return;
	}

	// 1) 确保 mesh comp 存在
	if (!PreviewMeshComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MBE] SetPreviewMontage: PreviewMeshComponent is null, re-init"));
		InitializePreviewContent();
		if (!PreviewMeshComponent) return;
	}

	// 2) 选一个“与 Montage 匹配”的预览 Mesh
	USkeletalMesh* NewMesh = InMontage->GetPreviewMesh(true);
	if (!NewMesh)
	{
		if (USkeleton* Sk = InMontage->GetSkeleton())
		{
			NewMesh = Sk->GetPreviewMesh(true);
		}
	}

	if (!NewMesh)
	{
		UE_LOG(LogTemp, Error, TEXT("[MBE] SetPreviewMontage: No preview mesh for %s"), *InMontage->GetName());
		return;
	}

	// 3) 如果 Skeleton 不一致，就换 mesh
	USkeleton* MontageSk = InMontage->GetSkeleton();
	USkeleton* MeshSk = nullptr;
	if (PreviewMeshComponent->GetSkeletalMeshAsset())
	{
		MeshSk = PreviewMeshComponent->GetSkeletalMeshAsset()->GetSkeleton();
	}

	UE_LOG(LogTemp, Warning, TEXT("[MBE] SetPreviewMontage SkeletonCheck: MontageSk=%s MeshSk=%s NewMesh=%s"),
		MontageSk ? *MontageSk->GetName() : TEXT("NULL"),
		MeshSk ? *MeshSk->GetName() : TEXT("NULL"),
		*NewMesh->GetName());

	if (MeshSk != MontageSk)
	{
		UE_LOG(LogTemp, Log, TEXT("[MBE] SetPreviewMontage: Switching Preview Mesh -> %s"), *NewMesh->GetName());
		PreviewMeshComponent->SetSkeletalMesh(NewMesh);

		// 强制重新初始化 anim instance（避免旧 instance 缓存残留）
		PreviewMeshComponent->InitAnim(true);
	}

	// 4) 更新当前 montage & runtime clips
	CurrentPreviewMontage = InMontage;
	RuntimeClips.Reset();

	FMBERuntimeClip C;
	C.Montage   = InMontage;
	C.StartTime = 0.f;
	C.Duration  = InMontage->GetPlayLength();
	C.PlayRate  = 1.f;
	C.bEnabled  = true;
	RuntimeClips.Add(C);

	TotalRangeSeconds  = FMath::Max(1.f, C.Duration);
	CurrentTimeSeconds = 0.f;
	bPlaying           = false;

	UE_LOG(LogTemp, Log, TEXT("[MBE] SetPreviewMontage: %s Len=%.3f"), *InMontage->GetName(), C.Duration);

	// 5) 确保 montage instance + 评估 0 秒 pose
	if (UAnimInstance* AI = PreviewMeshComponent->GetAnimInstance())
	{
		EnsureMontageInstancePlaying(AI, InMontage);
	}

	ApplyTimelineAtTime(0.f, true);
}

