#include "NeonSkillTrainLaser.h"

#include "AkGameplayStatics.h"
#include "AkAudioEvent.h"
#include "Engine/AssetManager.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Character/LyraCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Base/Hit/NeonHitCommon.h"
#include "AbilitySystemComponent.h"
#include "AkComponent.h"
#include "Physics/LyraCollisionChannels.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/Spawn/NeonAISceneDestroyable.h"
#include "Buff/NeonBuffManagerSubsystem.h"
#include "Player/LyraPlayerState.h"
#include "Camera/CameraShakeBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "GameFramework/Pawn.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "NeonLaserSkillDataAsset.h"
#include "AbilitySystem/Abilities/Ultimate/NeonBeaconData.h"
#include "Kismet/KismetMathLibrary.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/NeonTrainCarriageBase.h"


ANeonSkillTrainLaser::ANeonSkillTrainLaser(): StartPoint(), DamageEndPoint(), ServerTarget()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	CumuTime = 0.0f;
	AkComponent = CreateDefaultSubobject<UAkComponent>(TEXT("AKComponent"));
	RootComponent = AkComponent;

	BurnAreaMgrComp = CreateDefaultSubobject<UNeonBurnAreaManagerComp>(TEXT("BurnAreaMgrComp"));
}

void ANeonSkillTrainLaser::BeginPlay()
{
	Super::BeginPlay();

	if (!LaserConfig)
	{
		SetActorTickEnabled(false);
		SetLifeSpan(0.1f);
		return;
	}

	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(GetWorld()))
	{
		// 仅在客户端加载粒子特效
		LoadNiagara(LaserConfig->LaserReadyNS, LaserReadyNC);
		// 爆炸特效预加载
		AsyncLoadAssets();
	}
	else
	{
		// DS逻辑
		ParsePlayerIdx();
	}

	// 缓存轨道列车实例指针
	CacheNeonTrainInst();

	MakeBurnAreaConfig();
}

void ANeonSkillTrainLaser::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	LoadedEffects.Empty();
	

	
	Super::EndPlay(EndPlayReason);
}

void ANeonSkillTrainLaser::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, DamageEndPoint);
	DOREPLIFETIME(ThisClass, StartPoint);
	DOREPLIFETIME(ThisClass, PlayerUID);
}

void ANeonSkillTrainLaser::LaunchLaser(FVector InEndPoint)
{
	if (HasAuthority())
	{
		DamageEndPoint = InEndPoint;
		MulticastOnLaunchLaser(DamageEndPoint);
	}
}

void ANeonSkillTrainLaser::MulticastOnLaunchLaser_Implementation(const FVector& InEndPoint)
{
	if (!IsNetMode(ENetMode::NM_DedicatedServer))
	{
		PlayLaunchEffects(InEndPoint);
	}
}

void ANeonSkillTrainLaser::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bHasExploded)
	{
		// 激光已爆炸, 后续逻辑不再执行, 直接返回
		return;
	}

	// 时间累积
	CumuTime += DeltaTime;
	if (CumuTime <= LaserConfig->DamageDuration+LaserConfig->DelayTime)
	{
		// 更新激光的世界位置
		UpdateLaserPosition(DeltaTime);

		// 当预瞄阶段结束后, 仅在DS侧进行伤害判定
		if (HasAuthority() && CumuTime >= LaserConfig->DelayTime)
		{
			// 检测激光影响区域
			DetectArea(DeltaTime);
		}
	}
	else
	{
		bHasExploded = true;
		// 执行爆炸逻辑
		ExecuteExplosion();

		// 设置生命周期(取灼烧贴花的持续时间), 自动销毁Actor
		SetLifeSpan(LaserConfig->DecalFadeStartDelay+LaserConfig->DecalFadeDuration);
		
		
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		FMissileLaunchEvent EventData;
		EventData.MissileType = EEmitPayload::TrainLaser;
		EventData.MissileStage = ENeonMissileStage::ToComplete;
		EventData.PlayerUID = PlayerUID;
		if (ANeonTrainBase* Train= Cast<ANeonTrainBase>(GetOwner()))
		{
			EventData.CarriageInstance = Cast<AActor>(Train->GetTrainCarriageInst(PlayerUID));
		}
	
		MessageSubsystem.BroadcastMessage(FGameplayTag::RequestGameplayTag(FName("Event.Skill.Missile.Launch")), EventData);
		
		LaunchComplete();
	}
}

void ANeonSkillTrainLaser::PlayLaunchEffects(const FVector& InEndPoint)
{
	if (!LaserConfig->LaserIntroSound.IsNull())
	{
		// 播放目标点音效
		UAkGameplayStatics::PostEventAtLocation(
			LaserConfig->LaserIntroSound.LoadSynchronous(),
			InEndPoint,
			FRotator::ZeroRotator,
			GetWorld()
		);
	}

	// 在发射者位置播放音效
	if (APawn* InstigatorPawn = GetInstigator())
	{
		UAkGameplayStatics::PostEvent(
			LaserConfig->LaserConfirmSound.LoadSynchronous(),
			InstigatorPawn,
			0,
			FOnAkPostEventCallback(),
			true
		);

		if (InstigatorPawn->IsLocallyControlled())
		{
			UAkGameplayStatics::PostEvent(
				LaserConfig->LaserVoiceSound.LoadSynchronous(),
				InstigatorPawn,
				0,
				FOnAkPostEventCallback(),
				true
			);
		}
	}
}

void ANeonSkillTrainLaser::LoadNiagara(const TSoftObjectPtr<UNiagaraSystem> LaserNS, TObjectPtr<UNiagaraComponent>& LaserNC, bool bActivate)
{
	if (!LaserNS.IsNull())
	{
		FFXSystemSpawnParameters SpawnParams;
		SpawnParams.SystemTemplate = LaserNS.LoadSynchronous();
		SpawnParams.AttachToComponent = GetRootComponent();
		SpawnParams.Location = FVector::ZeroVector;
		SpawnParams.Rotation = FRotator::ZeroRotator;
		SpawnParams.bAutoDestroy = false;
		SpawnParams.bAutoActivate = false;
		SpawnParams.WorldContextObject = this;

		LaserNC = UNiagaraFunctionLibrary::SpawnSystemAttachedWithParams(SpawnParams);

		if (LaserNC)
		{
			LaserNC->Activate(bActivate);
			LaserNC->SetVisibility(bActivate);
		}
	}
}

void ANeonSkillTrainLaser::UpdateTraceLocation(float DeltaTime)
{
	// 激光起点
	StartPoint = NeonTrainPtr ? NeonTrainPtr->GetTrainCarLocation(PlayerUID) : FVector(0.0f, 0.0f, 10000.0f);

	// 降帧刷新激光终点
	if (GFrameCounter%3==0 && CumuTime>=LaserConfig->DelayTime)
	{
		RefreshDropPoint(DamageEndPoint);
	}

	// 计算追踪方向, 更新跟踪点坐标
	FVector DirectionToTarget = ServerTarget - DamageEndPoint;
	float DistanceToTarget = DirectionToTarget.Size();
	if (DistanceToTarget > 1.0f && ServerTarget!=FVector::ZeroVector)
	{
		DirectionToTarget.Normalize();

		float MoveDistance = LaserConfig->LockMoveSpeed * DeltaTime;

		if (DistanceToTarget <= MoveDistance)
		{
			DamageEndPoint = ServerTarget;
		}
		else
		{
			DamageEndPoint += DirectionToTarget * MoveDistance;
		}
	}

	if (GFrameCounter % 4 == 0 && CumuTime >= LaserConfig->DelayTime)
	{
		FVector TraceStart = DamageEndPoint + FVector(0, 0, 50);
		FVector TraceEnd = DamageEndPoint - FVector(0, 0, 500);
		FHitResult HitResult;
		FCollisionQueryParams QueryParams;
		QueryParams.bTraceComplex = false;
		QueryParams.AddIgnoredActor(this);

		bool bHit = GetWorld()->LineTraceSingleByChannel(
			HitResult,
			TraceStart,
			TraceEnd,
			ECC_Visibility,
			QueryParams
		);

		//选到点更新DamageEndPoint位置；未选到保持原来的位置 不能使用TraceEnd
		if (bHit)
		{
			if (HitResult.Location.Z <= DamageEndPoint.Z)
			{
				DamageEndPoint = HitResult.Location;
			}
		}
	}
}

void ANeonSkillTrainLaser::InterpClientTargetPoint(float DeltaTime)
{
	if (ClientDamageEndPoint == FVector::ZeroVector)
	{
		ClientDamageEndPoint = DamageEndPoint;
	}

	ClientDamageEndPoint.X = FMath::FInterpTo(
		ClientDamageEndPoint.X,
		DamageEndPoint.X,
		DeltaTime,
		2.f
	);

	ClientDamageEndPoint.Y = FMath::FInterpTo(
		ClientDamageEndPoint.Y,
		DamageEndPoint.Y,
		DeltaTime,
		2.f
	);

	ClientDamageEndPoint.Z = FMath::FInterpTo(
		ClientDamageEndPoint.Z,
		DamageEndPoint.Z,
		DeltaTime,
		10.f
	);
}

void ANeonSkillTrainLaser::SpawnClientDecal(float CurrentTime)
{
	// 射线检测 正负1m
	FVector TraceStart = ClientDamageEndPoint + FVector(0, 0, 100);
	FVector TraceEnd = ClientDamageEndPoint - FVector(0, 0, 100);

	// 根据命中数据设置贴花旋转
	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.bTraceComplex = false;
	bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		QueryParams
	);
	FRotator DecalRotation = FRotator(-90, 0, 0);
	if (bHit)
	{
		DecalRotation = (-HitResult.ImpactNormal).Rotation();
	}

	// 贴花参数
	FDecalSpawnParameters Parameters;
	Parameters.DecalMaterial = LaserConfig->TrackDecal.LoadSynchronous();
	Parameters.DecalSize = FVector(128.0f, 256.0f, 256.0f) * LaserConfig->DecalSize;
	Parameters.DecalFadeStartDelay = LaserConfig->DecalFadeStartDelay;
	Parameters.DecalFadeDuration = LaserConfig->DecalFadeDuration;

	// 在指定位置生成贴花
	auto DecalComponent = UGameplayStatics::SpawnDecalAtLocation(
		this,
		LaserConfig->TrackDecal.LoadSynchronous(),
		Parameters.DecalSize,
		ClientDamageEndPoint,
		DecalRotation
	);

	// 设置特效淡出时间
	if (DecalComponent)
	{
		DecalComponent->SetFadeOut(Parameters.DecalFadeStartDelay, Parameters.DecalFadeDuration, false);
	}

	// 记录本次时间戳
	LastDecalSpawnTime = CurrentTime;
}

void ANeonSkillTrainLaser::UpdateTrainFortRotation(float DeltaTime)
{
	if (!NeonTrainPtr)
	{
		CacheNeonTrainInst();
	}

	if (NeonTrainPtr)
	{
		// 刷新炮台角度
		NeonTrainPtr->UpdateMuzzleAngle(PlayerUID, 90.0f, DamageEndPoint);
	}
}

void ANeonSkillTrainLaser::UpdateNiagaraPosition()
{
	// 刷新喷射激光
	if (LaserJettingNC)
	{
		LaserJettingNC->SetWorldLocation(StartPoint);
		LaserJettingNC->SetVariablePosition(FName(TEXT("LaserHitPosition")), ClientDamageEndPoint);
	}

	// 刷新伤害激光
	if (LaserHitNC)
	{
		LaserHitNC->SetWorldLocation(ClientDamageEndPoint);
		// 缩放比例
		float Scale = FMath::LerpStable(1, 3.5, (CumuTime-LaserConfig->DelayTime)/LaserConfig->DamageDuration);
		LaserHitNC->SetVariableFloat(FName(TEXT("Scale")), Scale);
	}
	AkComponent->SetWorldLocation(ClientDamageEndPoint);
}

void ANeonSkillTrainLaser::UpdateLaserPosition(float DeltaTime)
{
	// 多端更新火车炮台旋转角度
	UpdateTrainFortRotation(DeltaTime);

	// 在权威端更新光柱起点与终点位置
	if (HasAuthority())
	{
		UpdateTraceLocation(DeltaTime);
	}

	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(GetWorld()))
	{// Client or Standalone
		InterpClientTargetPoint(DeltaTime);

		if (LaserReadyNC)
		{
			LaserReadyNC->SetWorldLocation(StartPoint);
			LaserReadyNC->SetVariablePosition(FName(TEXT("LaserHitPosition")), ClientDamageEndPoint);
		}

		// 从预瞄到喷射, 存在时间延迟
		if (CumuTime >= LaserConfig->DelayTime)
		{
			if (!bHasArriveGround)
			{
				// 创建特效
				LaserJettingNC = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), LaserConfig->LaserJettingNS.LoadSynchronous(), DamageEndPoint);
				LaserHitNC = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), LaserConfig->LaserHitNS.LoadSynchronous(), DamageEndPoint);
				LoopSoundID = AkComponent->PostAkEvent(LaserConfig->LaserLoopSound.LoadSynchronous(), 0, FOnAkPostEventCallback());

				// 预瞄结束, 激光到达地面
				bHasArriveGround = true;
			}

			// 更新粒子特效位置
			UpdateNiagaraPosition();

			// 刷新镜头抖动
			RefreshCamaraShake();

			// 初始化激光扫掠路径的灼烧区域
			CreateBurnArea(ClientDamageEndPoint);
		}
	}
	else
	{
		// 在DS侧初始化激光扫掠路径的灼烧区域, 传入的位置参数不一样
		CreateBurnArea(DamageEndPoint);
	}
}

void ANeonSkillTrainLaser::DetectArea(float DeltaTime)
{
	// 累积时间
	AdditiveTime += DeltaTime;
	if (AdditiveTime < LaserConfig->DamageInterval)
	{
		return;
	}
	TArray<AActor*> SphereOutActors;
	TArray<AActor*> CapsuleOutActors;

	// 球体检测
	UKismetSystemLibrary::SphereOverlapActors(
		this,
		DamageEndPoint,
		LaserConfig->SphereRadius,
		LaserConfig->ObjectTypes,
		AActor::StaticClass(),
		TArray<AActor*>(),
		SphereOutActors
	);

	// 坐标换算
	FVector DeteLineDir = (DamageEndPoint - StartPoint).GetSafeNormal();
	FVector XAxis = FVector::CrossProduct(FVector::UpVector, DeteLineDir).GetSafeNormal();
	FVector YAxis = FVector::CrossProduct(DeteLineDir, XAxis).GetSafeNormal();
	FRotator Rotation = FRotationMatrix::MakeFromXY(XAxis, YAxis).Rotator();

	// 圆柱体检测
	UKismetSystemLibrary::CapsuleOverlapActorsWithOrientation(
		this,
		DamageEndPoint,
		LaserConfig->CylinderRadius,
		LaserConfig->CylinderHeight,
		Rotation,
		LaserConfig->ObjectTypes,
		AActor::StaticClass(),
		TArray<AActor*>(),
		CapsuleOutActors
	);

	// 合并检测结果
	TSet<AActor*> UniqueActors;
	UniqueActors.Append(CapsuleOutActors);
	UniqueActors.Append(SphereOutActors);

	// 按指定间隔施加伤害
	MakeDamage(UniqueActors);

	// 计时重置
	AdditiveTime -= LaserConfig->DamageInterval;


#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	// 绘制调试框
	if (bEnableDrawDebug)
	{
		// 球体
		DrawDebugSphere(
			GetWorld(),
			DamageEndPoint,
			LaserConfig->SphereRadius,
			24, // 圆滑参数 
			FColor::Green,
			false, // 非持久化
			0.5f, // 显示2秒
			0, // 优先级
			2.f // 线宽
		);

		// 圆柱体
		DrawDebugCapsule(
			GetWorld(),
			DamageEndPoint,
			LaserConfig->CylinderHeight,
			LaserConfig->CylinderRadius,
			Rotation.Quaternion(),
			FColor::Green,
			false, // 非持久化
			0.5f, // 持续时间
			0, // 优先级
			1.5f // 线宽
		);
	}
#endif
}

void ANeonSkillTrainLaser::MakeDamage(TSet<AActor*> DamageActors)
{
	if (DamageActors.IsEmpty() || !HasAuthority())
	{
		return;
	}

	for (auto DamageTarget : DamageActors)
	{
		FVector TargetLocation = UNeonBlueprintFunctionLibrary::GetAIPawnCenterPoint(DamageTarget);
		// 构造命中数据
		FHitResult HitResult;
		HitResult.TraceStart = DamageEndPoint;
		HitResult.TraceEnd = TargetLocation;
		HitResult.ImpactPoint = TargetLocation;
		HitResult.Location = TargetLocation;
		HitResult.ImpactNormal = (DamageEndPoint - TargetLocation).GetSafeNormal();
		HitResult.BoneName = TEXT("None");
		HitResult.HitObjectHandle = DamageTarget;
		HitResult.bBlockingHit = true;

		// 如果是场景可破坏物, 则获取PrimitiveComponent
		if (auto SceneDestroyable = Cast<ANeonAISceneDestroyable>(DamageTarget))
		{
			HitResult.Component = SceneDestroyable->PrimitiveComponent;
		}

		// 施加激光伤害
		ApplyHitDamageToTarget(DamageTarget, HitResult);
	}
}

void ANeonSkillTrainLaser::ApplyHitDamageToTarget(AActor* TargetActor, const FHitResult& HitResult)
{
	if (!HasAuthority() || !GetInstigator() || !LaserConfig)
	{
		return;
	}

	// 伤害参数上下文
	FNeonDamageContext DamageContext;
	DamageContext.Instigator = GetInstigator();   // 发射激光的玩家
	DamageContext.DamageCauser = this;
	DamageContext.DamageHitResult = HitResult;
	DamageContext.Damage = LaserConfig->ContinueDamageConfig.Damage;			   // 激光喷溅伤害
	DamageContext.DamageTypeTag = LaserConfig->ContinueDamageConfig.DamageTypeTag; // 激光喷溅伤害标签
	DamageContext.CommonDamageInfo = LaserConfig->ContinueDamageConfig.CommonDamageInfo;
	DamageContext.DamageCauserExtendInfo.CauserOrigin = DamageEndPoint;
	DamageContext.DamageCauserExtendInfo.DamageRadius = LaserConfig->SphereRadius;

	// 应用伤害
	UNeonHitCommon::ApplyDamage(TargetActor, DamageContext);

	// Apply Buff 燃烧Buff
	if (UNeonBuffManagerSubsystem* BuffManager = UNeonBuffManagerSubsystem::Get(this))
	{
		if (LaserConfig->bIsApplyBurnBuff)
		{
			FBuffContext BuffContext;
			BuffContext.HitResult = HitResult;
			BuffManager->AddBuff(TargetActor, LaserConfig->LaserBuffConfig, BuffContext, DamageContext.Instigator.Get());
		}
	}
}

void ANeonSkillTrainLaser::ApplyExplosionDamageToTarget(AActor* TargetActor, const FHitResult& HitResult)
{
	if (!HasAuthority() || !GetInstigator() || !LaserConfig)
	{
		return;
	}

	if (ALyraCharacter* InstigatorCharacter = GetInstigator<ALyraCharacter>())
	{
		if (UAbilitySystemComponent* InstigatorASC = InstigatorCharacter->GetAbilitySystemComponent())
		{
			// 爆炸内圈外圈距离衰减
			float DamageRatio = 1.0;
			CalculateDamageRatio(HitResult.Distance, DamageRatio);

			// 伤害参数上下文
			FNeonDamageContext DamageContext;
			DamageContext.Instigator = GetInstigator();
			DamageContext.DamageCauser = this;
			DamageContext.DamageHitResult = HitResult;
		
			DamageContext.Damage = LaserConfig->ExplosionDamageConfig.Damage * DamageRatio;
			DamageContext.DamageTypeTag = LaserConfig->ExplosionDamageConfig.DamageTypeTag;
			DamageContext.CommonDamageInfo = LaserConfig->ExplosionDamageConfig.CommonDamageInfo;
			DamageContext.DamageCauserExtendInfo.CauserOrigin = DamageEndPoint;
			DamageContext.DamageCauserExtendInfo.DamageRadius = LaserConfig->ExplosionRadius;
			
			UNeonHitCommon::ApplyDamage(TargetActor, DamageContext);
		}
	}
}

void ANeonSkillTrainLaser::ExecuteExplosion()
{
	if (NeonTrainPtr)
	{
		// 刷新炮台角度
		NeonTrainPtr->UpdateMuzzleAngle(PlayerUID, 0.0f, DamageEndPoint);
	}

	auto CleanLaser = [](TObjectPtr<UNiagaraComponent>& LaserNC)
	{
		if (LaserNC)
		{
			LaserNC->DestroyComponent();
			LaserNC = nullptr;
		}
	};

	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(GetWorld()))
	{
		// 销毁特效
		CleanLaser(LaserReadyNC);
		CleanLaser(LaserJettingNC);
		CleanLaser(LaserHitNC);

		// 加载爆炸特效
		if (!LaserConfig->LaserExplosionNS.IsNull())
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				GetWorld(),
				LaserConfig->LaserExplosionNS.LoadSynchronous(),
				DamageEndPoint
			);
		}

		// 播放爆炸音效
		if (!LaserConfig->LaserExplosionSound.IsNull())
		{
			UAkGameplayStatics::PostEventAtLocation(LaserConfig->LaserExplosionSound.LoadSynchronous(), DamageEndPoint, FRotator::ZeroRotator, GetWorld());
		}

		// 停止循环音效
		if (LoopSoundID != AK_INVALID_PLAYING_ID)
		{
			UNeonBlueprintFunctionLibrary::StopSoundEvent(LoopSoundID);
			LoopSoundID = AK_INVALID_PLAYING_ID;
		}

		// 爆炸镜头抖动
		PlayCamareShake(LaserConfig->ExplosionCameraShake, LaserConfig->InnerRadius, LaserConfig->ExplosionShakeRadius);
	}

	// 仅在权威端处理爆炸伤害
	if (HasAuthority())
	{
		// 球体检测
		TArray<AActor*> SphereOutActors;
		UKismetSystemLibrary::SphereOverlapActors(
			this,
			DamageEndPoint,
			LaserConfig->ExplosionRadius,
			LaserConfig->ObjectTypes,
			AActor::StaticClass(),
			TArray<AActor*>(),
			SphereOutActors
		);

		EDrawDebugTrace::Type DrawType = bEnableDrawDebug ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None;

		// 射线检测
		for (auto TargetActor : SphereOutActors)
		{
			FHitResult OutHitResult;
			TArray<AActor*> InActorsToIgnore = SphereOutActors;
			InActorsToIgnore.Remove(TargetActor);
			bool bHit = UKismetSystemLibrary::LineTraceSingle(
				GetWorld(),
				DamageEndPoint,
				UNeonBlueprintFunctionLibrary::GetAIPawnCenterPoint(TargetActor),
				UEngineTypes::ConvertToTraceType(Neon_TraceChannel_SuperLaser),
				true,
				InActorsToIgnore,
				DrawType,
				OutHitResult,
				true
			);

			if (bHit && OutHitResult.GetActor() == TargetActor)
			{
				ApplyExplosionDamageToTarget(TargetActor, OutHitResult);
			}
		}
	}
}

void ANeonSkillTrainLaser::RefreshDropPoint(const FVector& DropPoint)
{
	// 判断是否已保存追踪目标 或 是否为多目标追踪模式
	if (!LargestTarget.IsValid() || LaserConfig->bMultiTracking)
	{
		// 获取激光落点周围的Character, 由于仅考虑水平距离, 故选用圆柱体检测
		TArray<AActor*> OutActors;
		UKismetSystemLibrary::CapsuleOverlapActors(
			this,
			DropPoint,
			LaserConfig->LockRadius,
			LaserConfig->LockHigh,
			LaserConfig->ObjectTypes,
			ACharacter::StaticClass(),
			TArray<AActor*>(),
			OutActors
		);

		// 解析目标
		if (OutActors.Num() > 0)
		{
			float MaxVolume = 0.f;
			float MinDistance = MAX_FLT;

			// 遍历区域内目标
			for (AActor* OutActor : OutActors)
			{
				if (ANeonCharacterBase* Target = Cast<ANeonCharacterBase>(OutActor))
				{
					// 目标是否为敌人 or 目标是否存活
					if (!UNeonAIBlueprintLibrary::IsHostile(GetInstigator(), Target) || !Target->IsAlive())
					{
						continue;
					}

					//bot 不选
					if (UNeonBlueprintFunctionLibrary::IsFriendlyAI(Target)) continue;

					// 计算目标的包围盒大小
					FVector BoxExtent;
					UNeonBlueprintFunctionLibrary::GetStableActorBounds(Target, BoxExtent);
					float CurrentVolume = BoxExtent.X * BoxExtent.Y * BoxExtent.Z;

					// 目标到激活落点距离
					float CurrentDistance = UKismetMathLibrary::Vector_Distance(DropPoint, UNeonBlueprintFunctionLibrary::GetAIPawnCenterPoint(Target));

					if (CurrentVolume > MaxVolume) // 优先选择包围盒最大的敌人追踪
					{
						MaxVolume = CurrentVolume;
						LargestTarget = Target;
						MinDistance = FMath::Min(MinDistance, CurrentDistance);
					}
					else if (CurrentVolume == MaxVolume) // 相同大小, 则选择最近的目标
					{
						if (CurrentDistance < MinDistance)
						{
							MinDistance = CurrentDistance;
							LargestTarget = Target;
						}
					}
				}
			}
		}
	}

	// 获取追踪目标的坐标 && LargestTarget->IsAlive()
	if (LargestTarget.IsValid())
	{
		FVector TrackTargetLocation = UNeonBlueprintFunctionLibrary::GetAIPawnCenterPoint(LargestTarget.Get());
		ServerTarget = TrackTargetLocation - FVector(0.0f, 0.0f, LargestTarget->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	}
	else
	{
		ServerTarget = FVector::ZeroVector;
	}
}

void ANeonSkillTrainLaser::CalculateDamageRatio(float Distance, float& OutDamageRatio) const
{
	OutDamageRatio = 1.0f;
	if (Distance > LaserConfig->InnerRadius)
	{
		if (!LaserConfig->AttenuationCurve.IsNull())
		{
			// 使用配置的曲线计算伤害比例
			float RangePercent = FMath::GetRangePct(LaserConfig->InnerRadius, LaserConfig->ExplosionRadius, Distance);
			if (UCurveFloat* LoadedCurve = LaserConfig->AttenuationCurve.LoadSynchronous())
			{
				OutDamageRatio = FMath::Max(0.0f, LoadedCurve->GetFloatValue(RangePercent));
			}
		}
		//else
		//{
		//	// 没有配置曲线时的线性衰减
		//	OutDamageRatio = FMath::GetRangePct(ExplosionRadius, InnerRadius, Distance);
		//}
	}
}

void ANeonSkillTrainLaser::ParsePlayerIdx()
{
	// 初始化玩家索引
	if (ALyraCharacter* InstigatorCharacter = GetInstigator<ALyraCharacter>())
	{
		if (ALyraPlayerState* LyraPS = InstigatorCharacter->GetLyraPlayerState())
		{
			PlayerUID = LyraPS->GetPlayerUID();
		}
	}
}

void ANeonSkillTrainLaser::PlayCamareShake(TSubclassOf<UCameraShakeBase> CamaraShakeMode, float ShakeInnerRadius, float ShakeOuterRadius)
{
	if (!CamaraShakeMode)
	{
		return;
	}

	APlayerController* TargetPC = GetWorld()->GetFirstPlayerController();
	if (!TargetPC || !TargetPC->IsLocalController() || !TargetPC->PlayerCameraManager)
	{
		return;
	}

	// 停止持续震动
	if (CameraShakeInst)
	{
		TargetPC->PlayerCameraManager->StopCameraShake(CameraShakeInst);
	}

	// 仅在主控客户端表现镜头抖动效果
	if (APawn* Pawn = TargetPC->GetPawn())
	{
		const FVector PawnLocation = Pawn->GetActorLocation();
		const float Distance = FVector::Dist(DamageEndPoint, PawnLocation);

		// 计算衰减强度
		float FalloffIntensity = 1.0f;
		if (Distance > ShakeInnerRadius)
		{
			FalloffIntensity = 1.0f - FMath::Clamp((Distance - ShakeInnerRadius) / (ShakeOuterRadius - ShakeInnerRadius), 0.0f, 1.0f);
			FalloffIntensity = FMath::Pow(FalloffIntensity, 2.0f); // 指数衰减
		}

		// 播放抖动效果
		if (FalloffIntensity > 0.0f)
		{
			TargetPC->PlayerCameraManager->StartCameraShake(CamaraShakeMode, FalloffIntensity, ECameraShakePlaySpace::CameraLocal, FRotator::ZeroRotator);
		}
	}
}

void ANeonSkillTrainLaser::RefreshCamaraShake()
{
	// 获取客户端的主控玩家
	APlayerController* TargetPC = GetWorld()->GetFirstPlayerController();
	if (!TargetPC || !TargetPC->IsLocalController() || !TargetPC->PlayerCameraManager)
	{
		return;
	}

	if (APawn* Pawn = TargetPC->GetPawn())
	{
		const FVector PawnLocation = Pawn->GetActorLocation();
		const float Distance = FVector::Dist(DamageEndPoint, PawnLocation);

		if (Distance <= LaserConfig->HitShakeRadius && !bIsNearLaser)
		{
			// 开始相机抖动
			bIsNearLaser = true;
			CameraShakeInst = TargetPC->PlayerCameraManager->StartCameraShake(LaserConfig->HitCameraShake, 1.0f, ECameraShakePlaySpace::CameraLocal, FRotator::ZeroRotator);
		}
		else if (Distance > LaserConfig->HitShakeRadius && bIsNearLaser)
		{
			// 停止相机抖动
			bIsNearLaser = false;
			if (CameraShakeInst)
			{
				TargetPC->PlayerCameraManager->StopCameraShake(CameraShakeInst);
			}
		}
	}
}

#pragma region AsyncLoading
void ANeonSkillTrainLaser::AsyncLoadAssets()
{
	AssetsToLoad.Empty();

	// 喷溅特效
	if (!LaserConfig->LaserJettingNS.IsNull())
	{
		AssetsToLoad.Add(LaserConfig->LaserJettingNS.ToSoftObjectPath());
	}

	// 伤害特效
	if (!LaserConfig->LaserHitNS.IsNull())
	{
		AssetsToLoad.Add(LaserConfig->LaserHitNS.ToSoftObjectPath());
	}

	// 爆炸特效
	if (!LaserConfig->LaserExplosionNS.IsNull())
	{
		AssetsToLoad.Add(LaserConfig->LaserExplosionNS.ToSoftObjectPath());
	}

	if (AssetsToLoad.Num() > 0)
	{
		FStreamableManager& StreamableManager = UAssetManager::GetStreamableManager();
		StreamableHandle = StreamableManager.RequestAsyncLoad(AssetsToLoad, FStreamableDelegate::CreateUObject(this, &ThisClass::AsyncLoadComplete));
	}
}

void ANeonSkillTrainLaser::AsyncLoadComplete()
{
	if (!StreamableHandle.IsValid())
	{
		return;
	}

	LoadedEffects.Empty();
	TArray<UObject*> LoadedAssets;
	StreamableHandle->GetLoadedAssets(LoadedAssets);

	// 持有特效
	LoadedEffects = LoadedAssets;
	StreamableHandle.Reset();
}
#pragma endregion AsyncLoading


void ANeonSkillTrainLaser::CacheNeonTrainInst()
{
	// 缓存列车指针
	if (!NeonTrainPtr)
	{
		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), ANeonTrainBase::StaticClass(), FoundActors);
		if (!FoundActors.IsEmpty())
		{
			NeonTrainPtr = Cast<ANeonTrainBase>(FoundActors[0]);
		}
	}
}

void ANeonSkillTrainLaser::MakeBurnAreaConfig()
{
	BurnConfig.TrackDecal = LaserConfig->TrackDecal.LoadSynchronous();
	BurnConfig.DecalSize = LaserConfig->DecalSize;
	BurnConfig.DecalFadeStartDelay = LaserConfig->DecalFadeStartDelay;
	BurnConfig.DecalFadeDuration = LaserConfig->DecalFadeDuration;

	BurnConfig.BurnFireNS = LaserConfig->BurnFireNS.LoadSynchronous();
	BurnConfig.RandomSeed = LaserConfig->RandomSeed;
	BurnConfig.SpawnCount = LaserConfig->SpawnCount;
	BurnConfig.ObjectTypes = LaserConfig->ObjectTypes;
	BurnConfig.BurnAreaBuff = LaserConfig->BurnAreaBuff;

	// 向灼烧区域管理器传入相关配置
	BurnAreaMgrComp->SetBurnAreaConfig(BurnConfig);
}

void ANeonSkillTrainLaser::CreateBurnArea(FVector InLocation)
{
	// 通过时间间隔控制贴花密度
	float CurrTime = GetWorld()->GetTimeSeconds();
	if (CurrTime-LastDecalSpawnTime >= LaserConfig->DecalSpawnTimeInterval)
	{
		LastDecalSpawnTime = CurrTime;
	}

	// 通过距离控制贴花密度, 胶囊体半径乘以2
	float CurrDist = FVector::Dist(LastDecalSpawnLocation, InLocation);
	if (CurrDist >= BurnConfig.DecalSize.X*2.0f*LaserConfig->DecalSpawnDistInterval)
	{
		// 射线检测 正负一米
		FVector TraceStart = InLocation + FVector(0.0f, 0.0f, 100.0f);
		FVector TraceEnd = InLocation - FVector(0.0f, 0.0f, 100.0f);;

		// 根据命中数据设置贴花旋转
		FHitResult HitResult;
		FCollisionQueryParams QueryParams;
		QueryParams.bTraceComplex = false;
		bool bHit = GetWorld()->LineTraceSingleByChannel(
			HitResult,
			TraceStart,
			TraceEnd,
			ECC_Visibility,
			QueryParams
		);

		// 默认在Pitch轴旋转90度
		FRotator DecalRotation = FRotator(-90.0f, 0.0f, 0.0f);
		if (bHit)
		{
			DecalRotation = (-HitResult.ImpactNormal).Rotation();
		}

		// 随机缩放系数
		float RandomScale = FMath::RandRange(LaserConfig->MinRandomScale, LaserConfig->MaxRandomScale);
		
		// 初始化灼烧区域
		BurnAreaMgrComp->InitBurnArea(InLocation, DecalRotation, RandomScale);
		LastDecalSpawnLocation = InLocation;
	}
}