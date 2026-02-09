// Refactoring MultiStageMissile

#include "NeonStageMissileBase.h"
#include "AkAudioEvent.h"
#include "AkGameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "LyraLogChannels.h"
#include "Engine/Engine.h"
#include "NeonStageMissileDataAsset.h"
#include "Character/LyraCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "UltimateTrain/NeonTrainCarriageBase.h"

#pragma region Bezier
namespace NeonStageMissileBase
{
	// 一次贝塞尔曲线
	static FVector CubicBezier(const FVector& P0, const FVector& P1, const FVector& P2, const FVector& P3, const float t)
	{
		const FVector P01 = FMath::Lerp(P0, P1, t);
		const FVector P12 = FMath::Lerp(P1, P2, t);
		const FVector P23 = FMath::Lerp(P2, P3, t);
		const FVector P012 = FMath::Lerp(P01, P12, t);
		const FVector P123 = FMath::Lerp(P12, P23, t);

		return FMath::Lerp(P012, P123, t);
	}
}
#pragma endregion Bezier


ANeonStageMissileBase::ANeonStageMissileBase()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	// 根碰撞组件
	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetRootComponent(CollisionSphere);

	SkeleMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMesh"));
	SkeleMeshComponent->SetupAttachment(CollisionSphere);
	SkeleMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 抛体组件
    ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->SetUpdatedComponent(CollisionSphere);
	ProjectileMovement->SetIsReplicated(false);			  // 禁用同步,避免拉扯
	// ProjectileMovement->bRotationFollowsVelocity = true;  // 设置Mesh跟随速度方向
	ProjectileMovement->bShouldBounce = false;            // 不反弹
	ProjectileMovement->ProjectileGravityScale = 0.0f;    // 设置为无重力
}

void ANeonStageMissileBase::BeginPlay()
{
    Super::BeginPlay();

	if (!MissileConfig)
	{
		SetActorTickEnabled(false);
		SetLifeSpan(0.1f);
		UE_LOG(LogNeonSkill, Error, TEXT("MissileConfig is nullptr, please check Blueprint!"));
		return;
	}

	// 记录导弹出射初始位置
	PrevLocation = GetActorLocation();

	// 配置抛体组件
	ProjectileMovement->InitialSpeed = MissileConfig->AscendSpeed;
	ProjectileMovement->MaxSpeed = MissileConfig->AscendSpeed;

	// todo:玩家死亡后这里获取的Instigator为空, 拿到的值是错误的, 还可能会崩溃, 后续可以考虑把导弹的Owner设置为PlayerController, 然后判断是否是本地玩家
	if (const APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		bIsInstigatorLocalControlled = PC->IsLocalController();
	}
	
}



void ANeonStageMissileBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, HomingBeacon);
	DOREPLIFETIME(ThisClass, CurrentStage);
	DOREPLIFETIME(ThisClass, StageProgress);
	DOREPLIFETIME(ThisClass, PlayerUID);
	DOREPLIFETIME(ThisClass, TrainBase);
}

void ANeonStageMissileBase::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

	// 权威端逻辑
	if (HasAuthority())
	{
		switch (CurrentStage)
		{
		case ENeonMissileStage::Ready:
			ReadyStageTick(DeltaTime);
			break;
		case ENeonMissileStage::Launch:
			LaunchStageTick(DeltaTime);
			break;
		case ENeonMissileStage::Ascend:
			AscendStageTick(DeltaTime);
			break;
		case ENeonMissileStage::Cruise:
			CruiseStageTick(DeltaTime);
			break;
		case ENeonMissileStage::ToDive:
			ToDiveStageTick(DeltaTime);
			break;
		case ENeonMissileStage::Descend:
			DescendStageTick(DeltaTime);
			break;
		case ENeonMissileStage::ToComplete:
			ToCompleteStageTick(DeltaTime);
			break;
		case ENeonMissileStage::Complete:
			CompleteStageTick(DeltaTime);
			break;
		case ENeonMissileStage::Recycle:
			RecycleStageTick(DeltaTime);
			break;
		}
	}
	
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (false)
	{
		FColor CurrColor = HasAuthority() ? FColor::Green : FColor::Black;
		DrawDebugSphere(GetWorld(), GetActorLocation(), 20.0f, 12, CurrColor, false, 10.0f, 0, 5.0f);
	}
#endif
}

void ANeonStageMissileBase::LaunchMissile(AActor* InHomingBeacon, const FVector& InHomingPoint)
{
	// 权威端逻辑
	if (HasAuthority())
	{
		HomingBeacon = InHomingBeacon;
		// 初始化准备参数(多播RPC)
		InitReadyStage(InHomingPoint, bIsLastOne);
		
		// 设置当前阶段
		CurrentStage = ENeonMissileStage::Ready;
	}
}

void ANeonStageMissileBase::ReadyStageTick_Implementation(float DeltaTime)
{
	// 初始化参数
	PrevLocation = GetActorLocation();
	StageProgress = 0.0f;

	// 计算发射初始方向
	FVector InitVelocity = CalculateLaunchVelocity();

	// 更新当前阶段: 发射
	CurrentStage = ENeonMissileStage::Launch;
	// 初始化起飞参数(多播)
	OnStageChanged(CurrentStage, InitVelocity);
}

void ANeonStageMissileBase::LaunchStageTick_Implementation(float DeltaTime)
{
	// 在DS侧累计进度: 时间累计
	StageProgress += DeltaTime / MissileConfig->LaunchDuration;
	StageProgress = FMath::Clamp(StageProgress, 0.0f, 1.0f);

	if (StageProgress >= 0.95f)
	{
		PrevLocation = GetActorLocation();
		StageProgress = 0.0f;

		// 1. 计算XY平面上的目标方向
		FVector CurrLocation = GetActorLocation();
		FVector XYDirectionToTarget = (HomingPoint - CurrLocation).GetSafeNormal2D();

		// 2. 由起飞角度换算Z轴方向
		float UpwardZ = FMath::Sin(FMath::DegreesToRadians(MissileConfig->AscendAngle));

		// 3. 合成目标方向
		FVector TargetDirection = FVector(XYDirectionToTarget.X, XYDirectionToTarget.Y, UpwardZ).GetSafeNormal();
		float Dist = FVector::Dist2D(CurrLocation, HomingPoint);
		FVector EndPoint = CurrLocation + TargetDirection * Dist * 0.4;

		// 仅在权威端设置位置, 以保证位置一致
		if (HasAuthority() && HomingBeacon.Get())
		{
			HomingBeacon->SetActorLocation(EndPoint);
		}

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (bDrawDebug)
		{
			FColor CurrColor = HasAuthority() ? FColor::Orange : FColor::Black;
			DrawDebugLine(
				GetWorld(),
				CurrLocation,          // 线段起点
				EndPoint,			   // 线段终点
				CurrColor,             // 线条颜色
				false,                 // 是否持久显示
				180.0f,                // 持续时间 (秒)
				0,                     // 深度优先级 (0即可)
				20.0f                  // 线条粗细
			);
			DrawDebugSphere(GetWorld(), CurrLocation, 50.0f, 12, FColor::Blue, true, 180.0f, 0, 5.0f);
			DrawDebugSphere(GetWorld(), EndPoint, 50.0f, 12, FColor::Green, true, 180.0f, 0, 5.0f);
		}
#endif

		// 更新当前阶段: 起飞
		CurrentStage = ENeonMissileStage::Ascend;
		// 初始化起飞参数(多播)
		OnStageChanged(CurrentStage);
	}
}

void ANeonStageMissileBase::AscendStageTick_Implementation(float DeltaTime)
{
	// 1. 目标位置	
	FVector TargetPoint = IsValid(HomingBeacon.Get()) ? HomingBeacon->GetActorLocation() : HomingPoint;

	// 2. 进度计算: 巡航飞行总距离 与 剩余距离
	StageProgress = CalcuStageProgess(PrevLocation, TargetPoint, true);

	// 接近最大高度时开始过渡
	if (StageProgress >= 0.9f)
	{
		PrevLocation = GetActorLocation();
		StageProgress = 0.0f;

		// 1. 计算水平方向指向目标
		FVector TargetDirection = (HomingPoint - PrevLocation).GetSafeNormal();
		FVector TargetCruiseDirection = FVector(TargetDirection.X, TargetDirection.Y, 0.0f).GetSafeNormal();
		// 2. 构造路点
		TargetPoint = FMath::Lerp(PrevLocation, FVector(HomingPoint.X, HomingPoint.Y, PrevLocation.Z), MissileConfig->CruiseRatio);
		// 3. 移动信标点至路点位置
		if (HasAuthority() && IsValid(HomingBeacon.Get()))
		{
			// 仅在DS设置信标位置
			HomingBeacon->SetActorLocation(TargetPoint);
		}

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (bDrawDebug)
		{
			FColor CurrColor = HasAuthority() ? FColor::Red : FColor::Black;
			DrawDebugSphere(GetWorld(), PrevLocation, 50.0f, 12, CurrColor, true, 180.0f, 0, 5.0f);
			DrawDebugSphere(GetWorld(), TargetPoint, 50.0f, 12, CurrColor, true, 180.0f, 0, 5.0f);
		}
#endif

		// 更新当前阶段
		CurrentStage = ENeonMissileStage::Cruise;
		// 初始化起飞参数(多播)
		OnStageChanged(CurrentStage, PrevLocation);
	}
}

void ANeonStageMissileBase::CruiseStageTick_Implementation(float DeltaTime)
{
	// 1. 目标位置	
	FVector TargetPoint = IsValid(HomingBeacon.Get()) ? HomingBeacon->GetActorLocation() : HomingPoint;

	// 2. 进度计算: 巡航飞行总距离 与 剩余距离
	StageProgress = CalcuStageProgess(PrevLocation, TargetPoint, true);

	// 3. 接近目标时进入过渡阶段
	if (StageProgress >= 0.9f)
	{
		PrevLocation = GetActorLocation();
		StageProgress = 0.0f;

		// 1. 构造转向点
		FVector ToDiveNode = FVector(HomingPoint.X, HomingPoint.Y, PrevLocation.Z * MissileConfig->ToDiveRatio);
		FVector CurrTarget = ToDiveNode;
		// 生成贝塞尔转向路径关键点
		NavigationPathPoints = GenerateNavPathPoint(PrevLocation, ToDiveNode);
		if (!NavigationPathPoints.IsEmpty())
		{
			CurrTarget = NavigationPathPoints[1];
			CurrentPointIndex = 2;
			PathStartLocation = GetActorLocation();
		}
		else
		{
			CurrentPointIndex = -1;
		}

		// 2. 移动信标点至P0位置
		if (IsValid(HomingBeacon.Get()))
		{
			HomingBeacon->SetActorLocation(CurrTarget);
		}

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (bDrawDebug)
		{
			FColor CurrColor = HasAuthority() ? FColor::Yellow : FColor::Black;
			DrawDebugSphere(GetWorld(), CurrTarget + FVector(5.0f, 5.0f, 5.0f), 50.0f, 24, CurrColor, true, 180.0f, 0, 5.0f);

			for (int32 i = 0; i < NavigationPathPoints.Num(); ++i)
			{
				FVector& CurrPoint = NavigationPathPoints[i];
				// 在每个点的位置绘制一个调试球体
				DrawDebugSphere(GetWorld(), CurrPoint, 50.0f, 12, CurrColor, true, 180.0f, 0, 5.0f);
				if (i > 0)
				{
					const FVector& PreviousPoint = NavigationPathPoints[i - 1];

					// 使用DrawDebugLine绘制线段
					DrawDebugLine(
						GetWorld(),
						PreviousPoint,          // 线段起点
						CurrPoint,				// 线段终点
						CurrColor,              // 线条颜色
						false,                  // 是否持久显示
						60.0f,                  // 持续时间 (秒)
						0,                      // 深度优先级 (0即可)
						2.0f                    // 线条粗细
					);
				}
			}
		}
#endif
		
		// 更新当前阶段
		CurrentStage = ENeonMissileStage::ToDive;
		// 设置过渡阶段目标(多播)
		OnStageChanged(CurrentStage, PrevLocation);
	}
}

void ANeonStageMissileBase::ToDiveStageTick_Implementation(float DeltaTime)
{
	FVector ToDiveNode = FVector(HomingPoint.X, HomingPoint.Y, PrevLocation.Z * MissileConfig->ToDiveRatio);
	StageProgress = CalcuStageProgess(PrevLocation, ToDiveNode, true);

	// 更新当前导航路点
	FVector PrevPoint;
	FVector NextPoint;
	if (IsValid(HomingBeacon.Get()) && GetNextNavPoint(NextPoint))
	{
		if (!GetPrevPoint(PrevPoint) || PrevPoint!=NextPoint)
		{
			HomingBeacon.Get()->SetActorLocation(NextPoint);
		}
	}

	// 计算当前切线方向
	FVector TangentDirection = ProjectileMovement->Velocity.GetSafeNormal();

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (bDrawDebug)
	{
		DrawDebugInfo(TangentDirection); // 绘制当前位置与朝向
	}
#endif

	if (StageProgress >= 0.9f)
	{
		StageProgress = 0.0f;
		PrevLocation = GetActorLocation();

		// 移动信标点至落点位置
		if (IsValid(HomingBeacon.Get()))
		{
			HomingBeacon->SetActorLocation(HomingPoint);
		}

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (bDrawDebug)
		{
			FColor CurrColor = HasAuthority() ? FColor::Yellow : FColor::Black;
			DrawDebugSphere(GetWorld(), HomingPoint, 50.0f, 12, CurrColor, true, 10.0f, 0, 5.0f);
		}
#endif
	
		// 更新当前阶段
		CurrentStage = ENeonMissileStage::Descend;
		// 设置过渡阶段目标(多播)
		OnStageChanged(CurrentStage);
	}
}

void ANeonStageMissileBase::DescendStageTick_Implementation(float DeltaTime)
{
	// 计算进度
	StageProgress = CalcuStageProgess(PrevLocation, HomingPoint, false, 20.0f);

	// bug:只有服务器限制了速度, 客户端并没有限制, 先注释掉
	// 通过限制最大速度实现缓降
	// ProjectileMovement->MaxSpeed = MissileConfig->DescendSpeed * GetRatioFromCurve(MissileConfig->DescendSpeedCurve, StageProgress);

	// 计算当前与目标的距离
	float Distance = FVector::Dist(GetActorLocation(), HomingPoint);
	if (Distance <= MissileConfig->DistanceToTarget)
	{
		StageProgress = 0.0f;
		PrevLocation = GetActorLocation();

		// 更新当前阶段
		CurrentStage = ENeonMissileStage::ToComplete;
		// 设置过渡阶段目标(多播)
		OnStageChanged(CurrentStage);
	}
}

void ANeonStageMissileBase::ToCompleteStageTick_Implementation(float DeltaTime)
{
	// 计算进度
	StageProgress = CalcuStageProgess(PrevLocation, HomingPoint, false, 20.0f);

	// 更新到下一个阶段
	if (StageProgress >= 0.9f)
	{
		StageProgress = 0.0f;

		// 更新当前阶段
		CurrentStage = ENeonMissileStage::Complete;
		// 设置过渡阶段目标(多播)
		OnStageChanged(CurrentStage);
	}
}

void ANeonStageMissileBase::CompleteStageTick_Implementation(float DeltaTime)
{
	// 销毁信标
	if (HomingBeacon.Get())
	{
		HomingBeacon->SetLifeSpan(0.1f);
		HomingBeacon = nullptr;
	}
}

void ANeonStageMissileBase::RecycleStageTick_Implementation(float DeltaTime)
{
	// 计算进度
	StageProgress = CalcuStageProgess(PrevLocation, HomingPoint, false, 20.0f);
}

void ANeonStageMissileBase::InitReadyStage_Implementation(FVector InHomingPoint,bool bLastOne)
{
	HomingPoint = InHomingPoint;
	bIsLastOne = bLastOne;

	// 广播准备发射事件: 地狱火车厢导弹Mesh/电塔导弹需要提前隐藏
	if (HasAuthority())
	{
		SendMissileMessage(ENeonMissileStage::Ready);
	}
}

void ANeonStageMissileBase::OnStageChanged_Implementation(ENeonMissileStage MissileStage, FVector PrevPosition)
{
	OnStageMissileStateChange.Broadcast(this,MissileStage);
	switch (MissileStage)
	{
	case ENeonMissileStage::Launch:
		SetLaunchStage(PrevPosition);
		break;
	case ENeonMissileStage::Ascend:
		SetAscendStage();
		break;
	case ENeonMissileStage::Cruise:
		SetCruiseStage(PrevPosition);
		break;
	case ENeonMissileStage::ToDive:
		SetDiveStage(PrevPosition);
		break;
	case ENeonMissileStage::Descend:
		SetDescendStage();
		break;
	case ENeonMissileStage::ToComplete:
		SetToCompleteStage();
		break;
	case ENeonMissileStage::Complete:
		SetCompleteStage();
		break;
	case ENeonMissileStage::Recycle:
		SetRecycleStage();
		break;
	}
}

void ANeonStageMissileBase::SetLaunchStage_Implementation(FVector InitVelocity)
{
	// 不同的导弹发射速度/方向会有区别, 需要单独计算
	ProjectileMovement->Velocity = InitVelocity;
	ProjectileMovement->InitialSpeed = MissileConfig->LaunchdSpeed * 0.5f;
	ProjectileMovement->MaxSpeed = MissileConfig->LaunchdSpeed * 2.0f;
	ProjectileMovement->Activate(true);

	// 主控客户端用于设置相机跟随, 权威端用于设置导弹Mesh重新显示
	if (HasAuthority() || (GetInstigator()&&GetInstigator()->IsLocallyControlled()))
	{
		SendMissileMessage(ENeonMissileStage::Launch);
	}

	// 脚本钩子
	ScriptSetLaunchStage();
}

void ANeonStageMissileBase::SetAscendStage_Implementation()
{
	// 设置抛体组件参数
	ProjectileMovement->HomingAccelerationMagnitude = MissileConfig->AscendeHomingMagnitude;
	ProjectileMovement->InitialSpeed = MissileConfig->AscendSpeed * 0.5f;
	ProjectileMovement->MaxSpeed = MissileConfig->AscendSpeed * 2.0f;

	ProjectileMovement->bIsHomingProjectile = true;
	ProjectileMovement->HomingTargetComponent = HomingBeacon.Get() ? HomingBeacon.Get()->GetRootComponent() : nullptr;

	// 脚本钩子
	ScriptSetAscendStage();
}

void ANeonStageMissileBase::SetCruiseStage_Implementation(FVector InPreLocation)
{	
	// 4. 设置抛体组件参数
	ProjectileMovement->HomingAccelerationMagnitude = MissileConfig->CruiseHomingMagnitude;
	ProjectileMovement->InitialSpeed = MissileConfig->CruiseSpeed * 0.5f;
	ProjectileMovement->MaxSpeed = MissileConfig->CruiseSpeed * 2.0f;

	// 5. 脚本钩子
	ScriptSetCruiseStage();
}

void ANeonStageMissileBase::SetDiveStage_Implementation(FVector InPreLocation)
{
	// 3. 更新抛体组件参数
	ProjectileMovement->HomingAccelerationMagnitude = MissileConfig->ToDiveHomingMagnitude;
	ProjectileMovement->InitialSpeed = MissileConfig->ToDiveSpeed * 0.5f;
	ProjectileMovement->MaxSpeed = MissileConfig->ToDiveSpeed;

	// 4. 脚本钩子
	ScriptSetDiveStage(InPreLocation);
}

void ANeonStageMissileBase::SetDescendStage_Implementation()
{
	// 2. 更新抛体组件参数
	ProjectileMovement->HomingAccelerationMagnitude = MissileConfig->DescendHomingMagnitude;
	ProjectileMovement->InitialSpeed = MissileConfig->DescendSpeed * 0.5f;
	ProjectileMovement->MaxSpeed = MissileConfig->DescendSpeed;

	// 3. 脚本钩子
	ScriptSetDescendStage();
}

void ANeonStageMissileBase::SetToCompleteStage_Implementation()
{
	// 更新抛体组件参数
	ProjectileMovement->HomingAccelerationMagnitude = MissileConfig->ToCompleteHomingMagnitude;
	ProjectileMovement->MaxSpeed = MissileConfig->ToCompletedSpeed;
	
	if (HasAuthority() || (GetInstigator() && GetInstigator()->IsLocallyControlled()) || bIsInstigatorLocalControlled)
	{
		// 广播预落地事件, 销毁跟随镜头(主控客户端消费)
		SendMissileMessage(ENeonMissileStage::ToComplete);
	}

	// 脚本钩子
	ScriptSetToCompleteStage();
}

void ANeonStageMissileBase::SetCompleteStage_Implementation()
{
	StopMissileEngine();

	// 手动修正导弹位置
	SetActorLocation(HomingPoint);
	SetActorRotation(FRotator::ZeroRotator);

	if (HasAuthority() || (GetInstigator() && GetInstigator()->IsLocallyControlled()) || bIsInstigatorLocalControlled)
	{
		// 广播落地事件, 销毁跟随镜头(主控客户端消费)
		SendMissileMessage(ENeonMissileStage::Complete);
	}
	LaunchComplete();
	ScriptSetCompleteStage();

	// 停止Tick
	SetActorTickEnabled(false);
}

void ANeonStageMissileBase::StartRecycleMissile()
{
	OnStageChanged(ENeonMissileStage::Recycle);
}

void ANeonStageMissileBase::SetRecycleStage_Implementation()
{
	SetActorTickEnabled(true);

	// 设置抛体组件参数
	if (ProjectileMovement)
	{
		ProjectileMovement->bIsHomingProjectile = false;
		ProjectileMovement->HomingTargetComponent.Reset();
		ProjectileMovement->InitialSpeed = 100.0f;
		ProjectileMovement->MaxSpeed = MissileConfig->RecycleMaxSpeed;
		ProjectileMovement->ProjectileGravityScale = -(MissileConfig->RecycleAcceleration);
		ProjectileMovement->HomingAccelerationMagnitude = 0.0f;
		ProjectileMovement->Velocity = FVector(0.0f, 0.0f, 100.0f);
	}

	// 设置业务参数
	StageProgress  = 0.0f;
	CurrentStage = ENeonMissileStage::Recycle;
	PrevLocation = HomingPoint;
	HomingPoint = FVector(PrevLocation.X, PrevLocation.Y, MissileConfig->RecycleHeight);

	ScriptSetRecycleStage();
}

void ANeonStageMissileBase::StopMissileEngine()
{
	if (ProjectileMovement)
	{
		ProjectileMovement->bIsHomingProjectile = false;
		ProjectileMovement->HomingTargetComponent.Reset();
		ProjectileMovement->InitialSpeed = 0.0f;
		ProjectileMovement->MaxSpeed = 0.0f;
		ProjectileMovement->HomingAccelerationMagnitude = 0.0f;
		ProjectileMovement->Velocity = FVector::ZeroVector;
	}
}

void ANeonStageMissileBase::OnMissileRecycle()
{
	// 停止该导弹所有音效
	UAkGameplayStatics::StopActor(this);

	SetActorTickEnabled(false);
	SetLifeSpan(0.5);
}

float ANeonStageMissileBase::GetRatioFromCurve(const FRuntimeFloatCurve& InCurve, float InProgress) const
{
	float SpeedRatio = 1.0f;
	if (InCurve.GetRichCurveConst()->Keys.Num() > 0)
	{
		SpeedRatio = InCurve.GetRichCurveConst()->Eval(InProgress);
	}
	return SpeedRatio;
}

float ANeonStageMissileBase::GetCurrentStageProgress() const
{   
#if WITH_EDITOR
	if(bDrawDebug)
	{
		FString StageName = TEXT("Unknown");
		if (UEnum* Enum = StaticEnum<ENeonMissileStage>())
		{
			StageName = Enum->GetNameStringByValue(static_cast<uint32>(CurrentStage));
		}
		UE_LOG(LogNeonSkill, Log, TEXT("Current Stage: %s, StageProgress: %f"), *StageName, StageProgress);

		// 在屏幕上显示调试信息
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 0.0f, FColor::Yellow, FString::Printf(TEXT("Current Stage: %s, StageProgress: %.2f"), *StageName, StageProgress));
		}
	}
#endif

    return StageProgress;
}

float ANeonStageMissileBase::GetSkeleMeshScale() const
{
	if (IsValid(SkeleMeshComponent))
	{
		return SkeleMeshComponent->GetComponentScale().X;
	}

	return 1.0f;
}

void ANeonStageMissileBase::SendMissileMessage(ENeonMissileStage InMissileStage)
{
	FMissileLaunchEvent EventData(this, MissileConfig->MissileType, InMissileStage);
	EventData.MissileIndex = LaunchIndex;
	EventData.PlayerUID = PlayerUID;
	EventData.SpawnLocation = PrevLocation;
	EventData.HomingLocation = HomingPoint;
	EventData.bIsLastOne = bIsLastOne;

	if (ANeonTrainBase* Train= Cast<ANeonTrainBase>(GetOwner()))
	{
		EventData.CarriageInstance = Cast<AActor>(Train->GetTrainCarriageInst(PlayerUID));
	}
	if (ANeonTrainBase* CurrentTrainBase= Cast<ANeonTrainBase>(TrainBase))
	{
		EventData.CarriageInstance = Cast<AActor>(CurrentTrainBase->GetTrainCarriageInst(PlayerUID));
	}
	
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.BroadcastMessage(MissileConfig->LaunchEventTag, EventData);

	FString StageName = TEXT("Unknown");
	if (UEnum* Enum = StaticEnum<ENeonMissileStage>())
	{
		StageName = Enum->GetNameStringByValue(static_cast<uint32>(CurrentStage));
	}
	UE_LOG(LogNeonSkill, Log, TEXT("SendMissileMessage: Current Stage: %s, MissileIndex: %d, PlayerIndex: %d"), *StageName, LaunchIndex, EventData.PlayerUID);
}

bool ANeonStageMissileBase::IsPassedTarget(const FVector& Source, const FVector& Target, const FVector& CurrentPos)
{
	FVector ToTarget = (Target-Source).GetSafeNormal();
	FVector ToCurrent = (Target-CurrentPos).GetSafeNormal();
	// 向量同向, 点乘大于0
	return FVector::DotProduct(ToTarget, ToCurrent) < 0;
}

FVector ANeonStageMissileBase::CalculateLaunchVelocity_Implementation()
{
	FVector LaunchVelocity = FVector::ZeroVector;
	FVector LaunchDirection = FVector::ZeroVector;

	if (MissileConfig->MissileType == EEmitPayload::HellFire)
	{
		// 1. 获取当前Actor【已经正确设置好】的旋转
		const FRotator CurrentRotation = GetActorRotation();

		// 2. 获取Actor的逻辑前方
		LaunchDirection = CurrentRotation.Vector();
	}

	if (MissileConfig->MissileType == EEmitPayload::ElecTower)
	{
		// 1. 获取当前Actor【已经正确设置好】的旋转
		const FRotator CurrentRotation = GetActorRotation();

		// 2. 方向修正
		LaunchDirection = CurrentRotation.Vector().GetSafeNormal();
	}

	// 3. 发射速度
	LaunchVelocity = LaunchDirection * MissileConfig->LaunchdSpeed;

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (bDrawDebug)
	{
		FColor CurrColor = HasAuthority() ? FColor::Yellow : FColor::Black;
		FVector CurrLoca = GetActorLocation();
		DrawDebugLine(GetWorld(), CurrLoca, CurrLoca+LaunchDirection*10000.0f, CurrColor, true, 200.0f, 0, 10.0f);
	}
#endif

	return LaunchVelocity;
}

float ANeonStageMissileBase::CalcuStageProgess(FVector SourcePoint, FVector TargetPoint, bool bOnlyXY, float DistThre)
{
	// 计算总距离和当前距离
	float TotalDist = bOnlyXY ? FVector::DistXY(SourcePoint, TargetPoint) : FVector::Dist(SourcePoint, TargetPoint);
	float ToTargetDist = bOnlyXY ? FVector::DistXY(GetActorLocation(), TargetPoint) : FVector::Dist(GetActorLocation(), TargetPoint);

	// 1. 足够接近时直接返回1.0
	if (TotalDist<=KINDA_SMALL_NUMBER || ToTargetDist<=DistThre)
	{
		return 1.0f;
	}

	// 飞越目标是返回1.0
	if(IsPassedTarget(SourcePoint, TargetPoint, GetActorLocation()))
	{
		return 1.0f;
	}

	// 2. 计算投影进度（避免飞过）
	FVector SourceToTarget = TargetPoint - SourcePoint;
	FVector SourceToCurrent = GetActorLocation() - SourcePoint;
	float ProjectionLength = FVector::DotProduct(SourceToCurrent, SourceToTarget) / SourceToTarget.Size();

	// 3. 返回标准化进度 [0,1]
	return FMath::Clamp(ProjectionLength/TotalDist, 0.0f, 1.0f);
}

void ANeonStageMissileBase::DrawDebugInfo(FVector Direction)
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (bDrawDebug)
	{
		FColor CurrColor = HasAuthority() ? FColor::Yellow : FColor::Black;
		DrawDebugSphere(GetWorld(), GetActorLocation(), 50.0f, 12, CurrColor, false, 20.0f, 0, 1.0f);
		DrawDebugLine(GetWorld(), GetActorLocation(), GetActorLocation()+Direction*200.0f, CurrColor, false, 20.0f, 0, 1.0f);
	}
#endif
}

void ANeonStageMissileBase::SetTrainBaseActor(AActor* InTrainBase)
{
	TrainBase = InTrainBase;
}

void ANeonStageMissileBase::SetSkeleMeshFaceToVelocity(EAxis::Type Axis)
{
	FRotator MeshRotation = FRotator::ZeroRotator;
	FVector LookAtDirection = -(ProjectileMovement->Velocity.GetSafeNormal());
	
	// 根据方向选择
	switch (Axis)
	{
	case EAxis::X:
		{
			// +X轴对准速度的反方向
			MeshRotation = FRotationMatrix::MakeFromXZ(LookAtDirection, FVector::UpVector).Rotator();
			break;
		}
	case EAxis::Z:
		{
			// +Z轴对准速度的反方向
			FVector CrossProd = FVector::CrossProduct(FVector::ZAxisVector, LookAtDirection).GetSafeNormal();
			MeshRotation = FRotationMatrix::MakeFromXZ(CrossProd, LookAtDirection).Rotator();
			break;
		}
	case EAxis::Y:
		{
			// +Y轴对准速度的方向
			FVector CrossProd = FVector::CrossProduct(FVector::YAxisVector, -LookAtDirection).GetSafeNormal();
			MeshRotation = FRotationMatrix::MakeFromYZ(-LookAtDirection, CrossProd).Rotator();
			break;
		}
	default:
		break;
	}

	if (SkeleMeshComponent)
	{
		// 限制Z轴翻滚
		if (MeshRotation.Yaw<=-120.0f)
		{
			MeshRotation.Yaw += 180.0f;
		}
		else if (MeshRotation.Yaw >= 120.0f)
		{
			MeshRotation.Yaw -= 180.0f;
		}

		SkeleMeshComponent->SetWorldRotation(MeshRotation);
		SetActorRotation(MeshRotation);
	}

	// 打印调试信息
	if (bIsLastOne)
	{
		FString StageName = TEXT("Unknown");
		if (UEnum* Enum = StaticEnum<ENeonMissileStage>())
		{
			StageName = Enum->GetNameStringByValue(static_cast<uint32>(CurrentStage));
		}
		//UE_LOG(LogNeonSkill, Log, TEXT("ANeonStageMissileBase::Tick, StageName:%s, MeshRotation: %s"), *StageName, *MeshRotation.ToString());
	}
}

void ANeonStageMissileBase::RefreshMeshFaceToVelocity(float DeltaTime)
{
	if (!SkeleMeshComponent || !ProjectileMovement || ProjectileMovement->Velocity.IsNearlyZero())
	{
		return;
	}

	// 导弹的 +Z 轴对准飞行的方向。
	const FVector TargetUpDirection = -(ProjectileMovement->Velocity.GetSafeNormal());

	// X轴作为稳定参考
	const FVector ReferenceAxis = FVector::ForwardVector;

	// 首先检查目标Up方向是否与我们的参考轴平行
	FRotator TargetRotation = FRotator::ZeroRotator;
	if (FMath::Abs(FVector::DotProduct(TargetUpDirection, ReferenceAxis)) > 0.999f)
	{
		// 临界情况: 目标方向与参考轴平行
		const FVector FallbackReferenceAxis = FVector::UpVector; 

		// 用备用参考轴计算Right向量
		const FVector NewRight = FVector::CrossProduct(TargetUpDirection, FallbackReferenceAxis).GetSafeNormal();
		const FVector NewForward = FVector::CrossProduct(NewRight, TargetUpDirection);

		TargetRotation = FRotationMatrix::MakeFromXY(NewForward, NewRight).Rotator();
	}
	else
	{
		// 常规情况:目标Up向量与我们的参考轴不平行，可以安全地进行计算。
		// 1. 计算Right向量(+Y): 通过目标Up和参考轴的叉乘，可以得到一个与两者都垂直的Right向量
		const FVector NewRight = FVector::CrossProduct(TargetUpDirection, ReferenceAxis).GetSafeNormal();

		// 2. 计算Forward向量(+X): 有了新的Up和Right，我们可以通过叉乘计算出与它们都垂直的Forward向量
		const FVector NewForward = FVector::CrossProduct(NewRight, TargetUpDirection);

		// 3. 从新的Forward和Right轴构建旋转矩阵, MakeFromXY是最直接的方式，因为它直接使用了我们计算出的X和Y轴
		TargetRotation = FRotationMatrix::MakeFromXY(NewForward, NewRight).Rotator();
	}

	// --- 步骤 3: 获取当前旋转，并进行平滑插值 ---
	const FRotator CurrentRotation = SkeleMeshComponent->GetComponentRotation();
	// 可调的转向速度
	const float TurnSpeed = 10.0f; 
	const FRotator NewRotation = FMath::RInterpTo(CurrentRotation, TargetRotation, DeltaTime, TurnSpeed);

	// --- 步骤 4: 应用新的旋转 ---
	SkeleMeshComponent->SetWorldRotation(NewRotation);
	SetActorRotation(NewRotation);

	// 打印调试信息
	if (bIsLastOne)
	{
		FString StageName = TEXT("Unknown");
		if (UEnum* Enum = StaticEnum<ENeonMissileStage>())
		{
			StageName = Enum->GetNameStringByValue(static_cast<uint32>(CurrentStage));
		}
		//UE_LOG(LogNeonSkill, Log, TEXT("ANeonStageMissileBase::Tick, StageName:%s, MeshRotation: %s"), *StageName, *NewRotation.ToString());
	}
}

FRotator ANeonStageMissileBase::GetVelocityDirection(EAxis::Type Axis)
{
	FRotator MeshRotation = FRotator::ZeroRotator;
	FVector LookAtDirection = -(ProjectileMovement->Velocity.GetSafeNormal());

	// 根据方向选择
	switch (Axis)
	{
	case EAxis::X:
	{
		// +X轴对准速度的反方向
		MeshRotation = FRotationMatrix::MakeFromXZ(LookAtDirection, FVector::UpVector).Rotator();
		break;
	}
	case EAxis::Z:
	{
		// +Z轴对准速度的反方向
		FVector CrossProd = FVector::CrossProduct(FVector::ZAxisVector, LookAtDirection).GetSafeNormal();
		MeshRotation = FRotationMatrix::MakeFromXZ(CrossProd, LookAtDirection).Rotator();
		break;
	}
	case EAxis::Y:
	default:
		break;
	}

	return MeshRotation;
}

#pragma region 转向优化
TArray<FVector> ANeonStageMissileBase::GenerateNavPathPoint(const FVector& PrevPoint, const FVector& ToDivePoint, float HoriStretchRatio, float VertStretchRatio, int32 NumPoints)
{
	TArray<FVector> NavPoints;

	// 贝塞尔曲线控制点
	const FVector P0 = PrevPoint;
	const FVector P3 = ToDivePoint;
	float TotalDist = FVector::Dist(P0, P3);
	FVector P1 = P0 + (P3 - P0).GetSafeNormal() * HoriStretchRatio * TotalDist;
	P1.Z = P0.Z;
	FVector P2 = P3 + FVector(0, 0, VertStretchRatio * TotalDist);

	// 循环生成路径点
	for (int32 i = 0; i < NumPoints; ++i)
	{
		// 计算当前点在曲线上的插值进度 [0.0, 1.0]
		const float Alpha = (NumPoints == 1) ? 1.0f : static_cast<float>(i) / static_cast<float>(NumPoints - 1);
		// 贝塞尔曲线
		FVector TargetPoint = NeonStageMissileBase::CubicBezier(P0, P1, P2, P3, Alpha);
		NavPoints.Add(TargetPoint);
	}

	return NavPoints;
}

bool ANeonStageMissileBase::GetPrevPoint(FVector& OutPoint) const
{
	const int32 PreviousIndex = CurrentPointIndex - 1;
	if (NavigationPathPoints.IsValidIndex(PreviousIndex))
	{
		OutPoint = NavigationPathPoints[PreviousIndex];
		return true;
	}

	return false;
}

bool ANeonStageMissileBase::GetNextNavPoint(FVector& OutPoint)
{
	// 1. 检查路径是否有效且未完成
	if (!NavigationPathPoints.IsValidIndex(CurrentPointIndex))
	{
		return false;
	}

	// 2. 循环检查，处理一帧内可能越过多个点的情况
	while (NavigationPathPoints.IsValidIndex(CurrentPointIndex))
	{
		const FVector CurrentTargetPos = NavigationPathPoints[CurrentPointIndex];
		const FVector CurrLocation = GetActorLocation();

		// 3. 获取当前导航线段的起点
		FVector PrevPoint;
		const FVector SegmentStartPos = GetPrevPoint(PrevPoint) ? PrevPoint : PathStartLocation;

		// 4. 定义当前导航线段的向量
		const FVector SegmentVector = CurrentTargetPos-SegmentStartPos;

		// 5. 将导弹相对于线段起点的位置向量, 投影到线段向量上
		const FVector MyPosRelativeToStart = CurrLocation - SegmentStartPos;

		// 使用点积来判断。点积结果的含义:
		// - 如果 > SegmentVector.SizeSquared()，说明导弹已经在线段终点的“前方”
		// - 如果在 0 和 SizeSquared() 之间，说明投影点在线段上
		// - 如果 < 0，说明导弹在线段起点的“后方”
		const float DotProduct = FVector::DotProduct(MyPosRelativeToStart, SegmentVector);

		if (DotProduct >= SegmentVector.SizeSquared())
		{
			// 越过当前导航点
			CurrentPointIndex++;
			continue;
		}
		else
		{
			break;
		}
	}

	if (NavigationPathPoints.IsValidIndex(CurrentPointIndex))
	{
		OutPoint = NavigationPathPoints[CurrentPointIndex];
		return true;
	}
	else
	{
		return false;
	}
}

FVector ANeonStageMissileBase::FindPathFollowingTarget()
{
	if (!NavigationPathPoints.IsValidIndex(CurrentPointIndex) || NavigationPathPoints.Num() < 2)
	{
		return NavigationPathPoints.IsValidIndex(CurrentPointIndex) ? NavigationPathPoints[CurrentPointIndex] : GetActorLocation();
	}

	// 1、找到导弹在当前导航线段上的投影
	FVector PrevPoint;
	const FVector SegmentStartPos = GetPrevPoint(PrevPoint) ? PrevPoint : PathStartLocation;
	const FVector CurrentTargetPos = NavigationPathPoints[CurrentPointIndex];

	// 使用Kismet库的函数可以轻松找到投影点，并会将其限制在线段内
	const FVector CurrLocation = GetActorLocation();
	const FVector ProjectionPoint = FMath::ClosestPointOnSegment(CurrLocation, SegmentStartPos, CurrentTargetPos);

	// 2、从投影点出发，沿着路径向前寻找"未来目标点"
	float RemainingLookAhead = MissileConfig->LookAheadDistance;
	FVector FutureTarget = ProjectionPoint;
	int32 FutureTargetIndex = CurrentPointIndex;

	// 从投影点到当前线段终点的距离
	float DistToSegmentEnd = FVector::Dist(ProjectionPoint, CurrentTargetPos);
	if (RemainingLookAhead <= DistToSegmentEnd)
	{
		// 若 前瞻距离 不足以到达当前线段终点, 那么“未来目标点”就在当前线段上
		FVector Dir = (CurrentTargetPos-SegmentStartPos).GetSafeNormal();
		FutureTarget = ProjectionPoint + Dir*RemainingLookAhead;
	}
	else
	{
		// 若 前瞻距离 超过当前线段的剩余部分, 我们需要跳到下一条或下几条线段上
		RemainingLookAhead -= DistToSegmentEnd;
		FutureTargetIndex++;
		while (NavigationPathPoints.IsValidIndex(FutureTargetIndex))
		{
			const FVector NextSegmentStart = NavigationPathPoints[FutureTargetIndex - 1];
			const FVector NextSegmentEnd = NavigationPathPoints[FutureTargetIndex];
			const float NextSegmentLength = FVector::Dist(NextSegmentStart, NextSegmentEnd);

			if (RemainingLookAhead <= NextSegmentLength)
			{
				// 在这条线段上找到最终的未来目标点
				FVector Dir = (NextSegmentEnd - NextSegmentStart).GetSafeNormal();
				FutureTarget = NextSegmentStart + Dir * RemainingLookAhead;
				break; // 找到则跳出循环
			}
			else
			{
				// 前瞻距离仍然足够长，继续跳到下一条线段
				RemainingLookAhead -= NextSegmentLength;
				// 暂时将目标设为线段终点
				FutureTarget = NextSegmentEnd;
				FutureTargetIndex++;
			}
		}
	}

	return FutureTarget;
}
#pragma endregion