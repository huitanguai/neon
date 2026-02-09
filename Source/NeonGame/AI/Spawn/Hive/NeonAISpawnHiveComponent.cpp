// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/NeonAILog.h"
#include "NeonAISpawnHiveActor.h"
#include "NeonAISpawnHiveComponent.h"
#include "AI/NeonAILog.h"
#include "AI/Navigation/NeonRecastNavMesh.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavigationSystem.h"
#include "Animation/AnimSequenceBase.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Tools/NeonLogSetting.h"


// Sets default values for this component's properties
UNeonAISpawnHiveComponent::UNeonAISpawnHiveComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	SetIsReplicatedByDefault(true);
}

FString UNeonAISpawnHiveComponent::InfoToString()
{
	return TEXT("");
	//return FString::Printf(TEXT("POIActor = %s EntryStateName=%s ProcessPOIName=%s SpawnableActor=%s"), 1);
}

void UNeonAISpawnHiveComponent::NeonGrenadeDetonate(ANeonProjectileBase* Grenade, EGrenadeDetonationType DetonationType, FHitResult HitResult)
{
	if (IsValid(Grenade))
	{
		Grenade->InternalDetonate(DetonationType, HitResult);
	}
}

// Called when the game starts
void UNeonAISpawnHiveComponent::BeginPlay()
{
	Super::BeginPlay();
	//AActor* LocalOwner = GetOwner();
	//if (IsValid(LocalOwner) && LocalOwner->HasAuthority())
	//{
	//	// 获取导航数据
	//	UNavigationSystemV1* NavSystemV1 = UNavigationSystemV1::GetCurrent(GetWorld());
	//	if (NavSystemV1)
	//	{
	//		TArray<FNavAgentProperties> OutNavAgentProperties;
	//		NavSystemV1->GetNavAgentPropertiesArray(OutNavAgentProperties);
	//		for (const FNavAgentProperties& AgentProperties : OutNavAgentProperties)
	//		{
	//			InitAreaValidPoints(AgentProperties);
	//		}
	//	}
	//}
}

void UNeonAISpawnHiveComponent::OnRegister()
{
	Super::OnRegister();
	NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] UNeonAIPOIActorComponent::OnRegister: "), *InfoToString());
}

void UNeonAISpawnHiveComponent::OnUnregister()
{
	Super::OnUnregister();
	NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] UNeonAIPOIActorComponent::OnUnregister:"), *InfoToString());
}

/**
 * 计算两个FBox的交集区域（重叠部分）
 * @param BoxA 第一个盒子
 * @param BoxB 第二个盒子
 * @return 交集的FBox（如果无交集，返回的Box.IsValid()为false）
 */
static FBox GetIntersectionBox(const FBox& BoxA, const FBox& BoxB)
{
	// 检查两个盒子是否有效
	if (!BoxA.IsValid || !BoxB.IsValid || !BoxA.Intersect(BoxB))
	{
		return FBox(ForceInit);
	}

	// 计算各轴的最小/最大值
	FBox Intersection;
	Intersection.Min.X = FMath::Max(BoxA.Min.X, BoxB.Min.X);
	Intersection.Min.Y = FMath::Max(BoxA.Min.Y, BoxB.Min.Y);
	Intersection.Min.Z = FMath::Max(BoxA.Min.Z, BoxB.Min.Z);

	Intersection.Max.X = FMath::Min(BoxA.Max.X, BoxB.Max.X);
	Intersection.Max.Y = FMath::Min(BoxA.Max.Y, BoxB.Max.Y);
	Intersection.Max.Z = FMath::Min(BoxA.Max.Z, BoxB.Max.Z);
	Intersection.DiagnosticCheck();
	Intersection.IsValid = !Intersection.ContainsNaN();
	return Intersection;
}

void UNeonAISpawnHiveComponent::InitAreaValidPoints(const FNavAgentProperties& AgentProperties)
{
	TArray<FBox> AreaValidPoints;
	FBox VolumeBounds = this->GetBounds();
	if (bIsBoxSpawn)
	{
		VolumeBounds.Max.Z = this->GetComponentLocation().Z;
		VolumeBounds.Min.Z = VolumeBounds.Max.Z;
		AreaValidPoints.Add(VolumeBounds);
		CacheAreaValidPoints.Add(FNavAgentProperties::DefaultProperties, AreaValidPoints);
	}
	else
	{
		// 获取导航数据
		UNavigationSystemV1* NavSystemV1 = UNavigationSystemV1::GetCurrent(GetWorld());
		if (!NavSystemV1)
		{
			return;
		}
		ANavigationData* NavData = nullptr;
		if (AgentProperties == FNavAgentProperties::DefaultProperties)
		{
			//NavData = NavSystemV1->GetMainNavData();
			NavData = NavSystemV1->GetDefaultNavDataInstance();
		}
		else
		{
			NavData = NavSystemV1->GetNavDataForProps(AgentProperties);
		}
		if (NavData)
		{
			ARecastNavMesh* RecastNavMesh = Cast<ARecastNavMesh>(NavData);
			if (RecastNavMesh)
			{
				// 获取所有导航瓦片
				TArray<FNavTileRef> TileRefs;
				RecastNavMesh->GetAllNavMeshTiles(TileRefs);

				if (TileRefs.IsEmpty())
				{
					return;
				}

				// 筛选出在体积内的瓦片
				for (const FNavTileRef& TileRef : TileRefs)
				{
					// 获取瓦片的边界
					const FBox& TileBounds = RecastNavMesh->GetNavMeshTileBounds(TileRef);

					// 检查瓦片边界是否与 AVolume 的边界相交
					const FBox& IntersectionBox = GetIntersectionBox(TileBounds, VolumeBounds);
					if (IntersectionBox.IsValid)
					{
						const FVector& TestTilePoint = IntersectionBox.GetCenter();
						float SphereRadius = IntersectionBox.GetSize().Size() / 2;
						// 精确检查：中心点是否在 AVolume 内部
						if (this->EncompassesPoint(TestTilePoint, SphereRadius))
						{
							// 符合条件的瓦片
							AreaValidPoints.Add(IntersectionBox);

							//暂时先尝试八方位置判断
							/*FNavLocation NavLocation;
							for (int32 Index = 0; Index < CheckReachablePointCount; Index++)
							{
								if (NavSystemV1->GetRandomReachablePointInRadius(TestTilePoint, CheckReachablePointRadius, NavLocation))
								{
									break;
								}
							}*/
						}
					}
				}
				if (AreaValidPoints.IsEmpty())
				{
					NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("[lvzx] %s Not a NavMesh Tile or Volume has perforations!"), UE_SOURCE_LOCATION);
					//const FVector& ActorLocation = this->GetActorLocation();
					//AreaValidPoints.Add(FBox(ActorLocation, ActorLocation));
					AreaValidPoints.Add(VolumeBounds);
				}
				CacheAreaValidPoints.Add(AgentProperties, AreaValidPoints);
			}
		}
	}
}

static const FName NAME_Animation  = TEXT("Animation");
static const FName NAME_BornToIdle = TEXT("BornToIdle");

void UNeonAISpawnHiveComponent::TryAutoSetBornToIdleFromAnimation()
{
	UClass* Cls = GetClass();
	if (!Cls) return;

	FObjectPropertyBase* AnimProp = FindFProperty<FObjectPropertyBase>(Cls, TEXT("Animation"));
	FProperty* BornAnyProp        = FindFProperty<FProperty>(Cls, NAME_BornToIdle);

	if (!AnimProp || !BornAnyProp)
		return;

	UAnimSequenceBase* Anim = Cast<UAnimSequenceBase>(AnimProp->GetObjectPropertyValue_InContainer(this));
	if (!Anim) return;

	const double Length = (double)Anim->GetPlayLength();
	
	NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("UScriptNeonAISpawnEggComponent TryAutoSetBornToIdleFromAnimation Animation Length %.2f "), Length);
	// float
	if (FFloatProperty* P = CastField<FFloatProperty>(BornAnyProp))
	{
		P->SetPropertyValue_InContainer(this, (float)Length);
		return;
	}

	// double（很多脚本系统会用它）
	if (FDoubleProperty* P = CastField<FDoubleProperty>(BornAnyProp))
	{
		P->SetPropertyValue_InContainer(this, Length);
		return;
	}
}

void UNeonAISpawnHiveComponent::PostLoad()
{
	Super::PostLoad();

	TryAutoSetBornToIdleFromAnimation();
}

void UNeonAISpawnHiveComponent::PostInitProperties()
{
	Super::PostInitProperties();

	TryAutoSetBornToIdleFromAnimation();
}

#if WITH_EDITOR
void UNeonAISpawnHiveComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName ChangedName = PropertyChangedEvent.Property ? PropertyChangedEvent.Property->GetFName() : NAME_None;

	// 只在改了 Animation（或清空/重新指向）时刷新
	if (ChangedName == NAME_Animation)
	{
		TryAutoSetBornToIdleFromAnimation();
	}
}
#endif

bool UNeonAISpawnHiveComponent::GetAreaValidRandomPoints(FVector& OutValidPoints, const FNavAgentProperties& AgentProperties)
{
	if (!CacheAreaValidPoints.IsEmpty())
	{
		UWorld* World = GetWorld();
		/* 2025.4.2 lvzx 直接边框内获取坐标算了，不用导航
		*/
		UNavigationSystemV1* NavSystemV1 = UNavigationSystemV1::GetCurrent(World);
		if (NavSystemV1)
		{

			FVector TestTilePoint;
			//if (!LocalNavigationData)
			//{
				//获取一个基本类型的保存先
			TArray<FBox>* AreaValidPointsPtr = CacheAreaValidPoints.Find(FNavAgentProperties::DefaultProperties);
			if (AreaValidPointsPtr)
			{
				const FBox& VolumeBounds = AreaValidPointsPtr->GetData()[0];
				TestTilePoint = FMath::RandPointInBox(VolumeBounds);
				OutValidPoints = TestTilePoint;
			}
			//}

			AreaValidPointsPtr = CacheAreaValidPoints.Find(AgentProperties);
			if (!AreaValidPointsPtr)
			{
				this->InitAreaValidPoints(AgentProperties);
				AreaValidPointsPtr = CacheAreaValidPoints.Find(AgentProperties);
			}
			if (AreaValidPointsPtr)
			{
				const TArray<FBox>& AreaValidPoints = *AreaValidPointsPtr;
				if (AreaValidPoints.IsEmpty())
				{
					NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] UNeonAISpawnHiveComponent::GetAreaValidRandomPoints AreaValidPoints is Empty!"));
					return false;
				}

				//TArray<FBox> AreaValidPointsBak = AreaValidPoints;
				int32 PointsLength = AreaValidPoints.Num();
				int32 LocalIndex = LastValidPointsIndex;
				bool bBlocked = true;

				do
				{
					//AreaValidPointsPtr = CacheAreaValidPoints.Find(LocalNavigationData);
					//if (AreaValidPointsPtr)
					//{
					//	AreaValidPoints = *AreaValidPointsPtr;
					//}
					//else
					//{
					//	NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] UNeonAISpawnHiveComponent::GetAreaValidRandomPoints LocalNavigationData is Empty!"));
					//	return false;
					//}
					ANavigationData* LocalNavigationData = NavSystemV1->GetNavDataForProps(AgentProperties);

					int32 RandomIndex = FMath::RandHelper(PointsLength);
					if (PointsLength <= 1 || LastValidPointsIndex != RandomIndex)
					{
						const FBox& RandomBox = AreaValidPoints[RandomIndex];
						TestTilePoint = FMath::RandPointInBox(RandomBox);// /*TestSpawnPoint != nullptr ? TestSpawnPoint->GetActorLocation() : RandomBox.GetCenter();*/

						// 计算八方向点（东、南、西、北 + 东南、西南、西北、东北）
						FVector East = FVector(TestTilePoint.X + CheckReachablePointRadius, TestTilePoint.Y, TestTilePoint.Z);
						FVector West = FVector(-East.X, TestTilePoint.Y, TestTilePoint.Z);
						FVector South = FVector(TestTilePoint.X, TestTilePoint.Y + CheckReachablePointRadius, TestTilePoint.Z);
						FVector North = FVector(TestTilePoint.X, -South.Y, TestTilePoint.Z);
						//FVector SouthEast = FVector(RandomBox.Max.X, RandomBox.Min.Y, TestTilePoint.Z); // 东南
						//FVector SouthWest = FVector(RandomBox.Min.X, RandomBox.Min.Y, TestTilePoint.Z); // 西南
						//FVector NorthWest = FVector(RandomBox.Min.X, RandomBox.Max.Y, TestTilePoint.Z); // 西北
						//FVector NorthEast = FVector(RandomBox.Max.X, RandomBox.Max.Y, TestTilePoint.Z); // 东北
						//目前认为4个够了,概率都比较低

						const TStaticArray<FVector, 4> Directions = { East, South, West, North, };

						for (const FVector& Direction : Directions)
						{
							FVector HitLocation;
							if (AgentProperties != FNavAgentProperties::DefaultProperties && LocalNavigationData)
							{
								bBlocked = LocalNavigationData->Raycast(TestTilePoint, Direction, HitLocation, UNavigationQueryFilter::GetQueryFilter(*LocalNavigationData, (UObject*)nullptr, nullptr));
							}
							else
							{
								bBlocked = UNavigationSystemV1::NavigationRaycast(World, TestTilePoint, Direction, HitLocation);
							}
							if (!bBlocked)
							{
								//OutValidPoints = TestTilePoint; //FMath::RandPointInBox(RandomBox);
								break;
							}
						}
						if (!bBlocked)
						{
							LastValidPointsIndex = RandomIndex;
							break;
						}
					}
				} while (--PointsLength > 0);

				if (bBlocked)
				{
					NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] UNeonAISpawnHiveComponent::GetAreaValidRandomPoints NavigationRaycast E-S-W-N Check Faile! TestTilePoint="), *TestTilePoint.ToString());
					return false;
				}

				/*
				//float SphereRadius = 10;// RandomBox.GetSize().Size() / 2;
				FNavLocation NavLocation;
				//NavSystemV1->GetRandomPointInNavigableRadius(TestTilePoint, SphereRadius, NavLocation);

				if (NavSystemV1->ProjectPointToNavigation(TestTilePoint, NavLocation, INVALID_NAVEXTENT, &AgentProperties))
				{
					const FBox& VolumeBounds = this->GetBounds();
					OutValidPoints = VolumeBounds.GetClosestPointTo(NavLocation.Location);
					//OutValidPoints.Z += ZOffset;
					return true;
				}
				else
				{
					NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] UNeonAISpawnHiveComponent::GetAreaValidRandomPoints Fix TestTilePoint Faile! TestTilePoint="), *TestTilePoint.ToString());
				}
				*/
				const FBox& VolumeBounds = this->GetBounds();
				if (!VolumeBounds.IsInside(TestTilePoint))
				{
					OutValidPoints = VolumeBounds.GetClosestPointTo(TestTilePoint);
					OutValidPoints.Z = VolumeBounds.GetCenter().Z;
				}
				//OutValidPoints.Z += ZOffset;
			}

		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] UNeonAISpawnHiveComponent::GetAreaValidRandomPoints CacheAreaValidPoints is Empty!"));
	}
	return false;
}

bool UNeonAISpawnHiveComponent::K2_GetAreaValidRandomPoints(FVector& OutValidPoints, const FNavAgentProperties& AgentProperties)
{
	return GetAreaValidRandomPoints(OutValidPoints, AgentProperties);
}

bool UNeonAISpawnHiveComponent::CheckPointIsVaild(const FVector& TestTilePoint, const FNavAgentProperties& AgentProperties)
{
	UWorld* World = GetWorld();
	UNavigationSystemV1* NavSystemV1 = UNavigationSystemV1::GetCurrent(World);
	if (NavSystemV1)
	{
		bool bBlocked = true;

		do
		{
			ANavigationData* LocalNavigationData = NavSystemV1->GetNavDataForProps(AgentProperties);

			// NOTE: 先做 Region 过滤，避免在碎片导航面上选点。
			if (bFilterByMainRegion)
			{
				const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(LocalNavigationData);
				if (NeonNavMesh && NeonNavMesh->IsRegionDataValid())
				{
					const bool bInMainRegion = NeonNavMesh->IsLocationInMainRegion(TestTilePoint);
					const bool bInTempRegion = bAllowTempRegion && NeonNavMesh->IsLocationInTempRegion(TestTilePoint);
					if (!bInMainRegion && !bInTempRegion)
					{
						return false;
					}
				}
			}

			// 计算八方向点（东、南、西、北 + 东南、西南、西北、东北）
			FVector East = FVector(TestTilePoint.X + CheckReachablePointRadius, TestTilePoint.Y, TestTilePoint.Z);
			FVector West = FVector(-East.X, TestTilePoint.Y, TestTilePoint.Z);
			FVector South = FVector(TestTilePoint.X, TestTilePoint.Y + CheckReachablePointRadius, TestTilePoint.Z);
			FVector North = FVector(TestTilePoint.X, -South.Y, TestTilePoint.Z);
			//FVector SouthEast = FVector(RandomBox.Max.X, RandomBox.Min.Y, TestTilePoint.Z); // 东南
			//FVector SouthWest = FVector(RandomBox.Min.X, RandomBox.Min.Y, TestTilePoint.Z); // 西南
			//FVector NorthWest = FVector(RandomBox.Min.X, RandomBox.Max.Y, TestTilePoint.Z); // 西北
			//FVector NorthEast = FVector(RandomBox.Max.X, RandomBox.Max.Y, TestTilePoint.Z); // 东北
			//目前认为4个够了,概率都比较低

			const TStaticArray<FVector, 4> Directions = { East, South, West, North, };

			for (const FVector& Direction : Directions)
			{
				FVector HitLocation;
				if (AgentProperties != FNavAgentProperties::DefaultProperties && LocalNavigationData)
				{
					bBlocked = LocalNavigationData->Raycast(TestTilePoint, Direction, HitLocation, UNavigationQueryFilter::GetQueryFilter(*LocalNavigationData, (UObject*)nullptr, nullptr));
				}
				else
				{
					bBlocked = UNavigationSystemV1::NavigationRaycast(World, TestTilePoint, Direction, HitLocation);
				}
				if (!bBlocked)
				{
					//OutValidPoints = TestTilePoint; //FMath::RandPointInBox(RandomBox);
					break;
				}
			}
		} while (false);

		if (bBlocked)
		{
			NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] UNeonAISpawnHiveComponent::GetAreaValidRandomPoints NavigationRaycast E-S-W-N Check Faile! TestTilePoint="), *TestTilePoint.ToString());
			return false;
		}
		return true;
	}
	return false;
}

FBox UNeonAISpawnHiveComponent::GetBounds_Implementation()
{
	return FBox();
}

bool UNeonAISpawnHiveComponent::EncompassesPoint_Implementation(FVector Point, float SphereRadius)
{
	return false;
}
