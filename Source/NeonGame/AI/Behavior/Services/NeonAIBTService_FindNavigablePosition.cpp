#include "NeonAIBTService_FindNavigablePosition.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "GameFramework/Pawn.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "AI/NeonAILog.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Tools/NeonLogSetting.h"
#include "VisualLogger/VisualLogger.h"

UNeonAIBTService_FindNavigablePosition::UNeonAIBTService_FindNavigablePosition()
{
    bNotifyTick = true;
	//bCreateNodeInstance = true;
	bNotifyBecomeRelevant = true;
    NodeName = TEXT("Find Navigable Position");
    
    // 默认值设置
    MinSearchDistance = 500.f;
    DistanceIncrement = 100.0f;        // 每次搜索的距离增量基础值
    AngleIncrement = 30.0f;
    RandomAngleVariance = 5.0f;
    MaxHeightDifference = 125.0f;
    
    // 搜索策略默认值
    bPrioritizeBackPositions = true;
    InitialSearchAngleOffset = 180.0f; // 默认从正后方开始搜索
    BackSearchAngleRange = 180.0f;     // 默认在后半圈范围内搜索
    MaxBackSearchAttempts = 1;         // 默认在背后搜索6次后扩展到全方位搜索

    // 射线检测默认设置
    bEnableRayTrace = true;
    RayTraceChannel = ECC_WorldStatic;
    bConsiderCharacterHeight = true;
    RayTraceHeightOffset = 80.0f;
    bContinueAfterRayTraceFail = false;

    // 服务节点每秒Tick一次
    Interval = 3.0f;
    RandomDeviation = 0.2f;
    TargetLocationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_FindNavigablePosition, TargetLocationKey));
    
    // Debug设置默认值
    bDebug = false;
    DebugDrawDuration = 1.0f;
}

void UNeonAIBTService_FindNavigablePosition::InitializeFromAsset(UBehaviorTree& Asset)
{
    Super::InitializeFromAsset(Asset);
    
    UBlackboardData* BBAsset = GetBlackboardAsset();
    if (ensure(BBAsset))
    {
        TargetLocationKey.ResolveSelectedKey(*BBAsset);
    }
}

uint16 UNeonAIBTService_FindNavigablePosition::GetInstanceMemorySize() const
{
    return sizeof(FNeonAIBTService_FindNavPosMemory);
}

void UNeonAIBTService_FindNavigablePosition::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    Super::OnBecomeRelevant(OwnerComp, NodeMemory);
    
    // 初始化内存
    FNeonAIBTService_FindNavPosMemory* InstanceMemory = reinterpret_cast<FNeonAIBTService_FindNavPosMemory*>(NodeMemory);
    
    AAIController* AIController = OwnerComp.GetAIOwner();
    if (AIController && AIController->GetPawn())
    {
        // 如果启用了优先搜索背后位置，初始角度使用初始偏移值
        if (bPrioritizeBackPositions)
        {
            // 获取AI朝向，计算初始搜索角度
            APawn* ControlledPawn = AIController->GetPawn();
            float PawnYaw = ControlledPawn->GetActorRotation().Yaw;
            
            // 初始角度设置为AI朝向 + 偏移量(通常为180度，即正后方)
            InstanceMemory->LastTestAngle = FMath::Fmod(PawnYaw + InitialSearchAngleOffset, 360.0f);
        }
        else
        {
            // 如果不启用优先搜索背后，使用随机初始角度
            InstanceMemory->LastTestAngle = FMath::RandRange(0.0f, 360.0f);
        }
    }
    else
    {
        // 回退到随机角度
        InstanceMemory->LastTestAngle = FMath::RandRange(0.0f, 360.0f);
    }
    
    InstanceMemory->TestCount = 0;
    InstanceMemory->LastSearchPoint = FVector::ZeroVector;
    InstanceMemory->bLastSearchSucceeded = false;
}

void UNeonAIBTService_FindNavigablePosition::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
    
    AAIController* AIController = OwnerComp.GetAIOwner();
    if (!AIController || !AIController->GetPawn())
    {
        return;
    }
    
    UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(AIController->GetWorld());
    if (!NavSys)
    {
        return;
    }
    
    APawn* ControlledPawn = AIController->GetPawn();
    FVector PawnLocation = ControlledPawn->GetActorLocation();

    // 检查AI是否已经在导航网格上
    FNavLocation PawnNavLocation;
    bool bIsOnNavMesh = NavSys->ProjectPointToNavigation(PawnLocation, PawnNavLocation, INVALID_NAVEXTENT, &AIController->GetNavAgentPropertiesRef());
    
    // 如果已经在导航网格上，不需要寻找新位置
    if (bIsOnNavMesh)
    {
#if ENABLE_VISUAL_LOG
        if (bDebug)
        {
            const UObject* LogOwner = OwnerComp.GetOwner();
            UE_VLOG_LOCATION(LogOwner, LogNeonAI, VeryVerbose, PawnLocation, 30.0f, FColor::Green, TEXT("OnNavMesh"));
            UE_VLOG(LogOwner, LogNeonAI, VeryVerbose, TEXT("OnNavMesh Location=%s"), *PawnLocation.ToCompactString());
        }
#endif
        return;
    }
    
#if ENABLE_VISUAL_LOG
    if (bDebug)
    {
        const UObject* LogOwner = OwnerComp.GetOwner();
        UE_VLOG_LOCATION(LogOwner, LogNeonAI, VeryVerbose, PawnLocation, 30.0f, FColor::Red, TEXT("OffNavMesh"));
        UE_VLOG(LogOwner, LogNeonAI, VeryVerbose, TEXT("OffNavMesh Location=%s"), *PawnLocation.ToCompactString());
    }
#endif
    
    // 获取内存数据
    FNeonAIBTService_FindNavPosMemory* InstanceMemory = reinterpret_cast<FNeonAIBTService_FindNavPosMemory*>(NodeMemory);
    
    // 增加尝试计数
    InstanceMemory->TestCount++;
    
    // 计算搜索角度
    float SearchAngle = CalculateSearchAngle(ControlledPawn, InstanceMemory);
    
    // 根据尝试次数动态调整搜索距离
    float MaxSpeed = 375.f;
    if (UCharacterMovementComponent* MovementComp = Cast<UCharacterMovementComponent>(ControlledPawn->GetMovementComponent()))
    {
        MaxSpeed = MovementComp->GetMaxSpeed();
    }
    float NextTickTime = GetNextNeededDeltaTime(OwnerComp, NodeMemory);
    float CurrentSearchDistance = FMath::Clamp(InstanceMemory->TestCount * DistanceIncrement, MinSearchDistance, MaxSpeed * NextTickTime);
    
#if ENABLE_VISUAL_LOG
    if (bDebug)
    {
        UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose,
            TEXT("SearchParams Angle=%.2f Dist=%.2f Attempts=%d PrioritizeBack=%s"),
            SearchAngle, CurrentSearchDistance, InstanceMemory->TestCount,
            bPrioritizeBackPositions && InstanceMemory->TestCount <= MaxBackSearchAttempts ? TEXT("Yes") : TEXT("No"));
    }
#endif
    
    // 尝试找到一个可导航位置
    FVector TargetLocation;
    if (TryFindNavigablePoint(OwnerComp, PawnLocation, SearchAngle, CurrentSearchDistance, TargetLocation))
    {
        // 保存搜索结果
        InstanceMemory->LastSearchPoint = TargetLocation;
        InstanceMemory->bLastSearchSucceeded = true;
        
        // 将找到的位置写入黑板
        UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
        if (BlackboardComp && TargetLocationKey.IsSet())
        {
            BlackboardComp->SetValue<UBlackboardKeyType_Vector>(TargetLocationKey.GetSelectedKeyID(), TargetLocation);
            
#if ENABLE_VISUAL_LOG
            if (bDebug)
            {
                UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, TEXT("FoundNavLocation %s"), *TargetLocation.ToCompactString());
            }
#endif
        }
    }
    else
    {
        InstanceMemory->bLastSearchSucceeded = false;

#if ENABLE_VISUAL_LOG
        if (bDebug)
        {
            UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, TEXT("FindNavLocation Failed"));
        }
#endif
    }
    
    // 如果达到背后搜索的最大次数但仍未找到，或者尝试次数过多，重置搜索
    if (InstanceMemory->TestCount > MaxBackSearchAttempts + 12)
    {
#if ENABLE_VISUAL_LOG
        if (bDebug)
        {
            UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, TEXT("ResetSearch Attempts=%d"), InstanceMemory->TestCount);
        }
#endif
        
        // 重置搜索状态
        InstanceMemory->TestCount = 0;
        
        if (bPrioritizeBackPositions)
        {
            // 重新从AI背后开始搜索
            float PawnYaw = ControlledPawn->GetActorRotation().Yaw;
            InstanceMemory->LastTestAngle = FMath::Fmod(PawnYaw + InitialSearchAngleOffset, 360.0f);
        }
        else
        {
            // 重新从随机角度开始
            InstanceMemory->LastTestAngle = FMath::RandRange(0.0f, 360.0f);
        }
    }
}

float UNeonAIBTService_FindNavigablePosition::CalculateSearchAngle(const APawn* ControlledPawn, FNeonAIBTService_FindNavPosMemory* InstanceMemory) const
{
    if (!ControlledPawn || !bPrioritizeBackPositions || InstanceMemory->TestCount > MaxBackSearchAttempts)
    {
        // 如果不优先搜索背后或者已经超过了背后搜索的最大尝试次数
        // 使用常规的角度递增策略
        float AngleOffset = AngleIncrement + FMath::RandRange(-RandomAngleVariance, RandomAngleVariance);
        InstanceMemory->LastTestAngle = FMath::Fmod(InstanceMemory->LastTestAngle + AngleOffset, 360.0f);
        return InstanceMemory->LastTestAngle;
        
    }
    
    // 获取AI的朝向
    float PawnYaw = ControlledPawn->GetActorRotation().Yaw;
    
    // 计算背后搜索的角度范围
    float BackCenter = FMath::Fmod(PawnYaw + 180.0f, 360.0f); // 正后方
    float HalfRange = BackSearchAngleRange * 0.5f;
    
    // 根据尝试次数，在背后范围内均匀分布搜索角度
    float AngleOffset = (InstanceMemory->TestCount * (BackSearchAngleRange / (MaxBackSearchAttempts + 1)));
    float SearchAngle = FMath::Fmod(BackCenter - HalfRange + AngleOffset, 360.0f);
    
    // 添加一些随机变化
    SearchAngle = FMath::Fmod(SearchAngle + FMath::RandRange(-RandomAngleVariance, RandomAngleVariance), 360.0f);
    
    // 保存最后使用的角度
    InstanceMemory->LastTestAngle = SearchAngle;
    
    return SearchAngle;
}

bool UNeonAIBTService_FindNavigablePosition::TryFindNavigablePoint(UBehaviorTreeComponent& OwnerComp, const FVector& StartLocation, float Angle, float Distance, FVector& OutLocation) const
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    if (!AIController || !AIController->GetPawn())
    {
        return false;
    }

    UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(AIController->GetWorld());
    if (!NavSys)
    {
        return false;
    }
    
    // 将角度转换为方向向量
    float AngleRad = FMath::DegreesToRadians(Angle);
    FVector Direction(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0f);
    
    // 从AI位置按照方向和距离计算目标点
    FVector TargetPoint = StartLocation + Direction * Distance;
    
    const FNavAgentProperties& AgentProps = AIController->GetNavAgentPropertiesRef();

    // 投射到导航网格
    FNavLocation ProjectedLocation;
    bool bProjectionSuccess = NavSys->ProjectPointToNavigation(TargetPoint, ProjectedLocation, INVALID_NAVEXTENT, &AgentProps);
    
    bool bSuccess = false;
    
    if (bProjectionSuccess)
    {
        // 检查高度差是否在可接受范围内
        // 低于起始位置认为是可达的，高于认为不可达
        float HeightDifference = (ProjectedLocation.Location.Z - StartLocation.Z);
        
        if (HeightDifference <= MaxHeightDifference)
        {
            // 如果启用了射线检测，检查路径上是否有障碍物
            if (bEnableRayTrace)
            {
                if (IsPathClearByRayTrace(OwnerComp, StartLocation, ProjectedLocation.Location))
                {
                    OutLocation = ProjectedLocation.Location;
                    bSuccess = true;
                    
#if ENABLE_VISUAL_LOG
					if (bDebug)
					{
						UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, TEXT("RayTrace Clear"));
					}
#endif
                }
                else 
                {
#if ENABLE_VISUAL_LOG
					if (bDebug)
					{
						UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, TEXT("RayTrace Blocked"));
					}
#endif

                    // 如果不继续尝试，仍然可以使用这个点
                    if (!bContinueAfterRayTraceFail)
                    {
                        OutLocation = ProjectedLocation.Location;
                        bSuccess = true;

#if ENABLE_VISUAL_LOG
						if (bDebug)
						{
							UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, TEXT("RayTrace Fail: UseLocation"));
						}
#endif
                    }
                }
            }
            else
            {
                // 不进行射线检测，直接使用该点
                OutLocation = ProjectedLocation.Location;
                bSuccess = true;
            }
        }
    }
    
    // 如果启用了Debug绘制，显示搜索过程
#if ENABLE_VISUAL_LOG
	if (bDebug)
	{
		DrawDebugInfo(OwnerComp, StartLocation, TargetPoint,
			bProjectionSuccess ? ProjectedLocation.Location : TargetPoint,
			bSuccess, Angle, Distance);
	}
#endif
    
    return bSuccess;
}

bool UNeonAIBTService_FindNavigablePosition::IsPathClearByRayTrace(UBehaviorTreeComponent& OwnerComp, const FVector& StartLocation, const FVector& EndLocation) const
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    if (!AIController || !AIController->GetPawn())
    {
        return false;
    }
    
    UWorld* World = AIController->GetWorld();
    if (!World)
    {
        return false;
    }

	APawn* ControlledPawn = AIController->GetPawn();
    
    // 创建射线检测的参数
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(ControlledPawn); // 忽略AI自身
    
    // 确定射线起点和终点
    FVector TraceStart, TraceEnd;
    
    if (bConsiderCharacterHeight)
    {
        // 考虑角色高度，从一定高度发射射线
        float HeightOffset = RayTraceHeightOffset;
        
        // 如果是Character类，尝试获取胶囊体一半高度作为偏移基础
        if (ACharacter* Character = Cast<ACharacter>(ControlledPawn))
        {
            UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
            if (Capsule)
            {
                // 使用角色半高作为基础，再加上用户定义的偏移
                HeightOffset = FMath::Max<float>(RayTraceHeightOffset, Capsule->GetScaledCapsuleHalfHeight() * 0.8f);
            }
        }
        
        TraceStart = StartLocation + FVector(0, 0, HeightOffset);
        TraceEnd = EndLocation + FVector(0, 0, HeightOffset);
    }
    else
    {
        // 不考虑高度，直接使用原始位置
        TraceStart = StartLocation;
        TraceEnd = EndLocation + FVector(0, 0, 5.f);
    }
    
    // 执行射线检测
    FHitResult HitResult;
    bool bHit = World->LineTraceSingleByChannel(
        HitResult,
        TraceStart,
        TraceEnd,
        RayTraceChannel,
        QueryParams
    );
    
    // 如果启用了Debug绘制，显示射线和结果
#if ENABLE_VISUAL_LOG
	if (bDebug)
	{
		const UObject* LogOwner = OwnerComp.GetOwner();
		const FColor LineColor = bHit ? FColor::Red : FColor::Green;
		const FVector LineEnd = bHit ? HitResult.ImpactPoint : TraceEnd;
		UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, TraceStart, LineEnd, LineColor, TEXT("RayTrace"));
		if (bHit)
		{
			UE_VLOG_LOCATION(LogOwner, LogNeonAI, VeryVerbose, HitResult.ImpactPoint, 10.0f, FColor::Red, TEXT("RayHit"));
			UE_VLOG(LogOwner, LogNeonAI, VeryVerbose, TEXT("RayHit Actor=%s"), *GetNameSafe(HitResult.GetActor()));
		}
	}
#endif
    
    // 没有命中任何物体表示路径通畅
    return !bHit;
}

void UNeonAIBTService_FindNavigablePosition::DrawDebugInfo(UBehaviorTreeComponent& OwnerComp, 
                                                          const FVector& StartLocation, 
                                                          const FVector& TargetPoint, 
                                                          const FVector& ProjectedLocation, 
                                                          bool bSuccess, 
                                                          float Angle, 
                                                          float Distance) const
{
#if ENABLE_VISUAL_LOG
	const UObject* LogOwner = OwnerComp.GetOwner();
	if (!LogOwner)
	{
		return;
	}

	UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, StartLocation, TargetPoint, FColor::Yellow, TEXT("SearchLine"));
	UE_VLOG_LOCATION(LogOwner, LogNeonAI, VeryVerbose, TargetPoint, 20.0f, FColor::Yellow, TEXT("SearchTarget"));

	if (bPrioritizeBackPositions)
	{
		if (AAIController* AIController = OwnerComp.GetAIOwner())
		{
			if (APawn* ControlledPawn = AIController->GetPawn())
			{
				const FVector Forward = ControlledPawn->GetActorForwardVector() * 100.0f;
				const FVector ForwardEnd = StartLocation + Forward;
				UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, StartLocation, ForwardEnd, FColor::White, TEXT("PawnForward"));

				const float BackCenter = FMath::Fmod(ControlledPawn->GetActorRotation().Yaw + 180.0f, 360.0f);
				const float HalfRange = BackSearchAngleRange * 0.5f;
				const float LeftAngleRad = FMath::DegreesToRadians(FMath::Fmod(BackCenter - HalfRange, 360.0f));
				const float RightAngleRad = FMath::DegreesToRadians(FMath::Fmod(BackCenter + HalfRange, 360.0f));
				const FVector LeftDir(FMath::Cos(LeftAngleRad), FMath::Sin(LeftAngleRad), 0.0f);
				const FVector RightDir(FMath::Cos(RightAngleRad), FMath::Sin(RightAngleRad), 0.0f);
				UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, StartLocation, StartLocation + LeftDir * 150.0f, FColor::Purple, TEXT("BackLeft"));
				UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, StartLocation, StartLocation + RightDir * 150.0f, FColor::Purple, TEXT("BackRight"));
			}
		}
	}

	if (bSuccess)
	{
		UE_VLOG_LOCATION(LogOwner, LogNeonAI, VeryVerbose, ProjectedLocation, 25.0f, FColor::Green, TEXT("ProjectedNav"));
		UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, TargetPoint, ProjectedLocation, FColor::Green, TEXT("ProjectLine"));
		UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, StartLocation, ProjectedLocation, FColor::Blue, TEXT("PathLine"));
		UE_VLOG(LogOwner, LogNeonAI, VeryVerbose, TEXT("Result D=%.1f Angle=%.1f"), Distance, Angle);
	}
	else if (TargetPoint != ProjectedLocation)
	{
		UE_VLOG_LOCATION(LogOwner, LogNeonAI, VeryVerbose, ProjectedLocation, 15.0f, FColor::Red, TEXT("ProjectedInvalid"));
		UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, TargetPoint, ProjectedLocation, FColor::Red, TEXT("ProjectFailLine"));
	}
	else
	{
		UE_VLOG_BOX(LogOwner, LogNeonAI, VeryVerbose, FBox(TargetPoint - FVector(10.0f), TargetPoint + FVector(10.0f)), FColor::Black, TEXT("NoNavmesh"));
	}
#endif
}
