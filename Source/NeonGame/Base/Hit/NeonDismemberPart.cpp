// Fill out your copyright notice in the Description page of Project Settings.

#include "Base/Hit/NeonDismemberPart.h"
#include "Components/SkeletalMeshComponent.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Base/Hit/NeonAICorpseManagerSubsystem.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Base/Hit/NeonDismemberPartAnimInstance.h"
#include "DrawDebugHelpers.h"
#include "Components/DecalComponent.h"
#include "NiagaraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "Tools/NeonLogSetting.h"

static TAutoConsoleVariable<bool> CVarNeonAIDismemberShouldDrawDebug(TEXT("Neon.AIDismember.ShouldDrawDebug"),
	false,
	TEXT("When set to true or 1 will draw debug drawings of body dismember impulse. Set to false or 0 to disable."));

static TAutoConsoleVariable<float> CVarNeonAIDismemberDrawDebugDuration(TEXT("Neon.AIDismember.DrawDebugDuration"),
	8.0f,
	TEXT("Defines how long debug drawings will be visible in the viewport."));


// ========== FDismemberPartTickState 方法实现 ========== Start

#pragma region FDismemberPartTickState

void FDismemberPartTickState::Reset()
{
	DestroyDelayStartTime = -1.0f;
	DestroyDelayDuration = 0.0f;
	EnablePhysDelayStartTime = -1.0f;
	EnablePhysDelayDuration = 0.0f;
	bEnableMainBodyPhysNextTick = false;
	bEnablePhysNextTick = false;
	bApplyImpulseNextTick = false;
	PendingImpulse = FVector::ZeroVector;
	PendingBoneName = NAME_None;
	PendingUpwardAngle = -1.0f;
}

void FDismemberPartTickState::SetDestroyDelay(float CurrentTime, float Duration)
{
	DestroyDelayStartTime = CurrentTime;
	DestroyDelayDuration = Duration;
}

void FDismemberPartTickState::SetDestroyDelayFromStartTime(float StartTime, float Duration)
{
	DestroyDelayStartTime = StartTime;
	DestroyDelayDuration = Duration;
}

void FDismemberPartTickState::ClearDestroyDelay()
{
	DestroyDelayStartTime = -1.0f;
	DestroyDelayDuration = 0.0f;
}

bool FDismemberPartTickState::IsDestroyDelaySet() const
{
	return DestroyDelayStartTime >= 0.0f && DestroyDelayDuration > 0.0f;
}

void FDismemberPartTickState::SetEnablePhysDelay(float CurrentTime, float Duration)
{
	EnablePhysDelayStartTime = CurrentTime;
	EnablePhysDelayDuration = Duration;
}

void FDismemberPartTickState::ClearEnablePhysDelay()
{
	EnablePhysDelayStartTime = -1.0f;
	EnablePhysDelayDuration = 0.0f;
}

bool FDismemberPartTickState::IsEnablePhysDelaySet() const
{
	return EnablePhysDelayStartTime >= 0.0f && EnablePhysDelayDuration > 0.0f;
}

void FDismemberPartTickState::SetEnableMainBodyPhysNextTick()
{
	bEnableMainBodyPhysNextTick = true;
}

void FDismemberPartTickState::ClearEnableMainBodyPhysNextTick()
{
	bEnableMainBodyPhysNextTick = false;
}

bool FDismemberPartTickState::IsEnableMainBodyPhysNextTickSet() const
{
	return bEnableMainBodyPhysNextTick;
}

void FDismemberPartTickState::SetEnablePhysNextTick()
{
	bEnablePhysNextTick = true;
}

void FDismemberPartTickState::ClearEnablePhysNextTick()
{
	bEnablePhysNextTick = false;
}

bool FDismemberPartTickState::IsEnablePhysNextTickSet() const
{
	return bEnablePhysNextTick;
}

void FDismemberPartTickState::SetApplyImpulseNextTick(const FVector& Impulse, const FName& BoneName, float UpwardAngle)
{
	bApplyImpulseNextTick = true;
	PendingImpulse = Impulse;
	PendingBoneName = BoneName;
	PendingUpwardAngle = UpwardAngle;
}

void FDismemberPartTickState::ClearApplyImpulseNextTick()
{
	bApplyImpulseNextTick = false;
	PendingImpulse = FVector::ZeroVector;
	PendingBoneName = NAME_None;
	PendingUpwardAngle = -1.0f;
}

bool FDismemberPartTickState::IsApplyImpulseNextTickSet() const
{
	return bApplyImpulseNextTick;
}

#pragma endregion

// ========== FDismemberPartTickState 方法实现 ========== End


// Sets default values
ANeonDismemberPart::ANeonDismemberPart()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = false;
	RootMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("GorePart"));
	if (RootMeshComponent)
	{
		RootMeshComponent->AlwaysLoadOnClient = true;
		RootMeshComponent->AlwaysLoadOnServer = false;
		RootMeshComponent->bOwnerNoSee = false;
		RootMeshComponent->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
		RootMeshComponent->bCastDynamicShadow = true;
		RootMeshComponent->bAffectDynamicIndirectLighting = true;
		RootMeshComponent->bDisableClothSimulation = true;
		RootMeshComponent->PrimaryComponentTick.TickGroup = TG_PrePhysics;
		static FName MeshCollisionProfileName(TEXT("LyraPawnMesh"));
		RootMeshComponent->SetCollisionProfileName(MeshCollisionProfileName);
		RootMeshComponent->SetGenerateOverlapEvents(false);
		RootMeshComponent->SetCanEverAffectNavigation(false);
	}
	IsInitialized = false;
}

// Called when the game starts or when spawned
void ANeonDismemberPart::BeginPlay()
{
	Super::BeginPlay();
	
	// 使用 Tick 替代定时器；优先与主体 AI 的 DeathCountdownDuration 对齐
	UWorld* World = GetWorld();
	if (World)
	{
		if (OwnerDeathStartTime >= 0.0f && OwnerDeathCountdownDuration > 0.0f)
		{
			TickState.SetDestroyDelayFromStartTime(OwnerDeathStartTime, OwnerDeathCountdownDuration);
		}
		else if (AliveTime > 0.0f)
		{
			TickState.SetDestroyDelay(World->GetTimeSeconds(), AliveTime);
		}
	}
	
	// 注册残肢到尸体管理器（在初始化完成后）
	if (IsInitialized)
	{
		UNeonAICorpseManagerSubsystem* CorpseManager = UNeonAICorpseManagerSubsystem::Get(GetWorld());
		if (CorpseManager)
		{
			CorpseManager->RegisterDismemberPart(this, AssociatedHitReactionComponent.Get());
		}
	}
}

void ANeonDismemberPart::CleanupResources()
{
	// 从尸体管理器中注销
	UNeonAICorpseManagerSubsystem* CorpseManager = UNeonAICorpseManagerSubsystem::Get(GetWorld());
	if (CorpseManager)
	{
		CorpseManager->UnregisterDismemberPart(this);
	}

	// 停止并清理所有生成的特效组件
	StopAllEffects();

	// 清空缓存的贴花和Niagara特效信息
	CacheDecalInfos.Empty();
	CacheNiagaraInfos.Empty();

	// 清理Tick状态
	TickState.Reset();

	// 清理溶解效果
	if (DeathRagdollRuntimeInfo)
	{
		DeathRagdollRuntimeInfo->FinishDissolveEffect();
	}
}

void ANeonDismemberPart::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	CleanupResources();
}

void ANeonDismemberPart::DestroySelf()
{
	// 检查是否需要启动溶解效果
	if (DeathRagdollRuntimeInfo && HitReactionData)
	{
		const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
		const FDeathDissolveInfo& DissolveInfo = DeathRagdollInfo.DissolveInfo;
		
		// 如果启用了溶解效果但还没有启动，先启动溶解效果
 		if (DissolveInfo.bEnableDissolveEffect && !DeathRagdollRuntimeInfo->IsDissolveStarted() && !DeathRagdollRuntimeInfo->IsDissolveFinished())
		{
			// 启动溶解效果（使用配置的延迟时间）
			DeathRagdollRuntimeInfo->StartDissolveEffect();
			NEON_UE_LOG(this,  LogNeonHitReaction, Verbose, TEXT("[Dismember][Dissolve] %s DismemberPart started dissolve effect before destroy (triggered by DestroySelf)"), 
				*GetActorNameOrLabel());
			
			UWorld* World = GetWorld();
			if (World)
			{
				float CurrentTime = World->GetTimeSeconds();
				float DelayDuration = 0.0f;
				// 优先与主体 AI 的 DeathCountdownDuration 对齐，不再重算溶解时长
				if (OwnerDeathStartTime >= 0.0f && OwnerDeathCountdownDuration > 0.0f)
				{
					float Remaining = (OwnerDeathStartTime + OwnerDeathCountdownDuration) - CurrentTime;
					DelayDuration = FMath::Max(0.0f, Remaining);
				}
				if (DelayDuration <= 0.0f)
				{
					float DissolveDelay = DissolveInfo.DissolveStartDelay;
					float DissolveDuration = DeathRagdollRuntimeInfo ? DeathRagdollRuntimeInfo->GetCalculatedDissolveDuration() : 0.0f;
					DelayDuration = DissolveDelay + DissolveDuration;
				}
				if (DelayDuration > 0.0f)
				{
					TickState.SetDestroyDelay(CurrentTime, DelayDuration);
				}
			}
			return;
		}
		
		// 如果溶解效果已经完成，或者没有启用溶解效果，直接销毁
		if (DeathRagdollRuntimeInfo->IsDissolveFinished() || !DissolveInfo.bEnableDissolveEffect)
		{
			CleanupResources();
			Destroy();
			return;
		}
		
		// 如果溶解效果正在进行中，等待完成后再销毁
		if (DeathRagdollRuntimeInfo->IsDissolveStarted() && DeathRagdollRuntimeInfo->GetDissolveStartTime() > 0.0f)
		{
			UWorld* World = GetWorld();
			if (World)
			{
				float CurrentTime = World->GetTimeSeconds();
				float RemainingTime = 0.0f;
				// 优先与主体 AI 的 DeathCountdownDuration 对齐
				if (OwnerDeathStartTime >= 0.0f && OwnerDeathCountdownDuration > 0.0f)
				{
					RemainingTime = FMath::Max(0.0f, (OwnerDeathStartTime + OwnerDeathCountdownDuration) - CurrentTime);
				}
				if (RemainingTime <= 0.01f)
				{
					float ElapsedTime = CurrentTime - DeathRagdollRuntimeInfo->GetDissolveStartTime();
					float DissolveDuration = DeathRagdollRuntimeInfo->GetCalculatedDissolveDuration();
					RemainingTime = FMath::Max(0.0f, DissolveDuration - ElapsedTime);
				}
				if (RemainingTime > 0.01f)
				{
					TickState.SetDestroyDelay(CurrentTime, RemainingTime);
					return;
				}
			}
		}
	}
	
	// 清理资源并销毁Actor
	CleanupResources();
	Destroy();
}

void ANeonDismemberPart::ApplyOwnerDeathCountdownOverride(float NewDuration, bool bFullOverride)
{
	UWorld* World = GetWorld();
	if (World == nullptr || OwnerDeathStartTime < 0.0f || NewDuration <= 0.0f)
	{
		return;
	}

	// 更新本地记录的主体死亡倒计时时长
	if (bFullOverride)
	{
		OwnerDeathCountdownDuration = NewDuration;
	}
	else
	{
		// 非完全覆盖时，不允许短于当前已记录的时长
		OwnerDeathCountdownDuration = FMath::Max(NewDuration, OwnerDeathCountdownDuration);
	}

	// 使用“死亡开始时间 + 新倒计时时长”重新对齐当前销毁时间
	TickState.SetDestroyDelayFromStartTime(OwnerDeathStartTime, OwnerDeathCountdownDuration);
}

// Called every frame
void ANeonDismemberPart::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// ========== 处理所有"下一帧执行"的任务（必须在最前面，确保真正在下一帧执行）==========
	
	// 处理下一帧执行冲量（必须在最前面，因为 EnablePhys 可能会在当前帧设置此标志）
	if (TickState.IsApplyImpulseNextTickSet())
	{
		FVector Impulse = TickState.PendingImpulse;
		FName BoneName = TickState.PendingBoneName;
		float UpwardAngle = TickState.PendingUpwardAngle;
		TickState.ClearApplyImpulseNextTick();
		ApplyDelayedImpulse(Impulse, BoneName, UpwardAngle);
	}

	// 处理下一帧启用主体物理
	if (TickState.IsEnableMainBodyPhysNextTickSet())
	{
		TickState.ClearEnableMainBodyPhysNextTick();
		EnableMainBodyPhys();
	}

	// 处理下一帧启用物理
	if (TickState.IsEnablePhysNextTickSet())
	{
		TickState.ClearEnablePhysNextTick();
		EnablePhys();
	}

	// ========== 处理延迟任务（基于时间的延迟）==========
	
	float CurrentTime = World->GetTimeSeconds();

	// 处理销毁延迟
	if (TickState.IsDestroyDelaySet())
	{
		float ElapsedTime = CurrentTime - TickState.DestroyDelayStartTime;
		if (ElapsedTime >= TickState.DestroyDelayDuration)
		{
			// 延迟时间到，清理延迟状态并调用 DestroySelf
			TickState.ClearDestroyDelay();
			DestroySelf();
			return; // 销毁后不再执行后续逻辑
		}
	}

	// 处理启用物理延迟
	if (TickState.IsEnablePhysDelaySet())
	{
		float ElapsedTime = CurrentTime - TickState.EnablePhysDelayStartTime;
		if (ElapsedTime >= TickState.EnablePhysDelayDuration)
		{
			// 延迟时间到，清理延迟状态并启用物理
			TickState.ClearEnablePhysDelay();
			EnablePhys();
		}
	}

	// 调用 DeathRagdollRuntimeInfo 的 Tick，处理溶解效果更新等逻辑
	if (DeathRagdollRuntimeInfo)
	{
		DeathRagdollRuntimeInfo->Tick(DeltaTime);
	}
}

bool ANeonDismemberPart::Init(UHitReactionDataAsset* InHitReactionData, USkeletalMeshComponent* ParentMesh, const TArray<FName>& IncludedBones)
{
	HitReactionData = InHitReactionData;
	if(HitReactionData == nullptr)
		return false;
	const TArray<FCombinedBodyPartInfo>& CombinationParts = HitReactionData->CombinationBodyParts;
	int BodyPartRuntimeInfoIndex = 0;
	for (int Index = 0; Index < CombinationParts.Num(); ++Index)
	{// 组合部位初始化，只需存放部位索引和血量
		if(UNeonHitCommon::ContainsAllElements(IncludedBones, CombinationParts[Index].CombinedSocketNames))
		{
			const FBodyPartHitInfo& BodyPartHitInfo = CombinationParts[Index].HitInfo;
			FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos.AddDefaulted_GetRef();
			// 只存储必要的动态元素以及一些标记信息
			BodyPartRuntimeInfo.BodyPartName = CombinationParts[Index].CustomBodyPartName;
			BodyPartRuntimeInfo.BodyPartIndex = Index;
			BodyPartRuntimeInfo.CurrentHealth = FMath::RoundToFloat(CombinationParts[Index].HitInfo.MaxHealth);
			BodyPartRuntimeInfo.MaxHealth = BodyPartRuntimeInfo.CurrentHealth;
			BodyPartRuntimeInfo.ArmorLevel = BodyPartHitInfo.ArmorLevel;
			BodyPartRuntimeInfo.IsDestoried = false;
			BodyPartRuntimeInfo.IsDismembered = false;
			BodyPartRuntimeInfo.IsInExplosionDamageState = false;
			BodyPartRuntimeInfo.HasNewNetData = false;

			for (const FName& SingleSocketName : CombinationParts[Index].CombinedSocketNames)
			{
				CacheSocketNameIndexs.Add(SingleSocketName, BodyPartRuntimeInfoIndex);
			}
			++BodyPartRuntimeInfoIndex;
		}
	}
	
	if (RootMeshComponent == nullptr)
		return false;

	// 先搜集一下材质实例
	int32 MaterialCount = RootMeshComponent->GetNumMaterials();
	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; MaterialIndex++)
	{
		UMaterialInterface* Material = RootMeshComponent->GetMaterial(MaterialIndex);
		if (!Material)
		{
			NEON_UE_LOG(this,  LogNeonHitReaction, Warning, TEXT("[Dismember]InitMaterialMaskMap Invalid Material at index %d"), MaterialIndex);
			continue;
		}
		bool bCreateMID = false;
		UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Material);
		if (!MID)
		{
			// Create and set the dynamic material instance.
			MID = UMaterialInstanceDynamic::Create(Material, this);
			bCreateMID = true;
		}
		if (!MID)
		{
			NEON_UE_LOG(this,  LogNeonHitReaction, Warning, TEXT("[Dismember]InitMaterialMaskMap Failed to create Dynamic Material for index %d"), MaterialIndex);
			continue;
		}
		// 检查动态材质实例是否有EnableExplosionWound参数
		bool bEnableExplosionWound = false;
		float MaterialParameterValue = 0.0f;
		if (MID->GetScalarParameterValue(HitReactionData->GlobalDefaultInfo.MaterialMaskParameterIdentification, MaterialParameterValue))
		{// 能获取到特殊的标志参数
			bEnableExplosionWound = true;
		}

		if (!bEnableExplosionWound)
		{
			// 如果EnableExplosionWound不为true，跳过处理这个材质
			continue;
		}
		if (bCreateMID)
		{
			RootMeshComponent->SetMaterial(MaterialIndex, MID);
		}
		MaterialMaskMap.Add(Material->GetName(), MID);
	}
	return true;
}

void ANeonDismemberPart::ApplyDismember(UHitReactionDataAsset* InHitReactionData, USkeletalMeshComponent* ParentMesh, const TArray<FName>& IncludedBones, const FName& HitBoneName, const FVector& HitDirection, float DiffImpulse, const TArray<FName>& BrokenBones)
{
	if(InHitReactionData == nullptr || ParentMesh == nullptr || RootMeshComponent == nullptr)
		return;

	// Save snapshot pose for later
	FPoseSnapshot ParentSnapPose;
	ParentMesh->SnapshotPose(ParentSnapPose);
	RootMeshComponent->SetWorldTransform(ParentMesh->GetComponentTransform());

#if HIT_WITH_NEW_PLAN == 0
	HitReactionData = InHitReactionData;
	UNeonHitCommon::InitBodyPartRuntimeInfo(HitReactionData, IncludedBones, BodyPartRuntimeInfos);

	// 缓存Socket和RuntimeInfo Index
	for (int Index = 0; Index < BodyPartRuntimeInfos.Num(); ++Index)
	{
		CacheSocketNameIndexs.Add(BodyPartRuntimeInfos[Index].SocketName, Index);
	}
#else
	if(!Init(InHitReactionData, ParentMesh, IncludedBones))
		return;
#endif
	int32* pIndex = CacheSocketNameIndexs.Find(HitBoneName);
	if (pIndex != nullptr && BodyPartRuntimeInfos.Num() > *pIndex)
	{// 能找到对应骨骼数据
		FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[*pIndex];
		const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData);

		if (pBodyPartHitInfo == nullptr)
		{
			NEON_UE_LOG(this,  LogNeonHitReaction, Error, TEXT("[Dismember]ANeonDismemberPart::Init Error, Cannot find HitBoneName %s!"), *HitBoneName.ToString());
			return;
		}

		const FDismemberPartInfo& DismemberPartInfo = pBodyPartHitInfo->DismemberPartInfo;
		if (DismemberPartInfo.DismemberPartMesh == nullptr)
		{
			NEON_UE_LOG(this,  LogNeonHitReaction, Error, TEXT("[Dismember]ANeonDismemberPart::Init Error, DismemberPartInfo.DismemberPartMesh is null!"));
			return;
		}

		// 找到对应配置的Mesh
		RootMeshComponent->SetSkeletalMeshAsset(DismemberPartInfo.DismemberPartMesh);
#if HIT_WITH_NEW_PLAN == 0
		UNeonHitCommon::InitBodyPartMaterial(HitReactionData, RootMeshComponent, BodyPartRuntimeInfos);

		// 【美术新方案部分的材质Mask替换】
		int32 MaterialCount = RootMeshComponent->GetNumMaterials();
		for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; MaterialIndex++)
		{
			UMaterialInterface* Material = RootMeshComponent->GetMaterial(MaterialIndex);
			if (!Material)
			{
				continue;
			}
			bool bCreateMID = false;
			UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Material);
			if (!MID)
			{
				// Create and set the dynamic material instance.
				MID = UMaterialInstanceDynamic::Create(Material, this);
				bCreateMID = true;
			}
			if (!MID)
			{
				continue;
			}
			// 检查动态材质实例是否有EnableExplosionWound参数
			bool bEnableExplosionWound = false;
			float MaterialParameterValue = 0.0f;
			if (MID->GetScalarParameterValue(HitReactionData->ExplosiveDamageFeedback.ExplosionParameterIdentification, MaterialParameterValue))
			{// 能获取到特殊的标志参数
				bEnableExplosionWound = true;
			}

			if (!bEnableExplosionWound)
			{
				// 如果EnableExplosionWound不为true，跳过处理这个材质
				continue;
			}

			// 创建动态材质实例
			if (bCreateMID)
			{
				RootMeshComponent->SetMaterial(MaterialIndex, MID);
			}
			MaterialMaskMap.Add(Material->GetName(), MID);
		}
#endif

		// 修改自己骨骼的材质
		if (DismemberPartInfo.bShouldReplaceSeveredLimbMaterial)
		{
			//UNeonHitCommon::ApplyMaterialReplaceForLimb(HitReactionData, RootMeshComponent, HitBoneName, BodyPartRuntimeInfos);
			for (const auto& [MaterialSlotName, ReplaceMeshMaterial] : DismemberPartInfo.ReplaceMeshMaterials)
			{// 根据材质插槽名替换材质
				RootMeshComponent->SetMaterialByName(MaterialSlotName, ReplaceMeshMaterial);
			}
		}

		for (const FName& CurrentBoneName : IncludedBones)
		{
			if (BrokenBones.Contains(CurrentBoneName))
			{// 隐藏早已经断肢的骨骼
				RootMeshComponent->HideBoneByName(CurrentBoneName, EPhysBodyOp::PBO_Term);
				RootMeshComponent->BreakConstraint(FVector(0), FVector(0), CurrentBoneName);

				CacheBrokenBones.Add(CurrentBoneName);

				const FName& ParentBoneName = RootMeshComponent->GetParentBone(CurrentBoneName);
				if (IncludedBones.Contains(CurrentBoneName) && DismemberPartInfo.bShouldReplaceSeveredLimbMaterial)
				{
					//UNeonHitCommon::ApplyMaterialReplaceForLimb(HitReactionData, RootMeshComponent, ParentBoneName, BodyPartRuntimeInfos);
					for (const auto& [MaterialSlotName, ReplaceMeshMaterial] : DismemberPartInfo.ReplaceMeshMaterials)
					{// 根据材质插槽名替换材质
						RootMeshComponent->SetMaterialByName(MaterialSlotName, ReplaceMeshMaterial);
					}
				}

				// [美术新材质MaskID方案]
				UNeonHitCommon::ApplyMaterialMaskIDChange(DismemberPartInfo.MaterialMaskConfigInfos, MaterialMaskMap);
			}
		}
		CacheBrokenBones.Add(HitBoneName);
		// 打开物理，后续添加定时器控制物理模拟时间
		//RootMeshComponent->SetSimulatePhysics(true);

		// 确保冲量方向是归一化的
		const FVector& NormalizedImpulseDirection = HitDirection.GetSafeNormal();

		// 将锥形角度转换为弧度
		float ConeAngleRadians = FMath::DegreesToRadians(DismemberPartInfo.ImpulseConeAngleOffset);

		// 生成随机角度
		float RandomAngle = FMath::FRandRange(0.0f, ConeAngleRadians);

		// 生成随机方向
		FVector RandomImpulseDirection = FMath::VRandCone(NormalizedImpulseDirection, ConeAngleRadians);
		RandomImpulseDirection.Normalize(0.01f);

		// 为普通断肢创建 DeathRagdollRuntimeInfo
		// 需要在 EnablePhys 之前创建，因为后续可能需要依赖其关闭物理或溶解
		const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
		
		// 确保冲量方向至少向上指定角度，只调整垂直方向，保持水平方向不变
		float UpwardAngle = -1.0f;
		RandomImpulseDirection = UNeonHitCommon::EnsureUpwardImpulseDirection(RandomImpulseDirection, &UpwardAngle);

		// 冲量叠加
		if (DiffImpulse > 10.0f)
		{
			CacheHitImpulse = (DismemberPartInfo.OverlayDismemberImpulse + DiffImpulse) * RandomImpulseDirection;
			CacheUpwardAngle = UpwardAngle; // 保存角度用于调试显示
		}
		else
		{
			CacheHitImpulse = FVector::ZeroVector;
			CacheUpwardAngle = -1.0f;
		}
		CacheHitBoneName = HitBoneName;

		RootMeshComponent->IgnoreActorWhenMoving(ParentMesh->GetOwner(), true);
		if (DeathRagdollRuntimeInfo == nullptr)
		{
			DeathRagdollRuntimeInfo = NewObject<UDeathRagdollRuntimeInfo>(this);
		}
		if (DeathRagdollRuntimeInfo)
		{
			DeathRagdollRuntimeInfo->Owner = this;
			DeathRagdollRuntimeInfo->OwnerName = GetActorNameOrLabel();
			DeathRagdollRuntimeInfo->RootMeshComponent = RootMeshComponent;
			DeathRagdollRuntimeInfo->HitReactionData = HitReactionData;
			DeathRagdollRuntimeInfo->HitBoneName = HitBoneName;
			DeathRagdollRuntimeInfo->InputHitDirection = HitDirection;
			
			// 尝试获取主体的 DeathRagdollRuntimeInfo：用于同步溶解和关闭物理
			if (AActor* ParentOwner = ParentMesh->GetOwner())
			{
				if (UHitReactionComponent* HitReactionComp = UNeonHitCommon::GetHitReactionComponent(ParentOwner))
				{
					// 保存关联的HitReactionComponent（用于尸体管理器关联主体尸体）
					AssociatedHitReactionComponent = HitReactionComp;
					if (UDeathRagdollRuntimeInfo* MainBodyRuntimeInfo = HitReactionComp->GetDeathRagdollRuntimeInfo())
					{
						// 检查主体是否还活着
						bool bMainBodyIsAlive = true;
						if (ANeonCharacterBase* ParentCharacter = Cast<ANeonCharacterBase>(ParentOwner))
						{
							bMainBodyIsAlive = ParentCharacter->IsAlive();
						}

						// 如果开启溶解功能
						if (DeathRagdollInfo.DissolveInfo.bEnableDissolveEffect)
						{
							if (bMainBodyIsAlive)
							{
								// 主体还活着，断肢立即启动自己的溶解效果，不等待主体死亡
								// 因为主体可能一直不死，断肢需要独立溶解
								// 使用 MainBodyDelayDestoryTime 作为延迟时间
								if (DeathRagdollRuntimeInfo)
								{
									DeathRagdollRuntimeInfo->StartDissolveEffect(DeathRagdollInfo.MainBodyDelayDestoryTime);
									NEON_UE_LOG(this,  LogNeonHitReaction, Verbose, TEXT("[Dismember][Dissolve] %s DismemberPart started dissolve effect with delay %.2fs (main body is alive)"), 
										*GetActorNameOrLabel(), DeathRagdollInfo.MainBodyDelayDestoryTime);
								}
							}
							else
							{
								// 主体已死亡，订阅事件等待主体开始溶解时同步
								MainBodyRuntimeInfo->OnDissolveEffectStarted.AddDynamic(this, &ANeonDismemberPart::OnMainBodyDissolveEffectStarted);
								NEON_UE_LOG(this,  LogNeonHitReaction, Verbose, TEXT("[Dismember][Dissolve] %s DismemberPart subscribed to main body dissolve callback (main body is dead)"), 
									*GetActorNameOrLabel());
							}
						}

						// 无论是否溶解，都监听主体的Ragdoll物理关闭事件，以同步关闭断肢物理
						MainBodyRuntimeInfo->OnRagdollPhysicsDisabled.AddDynamic(DeathRagdollRuntimeInfo, &UDeathRagdollRuntimeInfo::DisableRagdollPhysics);
					}
				}
				else
				{
					// HitReactionComp 为空，说明 ParentOwner 是残肢（ANeonDismemberPart）类型
					// 残肢生成残肢的情况，尝试从父残肢中获取关联的 HitReactionComponent
					if (ANeonDismemberPart* ParentDismemberPart = Cast<ANeonDismemberPart>(ParentOwner))
					{
						AssociatedHitReactionComponent = ParentDismemberPart->AssociatedHitReactionComponent;
					}
					
					// 按照主体还活着的逻辑处理，立即启动溶解效果
					if (DeathRagdollInfo.DissolveInfo.bEnableDissolveEffect && DeathRagdollRuntimeInfo)
					{
						DeathRagdollRuntimeInfo->StartDissolveEffect(DeathRagdollInfo.MainBodyDelayDestoryTime);
						NEON_UE_LOG(this,  LogNeonHitReaction, Verbose, TEXT("[Dismember][Dissolve] %s DismemberPart started dissolve effect with delay %.2fs (parent is dismember part)"), 
							*GetActorNameOrLabel(), DeathRagdollInfo.MainBodyDelayDestoryTime);
					}
				}
			}
		}

		// 设置动画相关需要用的数据
		RootMeshComponent->SetAnimInstanceClass(InHitReactionData->DismemberPartAnimInstance);
		UNeonDismemberPartAnimInstance* DismemberPartAnimInstance = Cast<UNeonDismemberPartAnimInstance>(RootMeshComponent->GetAnimInstance());
		if (DismemberPartAnimInstance) 
		{
			RootMeshComponent->SetVisibility(false);
			DismemberPartAnimInstance->Detached_Snapshot = ParentSnapPose;
		}
		else
		{// 没有配置动画蓝图，尝试将Mesh设置到一个合适的位置

			// 1. 设定你希望骨骼在世界中的目标位置/旋转
			const FTransform& TargetWorldTransform = ParentMesh->GetSocketTransform(HitBoneName, RTS_World);
			
			const FTransform& BoneWorldTransform = RootMeshComponent->GetSocketTransform(HitBoneName, RTS_World);
			// 2. 获取相对偏移
			const FTransform& BoneToComponent = RootMeshComponent->GetSocketTransform(HitBoneName, RTS_Component);

			// 计算位置偏移
			const FVector& CurrentLocation = BoneWorldTransform.GetLocation();
			const FVector& LocationOffset = TargetWorldTransform.GetLocation() - CurrentLocation;

			// 计算旋转偏移 (使用四元数)
			const FQuat& CurrentQuat = BoneWorldTransform.GetRotation();
			const FQuat& TargetQuat = FQuat(TargetWorldTransform.GetRotation());
			const FQuat& RotationOffsetQuat = TargetQuat * CurrentQuat.Inverse();

			// 获取根组件的世界变换
			const FTransform& RootTransform = RootMeshComponent->GetComponentTransform();

			// 应用位置偏移
			const FVector& NewLocation = RootTransform.GetLocation() + LocationOffset;

			// 应用旋转偏移 (四元数操作)
			const FQuat& RootQuat = RootTransform.GetRotation();
			const FQuat& NewRootQuat = RotationOffsetQuat * RootQuat;
			const FRotator& NewRotation = NewRootQuat.Rotator();

			// 设置新的根组件变换
			RootMeshComponent->SetWorldLocation(NewLocation);
			RootMeshComponent->SetWorldRotation(NewRotation);
			RootMeshComponent->RefreshBoneTransforms();

			// 3. 计算该把Component放到哪里
			//const FTransform& ComponentWorldTransform = TargetWorldTransform * BoneWorldTransform.Inverse() * RootMeshComponent->GetComponentTransform();

			//const FTransform& DeltaTransform = TargetWorldTransform.GetRelativeTransform(BoneWorldTransform);
			//const FTransform& NewComponentTransform = DeltaTransform * RootMeshComponent->GetComponentTransform();

			//RootMeshComponent->SetWorldTransform(ComponentWorldTransform);
			EnablePhys();
			//RootMeshComponent->SetSimulatePhysics(true);
			//RootMeshComponent->AddImpulse(CacheHitImpulse, CacheHitBoneName, true);

			// 检查结果
			//FTransform BoneWorldNow = RootMeshComponent->GetSocketTransform(HitBoneName, RTS_World);
			//NEON_UE_LOG(this,  LogTemp, Warning, TEXT("骨骼现在的位置: %s，期望:%s"), *BoneWorldNow.GetLocation().ToString(), *TargetWorldTransform.GetLocation().ToString());
		}

		const bool bShouldDrawDebug = CVarNeonAIDismemberShouldDrawDebug.GetValueOnGameThread();
		const float DrawDebugDuration = CVarNeonAIDismemberDrawDebugDuration.GetValueOnGameThread();

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (bShouldDrawDebug)
		{
			const FVector& TmpSocketLocation = ParentMesh->GetSocketLocation(HitBoneName);
			// 绘制调试箭头
			DrawDebugDirectionalArrow(
				GetWorld(),
				TmpSocketLocation,
				TmpSocketLocation + CacheHitImpulse.GetSafeNormal() * 100.0f,
				10.0f,
				FColor::Green,
				false,
				DrawDebugDuration,
				0,
				1.0f
			);
		}
#endif

		IsInitialized = true;
	}
}

void ANeonDismemberPart::ApplyMainBodyDismember(UHitReactionDataAsset* InHitReactionData, USkeletalMeshComponent* ParentMesh, const TArray<FBodyPartRuntimeInfo>& InBodyPartRuntimeInfos, const TArray<FName>& BrokenBones, UDeathRagdollRuntimeInfo* InDeathRagdollRuntimeInfo, float InOwnerDeathStartTime, float InOwnerDeathCountdownDuration)
{
	if (InHitReactionData == nullptr || ParentMesh == nullptr || RootMeshComponent == nullptr || InDeathRagdollRuntimeInfo == nullptr)
		return;
	OwnerDeathStartTime = InOwnerDeathStartTime;
	OwnerDeathCountdownDuration = InOwnerDeathCountdownDuration;
	if (DeathRagdollRuntimeInfo == nullptr)
	{
		DeathRagdollRuntimeInfo = NewObject<UDeathRagdollRuntimeInfo>(this); 
	}

	// Save snapshot pose for later
	FPoseSnapshot ParentSnapPose;
	ParentMesh->SnapshotPose(ParentSnapPose);
	RootMeshComponent->SetWorldTransform(ParentMesh->GetComponentTransform());

	HitReactionData = InHitReactionData;
	//UNeonHitCommon::InitBodyPartRuntimeInfo(HitReactionData, IncludedBones, BodyPartRuntimeInfos);
	// 直接赋值复制
	BodyPartRuntimeInfos = InBodyPartRuntimeInfos;
#if HIT_WITH_NEW_PLAN == 0
	// 缓存Socket和RuntimeInfo Index
	for (int Index = 0; Index < BodyPartRuntimeInfos.Num(); ++Index)
	{
		CacheSocketNameIndexs.Add(BodyPartRuntimeInfos[Index].SocketName, Index);
	}
#else
	for (const FBodyPartRuntimeInfo& BodyPartRuntimeInfo : BodyPartRuntimeInfos)
	{
		if (BodyPartRuntimeInfo.BodyPartIndex >= 0 && BodyPartRuntimeInfo.BodyPartIndex < HitReactionData->CombinationBodyParts.Num())
		{
			const FCombinedBodyPartInfo& CombinedBodyPartInfo = HitReactionData->CombinationBodyParts[BodyPartRuntimeInfo.BodyPartIndex];
			for (const FName& SingleSocketName : CombinedBodyPartInfo.CombinedSocketNames)
			{
				CacheSocketNameIndexs.Add(SingleSocketName, BodyPartRuntimeInfo.BodyPartIndex);
			}
		}
	}
#endif
	RootMeshComponent->SetSkeletalMeshAsset(ParentMesh->GetSkeletalMeshAsset());
#if HIT_WITH_NEW_PLAN == 0
	UNeonHitCommon::InitBodyPartMaterial(HitReactionData, RootMeshComponent, BodyPartRuntimeInfos);
#endif
	CacheBrokenBones = BrokenBones;
	

	for (FBodyPartRuntimeInfo& BodyPartRuntimeInfo : BodyPartRuntimeInfos)
	{
#if HIT_WITH_NEW_PLAN == 0
		const FName& CurrentBoneName = BodyPartRuntimeInfo.SocketName;
#endif
		const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData);
		if (pBodyPartHitInfo != nullptr)
		{// 此部位已经被破坏了
#if HIT_WITH_NEW_PLAN == 0
			if (BodyPartRuntimeInfo.AlreadyDestoried)
#else
			if (BodyPartRuntimeInfo.IsDestoried)
#endif
			{
				const FDestoriedPartInfo& DestoriedPartInfo = pBodyPartHitInfo->DestoriedPartInfo;
				if (DestoriedPartInfo.bArmorBrokenWhenDestroyed)
				{// 单独处理破甲
					const FReplaceDestoriedBodyPartInfo& ReplaceBodyPartHitInfo = DestoriedPartInfo.ReplaceBodyPartHitInfo;
					TArray<FName> AssociatedSockets = BodyPartRuntimeInfo.GetAssociatedSocketNames(HitReactionData);

					if (GetNetMode() != ENetMode::NM_DedicatedServer && AssociatedSockets.Num() > 0)
					{
						for (const auto& [MaterialSlotName, ReplaceMeshMaterial] : ReplaceBodyPartHitInfo.ReplaceMeshMaterials)
						{// 根据材质插槽名替换材质
							RootMeshComponent->SetMaterialByName(MaterialSlotName, ReplaceMeshMaterial);
						}

						if (ReplaceBodyPartHitInfo.ReplacePhysicalMaterial && RootMeshComponent->GetPhysicsAsset())
						{// 如果是组合部位，相关骨骼都需要更改物理材质
							for (const FName& TmpSocketName : AssociatedSockets)
							{
								// 获取物理形体
								FBodyInstance* BodyInst = RootMeshComponent->GetBodyInstance(TmpSocketName);
								if (BodyInst)
								{
									// 设置物理材质
									BodyInst->SetPhysMaterialOverride(ReplaceBodyPartHitInfo.ReplacePhysicalMaterial);
								}
							}
						}
					}
				}
			}
#if HIT_WITH_NEW_PLAN == 0
			if (BrokenBones.Contains(CurrentBoneName))
			{// 隐藏早已经断肢的骨骼
				RootMeshComponent->HideBoneByName(CurrentBoneName, EPhysBodyOp::PBO_Term);
				RootMeshComponent->BreakConstraint(FVector(0), FVector(0), CurrentBoneName);

				CacheBrokenBones.Add(CurrentBoneName);

				const FName& ParentBoneName = RootMeshComponent->GetParentBone(CurrentBoneName);
				if (pBodyPartHitInfo->DismemberPartInfo.bShouldReplaceSeveredLimbMaterial)
				{
					//UNeonHitCommon::ApplyMaterialReplaceForLimb(HitReactionData, RootMeshComponent, ParentBoneName, BodyPartRuntimeInfos);
					for (const auto& [MaterialSlotName, ReplaceMeshMaterial] : pBodyPartHitInfo->DismemberPartInfo.ReplaceMeshMaterials)
					{// 根据材质插槽名替换材质
						RootMeshComponent->SetMaterialByName(MaterialSlotName, ReplaceMeshMaterial);
					}
				}
			}
#else
			const TArray<FName>& AssociatedSocketNames = BodyPartRuntimeInfo.GetAssociatedSocketNames(HitReactionData);
			for (const FName& CurrentBoneName : AssociatedSocketNames)
			{
				if (BrokenBones.Contains(CurrentBoneName))
				{// 隐藏早已经断肢的骨骼
					RootMeshComponent->HideBoneByName(CurrentBoneName, EPhysBodyOp::PBO_Term);
					RootMeshComponent->BreakConstraint(FVector(0), FVector(0), CurrentBoneName);

					CacheBrokenBones.Add(CurrentBoneName);

					const FName& ParentBoneName = RootMeshComponent->GetParentBone(CurrentBoneName);
					if (pBodyPartHitInfo->DismemberPartInfo.bShouldReplaceSeveredLimbMaterial)
					{
						//UNeonHitCommon::ApplyMaterialReplaceForLimb(HitReactionData, RootMeshComponent, ParentBoneName, BodyPartRuntimeInfos);
						for (const auto& [MaterialSlotName, ReplaceMeshMaterial] : pBodyPartHitInfo->DismemberPartInfo.ReplaceMeshMaterials)
						{// 根据材质插槽名替换材质
							RootMeshComponent->SetMaterialByName(MaterialSlotName, ReplaceMeshMaterial);
						}
					}
				}
			}
#endif
		}
	}

	// 收集并保存贴花和Niagara特效的信息（用于后续重新生成）
	CollectDecalAndNiagaraInfo(ParentMesh);

	// 设置动画相关需要用的数据
	RootMeshComponent->SetAnimInstanceClass(InHitReactionData->DismemberPartAnimInstance);
	UNeonDismemberPartAnimInstance* DismemberPartAnimInstance = Cast<UNeonDismemberPartAnimInstance>(RootMeshComponent->GetAnimInstance());
	if (DismemberPartAnimInstance)
	{
		RootMeshComponent->SetVisibility(false);
		DismemberPartAnimInstance->Detached_Snapshot = ParentSnapPose;
	}
	
	// 保存关联的HitReactionComponent（用于尸体管理器关联主体尸体）
	if (AActor* ParentOwner = ParentMesh->GetOwner())
	{
		if (UHitReactionComponent* HitReactionComp = UNeonHitCommon::GetHitReactionComponent(ParentOwner))
		{
			AssociatedHitReactionComponent = HitReactionComp;
		}
	}
	
	if (DeathRagdollRuntimeInfo)
	{
		DeathRagdollRuntimeInfo->CopyDataFrom(InDeathRagdollRuntimeInfo);
		DeathRagdollRuntimeInfo->Owner = this;
		DeathRagdollRuntimeInfo->OwnerName = GetActorNameOrLabel();
		DeathRagdollRuntimeInfo->RootMeshComponent = RootMeshComponent;
		DismemberPartType = EDismemberPartType::MainBody;
		CacheHitBoneName = DeathRagdollRuntimeInfo->HitBoneName;

		// 订阅自己的溶解事件，以便在溶解开始时停止特效
		DeathRagdollRuntimeInfo->OnDissolveEffectStarted.AddDynamic(this, &ANeonDismemberPart::OnSelfDissolveEffectStarted);
	}
	else
	{
		NEON_UE_LOG(this,  LogNeonHitReaction, Error, TEXT("[Dismember]ApplyMainBodyDismember Error, DeathRagdollRuntimeInfo is null!"));
	}

	IsInitialized = true;
}

bool ANeonDismemberPart::IsBodyPartCanBePenetrate(int32 HitLevel, const FName& BoneName)
{
	if (!IsInitialized)
	{// 还未初始化正常，无法进行相关计算
		return true;
	}
	int32* pIndex = CacheSocketNameIndexs.Find(BoneName);
	if (pIndex != nullptr && BodyPartRuntimeInfos.Num() > *pIndex)
	{
		const FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[*pIndex];
		return HitLevel > BodyPartRuntimeInfo.ArmorLevel;
	}

	return true;
}

bool ANeonDismemberPart::IsClientOnlyTarget()
{
	return true;
}

FNeonDamageResult ANeonDismemberPart::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult DamageResult;

	if (!IsInitialized)
	{// 还未初始化正常，无法进行相关计算
		return DamageResult;
	}
	
	// 如果溶解效果已完成，不再接受任何伤害事件，直接返回
	if (DeathRagdollRuntimeInfo && DeathRagdollRuntimeInfo->IsDissolveFinished())
	{
		return DamageResult;
	}
	const FDamageCauserExtendInfo& DamageCauserExtendInfo = DamageContext.DamageCauserExtendInfo;

	// 如果没有对应的伤害Tag或者表现，则按没有任何表现，只是扣血处理
	bool IsDefaultDamageReaction = true;
	// 获取NeonHit全局受击配置
	const UNeonHitSettings* HitSettings = UNeonHitSettings::Get();
	const FDamageTypeWithReaction* DamageTypeWithReaction = nullptr;
	if (HitSettings != nullptr)
	{
		DamageTypeWithReaction = HitSettings->GetDamageTypeWithReaction(DamageContext.DamageTypeTag);
		if (DamageTypeWithReaction != nullptr)
		{
			IsDefaultDamageReaction = false;
		}
	}

	if (IsDefaultDamageReaction)
	{
		return DefaultDamageImpl(DamageContext);
	}

	switch (DamageTypeWithReaction->DamageType)
	{
	case ENeonDamageType::PointDamage:
	{
		if(IsDefaultDamageReaction)
		{
			return DefaultDamageImpl(DamageContext);
		}
		else
		{
			return BodyPartDamageImpl(DamageContext, DamageTypeWithReaction);
		}
	}
	break;
	case ENeonDamageType::RadialDamage:
	{// 按之前需求，爆炸物的话直接让断肢消失，后续如果有进一步的断肢判定需求，再开发
		SetHidden(true);
		SetLifeSpan(0.1f);

		DamageResult.ActualDamage = DamageContext.Damage;
	}
	break;
	}
	return DamageResult;
}

FNeonDamageResult ANeonDismemberPart::DefaultDamageImpl(const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult DamageResult;
	const FDamageCauserExtendInfo& DamageCauserExtendInfo = DamageContext.DamageCauserExtendInfo;
	const FNeonCommonDamageConfig& CommonDamageInfo = DamageContext.CommonDamageInfo;
	const FName& ImpactBoneName = DamageContext.DamageHitResult.BoneName;
	int32* pIndex = CacheSocketNameIndexs.Find(ImpactBoneName);
	if (pIndex != nullptr && BodyPartRuntimeInfos.Num() > *pIndex)
	{// 能找到对应骨骼数据
		FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[*pIndex];
		if (CommonDamageInfo.AttackLevel >= BodyPartRuntimeInfo.ArmorLevel)
		{
			float BodypartDamage = FMath::CeilToFloat(DamageContext.Damage * BodyPartRuntimeInfo.GetPartDamageMultip(HitReactionData));
			BodyPartRuntimeInfo.CurrentHealth -= BodypartDamage;
			if (BodyPartRuntimeInfo.CurrentHealth < 0.f)
				BodyPartRuntimeInfo.CurrentHealth = 0.f;
			DamageResult.ActualDamage = BodypartDamage;
		}
	}
	return DamageResult;
}

FNeonDamageResult ANeonDismemberPart::BodyPartDamageImpl(const FNeonDamageContext& DamageContext, const FDamageTypeWithReaction* DamageTypeWithReaction)
{
	FNeonDamageResult DamageResult;
	const FDamageCauserExtendInfo& DamageCauserExtendInfo = DamageContext.DamageCauserExtendInfo;
	const FNeonCommonDamageConfig& CommonDamageInfo = DamageContext.CommonDamageInfo;
	const FName& ImpactBoneName = DamageContext.DamageHitResult.BoneName;
	int32* pIndex = CacheSocketNameIndexs.Find(ImpactBoneName);
	if (pIndex != nullptr && BodyPartRuntimeInfos.Num() > *pIndex)
	{// 能找到对应骨骼数据
		FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[*pIndex];
		if (CommonDamageInfo.AttackLevel >= BodyPartRuntimeInfo.ArmorLevel)
		{
			float BodypartDamage = FMath::CeilToFloat(DamageContext.Damage * BodyPartRuntimeInfo.GetPartDamageMultip(HitReactionData));
			BodyPartRuntimeInfo.CurrentHealth -= BodypartDamage;
			if (BodyPartRuntimeInfo.CurrentHealth < 0.f)
				BodyPartRuntimeInfo.CurrentHealth = 0.f;
			DamageResult.ActualDamage = BodypartDamage;

			bool NormalDamage = true;
			const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData);
			if (pBodyPartHitInfo && BodyPartRuntimeInfo.CurrentHealth <= 0.0f && !CacheBrokenBones.Contains(ImpactBoneName))
			{
				// 开始处理部位的断肢、部位破坏等效果
				if (DamageTypeWithReaction->bEnableBodypartDismembered && pBodyPartHitInfo->bCanBeDismembered && HitReactionData->DismemberPartClass != nullptr && pBodyPartHitInfo->DismemberPartInfo.DismemberPartMesh != nullptr)
				{// 部位断肢，能够断肢并且有断肢必要配置【断肢Class配置、断肢Mesh】
					const FVector& SocketLocation = RootMeshComponent->GetSocketLocation(ImpactBoneName);
					const FVector& HitDirection = (SocketLocation - DamageContext.DamageHitResult.TraceStart).GetSafeNormal(0.01f);
					UNeonHitCommon::BodyPartDismemberImpl(GetWorld(), RootMeshComponent, HitReactionData, ImpactBoneName, HitDirection, CommonDamageInfo.AttackImpulse, CacheBrokenBones);
					BodyPartRuntimeInfo.PlayTargetTypeEffect(this, HitReactionData, EHitReactionEffectType::BodyDismember, SocketLocation, FRotator::ZeroRotator);
					BodyPartRuntimeInfo.PlayTargetTypeSound(this, HitReactionData, this, EHitReactionSoundType::BodyDismember);
					NormalDamage = false;
				}
#if HIT_WITH_NEW_PLAN == 0
				if (DamageTypeWithReaction->bEnableBodypartDestroyed && pBodyPartHitInfo->bCanBeDestroyed && !BodyPartRuntimeInfo.AlreadyDestoried)
#else
				if (DamageTypeWithReaction->bEnableBodypartDestroyed && pBodyPartHitInfo->bCanBeDestroyed && !BodyPartRuntimeInfo.IsDestoried)
#endif
				{// 部位破坏
					UNeonHitCommon::BodyPartDestoriedImpl(GetWorld(), RootMeshComponent, HitReactionData, BodyPartRuntimeInfos, *pIndex, DamageContext.DamageHitResult.Location, CacheBrokenBones, MaterialMaskMap);
					NormalDamage = false;
				}
			}

			FVector TmpHitLocation = RootMeshComponent->GetComponentLocation();
			FVector TmpDamageOrigin = DamageCauserExtendInfo.CauserOrigin;
			FVector TmpImpactNormal = FVector::ZeroVector;
			FName TmpBoneName = NAME_None;
			if (DamageTypeWithReaction->DamageType == ENeonDamageType::PointDamage)
			{
				TmpHitLocation = DamageContext.DamageHitResult.Location;
				TmpDamageOrigin = DamageContext.DamageHitResult.TraceStart;
				TmpImpactNormal = DamageContext.DamageHitResult.ImpactNormal;
			}
			if (NormalDamage && DamageTypeWithReaction->DamageType == ENeonDamageType::PointDamage)
			{// 这里先只考虑点伤害，范围伤害做新需求案时再加上去触发受击特效和受击贴花
				BodyPartRuntimeInfo.PlayTargetTypeEffect(this, HitReactionData, EHitReactionEffectType::NormallyHit, TmpHitLocation, FRotator::ZeroRotator);
				const FRotator& TmpRotation = (DamageContext.DamageHitResult.ImpactNormal * -1).Rotation();
				BodyPartRuntimeInfo.PlayTargetTypeDecal(this, HitReactionData, EHitReactionDecalType::NormallyHit, RootMeshComponent, ImpactBoneName, EAttachLocation::KeepWorldPosition, TmpHitLocation, TmpRotation);
			}
			
			if (UNeonHitCommon::IsDeathRagdollEnable())
			{
				// 如果断肢的物理响应已被关闭，则重新启用，让断肢能够响应新的受击
				// 但如果溶解已完成，则不再恢复物理响应
				if (DeathRagdollRuntimeInfo && DeathRagdollRuntimeInfo->bPhysicsDisabled && !DeathRagdollRuntimeInfo->IsDissolveFinished())
				{
					DeathRagdollRuntimeInfo->EnableRagdollPhysics();
				}

				// 获取断肢部位的OverlayDismemberImpulse
				float OverlayImpulse = 0.0f;
				const FBodyPartHitInfo* pBodyPartHitInfoForImpulse = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData);
				if (pBodyPartHitInfoForImpulse)
				{
					OverlayImpulse = pBodyPartHitInfoForImpulse->DismemberPartInfo.OverlayDismemberImpulse;
				}

				const FDeathRagdollInfo* RagdollInfo = DismemberPartType == EDismemberPartType::MainBody ? 
					&HitReactionData->DeathRagdollInfo : nullptr; // 断肢可能没有DeathRagdollInfo

				UNeonHitCommon::ApplyDeathImpulse(GetWorld(), 
					DismemberPartType == EDismemberPartType::MainBody ? HitReactionData->MainBodyDeathHitResponse : HitReactionData->LimbDeathHitResponse,
					RootMeshComponent, DamageTypeWithReaction->DamageType, TmpHitLocation, TmpDamageOrigin, CommonDamageInfo.AttackImpulse, 
					TmpImpactNormal, TmpBoneName, RagdollInfo, &CommonDamageInfo, nullptr, OverlayImpulse);
			}
		}
	}
	return DamageResult;
}

USkeletalMeshComponent* ANeonDismemberPart::GetMesh()
{
	return RootMeshComponent;
}

void ANeonDismemberPart::OnAnimInstanceInited()
{
	if (DismemberPartType == EDismemberPartType::MainBody)
	{// 对主体的处理，需要播放死亡动画等
		if (DeathRagdollRuntimeInfo)
		{
			// 使用 Tick 替代 SetTimerForNextTick
			TickState.SetEnableMainBodyPhysNextTick();
		}
	}
	else
	{// 对断肢的处理
		if (PhysicsSimulationDelayTime > 0.05f)
		{
			// 使用 Tick 替代定时器
			UWorld* World = GetWorld();
			if (World)
			{
				TickState.SetEnablePhysDelay(World->GetTimeSeconds(), PhysicsSimulationDelayTime);
			}
		}
		else
		{
			// 使用 Tick 替代 SetTimerForNextTick
			TickState.SetEnablePhysNextTick();
		}
	}
}

void ANeonDismemberPart::EnablePhys()
{
	if (RootMeshComponent)
	{
		RootMeshComponent->SetVisibility(true);
		//RootMeshComponent->bPauseAnims = 1;

		if (UNeonHitCommon::IsDeathRagdollEnable())
		{// 默认打开，性能调试时通过控制台偶尔关闭
			RootMeshComponent->SetSimulatePhysics(true);
			if (CacheHitImpulse.Length() > 10.0f)
			{// 如果冲量非常小，直接原地Ragdoll即可
				// 使用 Tick 替代 SetTimerForNextTick
				// 使用保存的角度值
				TickState.SetApplyImpulseNextTick(CacheHitImpulse, CacheHitBoneName, CacheUpwardAngle);
			}
		}
	}
}

void ANeonDismemberPart::EnableImpulse()
{
	//RootMeshComponent->AddImpulse(CacheHitImpulse, CacheHitBoneName, true);
}

void ANeonDismemberPart::ApplyDelayedImpulse(FVector Impulse, FName BoneName, float UpwardAngle)
{
	// 安全检查：确保对象和组件仍然有效
	if (!IsValid(this) || !IsValid(RootMeshComponent))
	{
		return;
	}

	if (Impulse.Length() <= 10.0f)
	{
		return;
	}

	// 检查冷却时间：在冷却时间内，不对残肢施加新的物理冲量
	const UNeonHitSettings* HitSettings = UNeonHitSettings::Get();
	float ImpulseCooldownTime = HitSettings ? HitSettings->ImpulseCooldownTime : 1.0f;
	if (ImpulseCooldownTime > 0.0f)
	{
		
		if (UWorld* World = GetWorld())
		{
			float CurrentTime = World->GetTimeSeconds();
			
			// 如果上次施加冲量的时间有效，且仍在冷却时间内，则跳过此次冲量施加
			if (LastImpulseTime >= 0.0f && (CurrentTime - LastImpulseTime) < ImpulseCooldownTime)
			{
				NEON_UE_LOG(this,  LogNeonHitReaction, Verbose, TEXT("[Dismember] %s ApplyDelayedImpulse Skipped (Cooldown), TimeSinceLastImpulse: %.3f, CooldownTime: %.3f"), 
					*GetName(), CurrentTime - LastImpulseTime, ImpulseCooldownTime);
				return;
			}
		}
	}

	// 施加物理冲量
	RootMeshComponent->AddImpulse(Impulse, BoneName, true);
	
	// 更新上次施加冲量的时间（用于冷却时间检查）
	if (UWorld* World = GetWorld())
	{
		LastImpulseTime = World->GetTimeSeconds();
	}
	
#if WITH_EDITOR
	// 绘制残肢冲量的调试图形（使用粉色）
	if (UWorld* World = GetWorld())
	{
		UNeonHitCommon::DebugDrawDismemberPartImpulse(World, RootMeshComponent, Impulse, BoneName, Impulse.Length(), this, UpwardAngle);
	}
#endif
}

void ANeonDismemberPart::EnableMainBodyPhys()
{
	if (DeathRagdollRuntimeInfo && RootMeshComponent)
	{
		RootMeshComponent->SetVisibility(true);
		
		AttachDecalAndNiagara();

		DeathRagdollRuntimeInfo->ApplyDeath();
	}
}

void ANeonDismemberPart::CollectDecalAndNiagaraInfo(USkeletalMeshComponent* ParentMesh)
{
	if (!ParentMesh)
	{
		return;
	}

	// 清空之前的缓存
	CacheDecalInfos.Empty();
	CacheNiagaraInfos.Empty();

	// 收集所有子组件
	TArray<USceneComponent*> TmpChildren;
	ParentMesh->GetChildrenComponents(true, TmpChildren);
	
	for (USceneComponent* Child : TmpChildren)
	{
		if (UDecalComponent* Decal = Cast<UDecalComponent>(Child))
		{
			// 保存贴花信息用于重新生成
			FDismemberPartDecalInfo DecalInfo;
			DecalInfo.DecalMaterial = Decal->GetDecalMaterial();
			DecalInfo.SocketName = Decal->GetAttachSocketName();
			DecalInfo.RelativeTransform = Decal->GetRelativeTransform();
			DecalInfo.DecalSize = Decal->DecalSize;
			DecalInfo.FadeScreenSize = Decal->FadeScreenSize;
			DecalInfo.FadeStartDelay = Decal->FadeStartDelay;
			DecalInfo.FadeDuration = Decal->FadeDuration;
			CacheDecalInfos.Add(DecalInfo);
		}
		else if (UNiagaraComponent* Niagara = Cast<UNiagaraComponent>(Child))
		{
			// 保存Niagara特效信息用于重新生成
			FDismemberPartNiagaraInfo NiagaraInfo;
			NiagaraInfo.NiagaraSystem = Niagara->GetAsset();
			NiagaraInfo.SocketName = Niagara->GetAttachSocketName();
			NiagaraInfo.RelativeTransform = Niagara->GetRelativeTransform();
			NiagaraInfo.bAutoActivate = Niagara->bAutoActivate;
			NiagaraInfo.bWasActive = Niagara->IsActive();
			CacheNiagaraInfos.Add(NiagaraInfo);
		}
	}
}

void ANeonDismemberPart::AttachDecalAndNiagara()
{
	if (!RootMeshComponent)
	{
		return;
	}

	// 重新生成贴花组件
	for (const FDismemberPartDecalInfo& DecalInfo : CacheDecalInfos)
	{
		if (DecalInfo.DecalMaterial && RootMeshComponent)
		{
			// 创建新的贴花组件
			UDecalComponent* NewDecalComponent = NewObject<UDecalComponent>(this);
			if (NewDecalComponent)
			{
				// 先设置附加关系
				NewDecalComponent->SetupAttachment(RootMeshComponent, DecalInfo.SocketName);
				
				// 设置贴花材质
				NewDecalComponent->SetDecalMaterial(DecalInfo.DecalMaterial);
				
				// 设置贴花属性
				NewDecalComponent->DecalSize = DecalInfo.DecalSize;
				NewDecalComponent->FadeScreenSize = DecalInfo.FadeScreenSize;
				NewDecalComponent->FadeStartDelay = DecalInfo.FadeStartDelay;
				NewDecalComponent->FadeDuration = DecalInfo.FadeDuration;

				// 设置相对变换（必须在SetupAttachment之后）
				NewDecalComponent->SetRelativeTransform(DecalInfo.RelativeTransform);

				// 最后注册组件
				NewDecalComponent->RegisterComponent();

				// 保存组件引用，以便在溶解时停止
				GeneratedDecalComponents.Add(NewDecalComponent);
			}
		}
	}

	// 重新生成Niagara特效组件
	for (const FDismemberPartNiagaraInfo& NiagaraInfo : CacheNiagaraInfos)
	{
		if (NiagaraInfo.NiagaraSystem && RootMeshComponent)
		{
			// 创建新的Niagara组件
			UNiagaraComponent* NewNiagaraComponent = NewObject<UNiagaraComponent>(this);
			if (NewNiagaraComponent)
			{
				// 先设置附加关系
				NewNiagaraComponent->SetupAttachment(RootMeshComponent, NiagaraInfo.SocketName);

				// 设置Niagara系统资产
				NewNiagaraComponent->SetAsset(NiagaraInfo.NiagaraSystem);
				NewNiagaraComponent->bAutoActivate = NiagaraInfo.bAutoActivate;

				// 设置相对变换（必须在SetupAttachment之后）
				NewNiagaraComponent->SetRelativeTransform(NiagaraInfo.RelativeTransform);

				// 注册组件
				NewNiagaraComponent->RegisterComponent();

				// 如果原组件是激活的，激活新组件（必须在RegisterComponent之后）
				if (NiagaraInfo.bWasActive || NiagaraInfo.bAutoActivate)
				{
					NewNiagaraComponent->Activate();
				}

				// 保存组件引用，以便在溶解时停止
				GeneratedNiagaraComponents.Add(NewNiagaraComponent);
			}
		}
	}
}

void ANeonDismemberPart::HandleDeathAnimNotify()
{
	if (DeathRagdollRuntimeInfo)
	{
		DeathRagdollRuntimeInfo->EnterRagdoll(false);
	}
}

void ANeonDismemberPart::StopAllEffects()
{
	// 停止并销毁所有生成的Niagara特效
	for (TObjectPtr<UNiagaraComponent> NiagaraComponent : GeneratedNiagaraComponents)
	{
		if (IsValid(NiagaraComponent))
		{
			NiagaraComponent->Deactivate();
			NiagaraComponent->DestroyComponent();
		}
	}
	GeneratedNiagaraComponents.Empty();

	// 销毁所有生成的贴花
	for (TObjectPtr<UDecalComponent> DecalComponent : GeneratedDecalComponents)
	{
		if (IsValid(DecalComponent))
		{
			DecalComponent->DestroyComponent();
		}
	}
	GeneratedDecalComponents.Empty();

	NEON_UE_LOG(this,  LogNeonHitReaction, Verbose, TEXT("[Dismember][Effects] %s stopped all effects due to dissolve"), *GetActorNameOrLabel());
}

void ANeonDismemberPart::OnMainBodyDissolveEffectStarted()
{
	// 当主体的溶解效果启动时，同步启动自己的溶解效果
	// 这确保了普通断肢的溶解时机与主体完全一致
	// 注意：只有订阅了主体 DeathRagdollRuntimeInfo 的 OnDissolveEffectStarted 才会触发此回调
	if (DismemberPartType == EDismemberPartType::Part && DeathRagdollRuntimeInfo)
	{
		// 停止所有特效
		StopAllEffects();

		// 启动自己的溶解效果（bEnableDissolveEffect 的判断在 StartDissolveEffect 内部进行）
		DeathRagdollRuntimeInfo->StartDissolveEffect();
		NEON_UE_LOG(this,  LogNeonHitReaction, Verbose, TEXT("[Dismember][Dissolve] %s DismemberPart started dissolve effect synchronized with main body"), 
			*GetActorNameOrLabel());

#if WITH_EDITOR
		// 屏幕调试信息输出（仅在编辑器运行时）
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Neo.CorpseDebug.Dissolve")))
		{
			if (CVar->GetBool() && GEngine && DeathRagdollRuntimeInfo)
			{
				UHitReactionDataAsset* DebugHitReactionData = DeathRagdollRuntimeInfo->HitReactionData ? DeathRagdollRuntimeInfo->HitReactionData : HitReactionData;
				const FString ConfigTableName = DebugHitReactionData ? DebugHitReactionData->GetName() : TEXT("None");
				const FString DebugMsg = FString::Printf(TEXT("[Dissolve Sync] DismemberPart: %s | Config: %s | Synchronized with main body"),
					*GetActorNameOrLabel(), *ConfigTableName);
				GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Cyan, DebugMsg);
			}
		}
#endif
	}
}

void ANeonDismemberPart::OnSelfDissolveEffectStarted()
{
	// 当自己的溶解效果启动时（用于主体替身），停止所有特效
	if (DismemberPartType == EDismemberPartType::MainBody)
	{
		StopAllEffects();
		NEON_UE_LOG(this,  LogNeonHitReaction, Verbose, TEXT("[Dismember][Dissolve] %s MainBody DismemberPart stopped all effects due to dissolve"), 
			*GetActorNameOrLabel());
	}
}
