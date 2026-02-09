// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Spawn/NeonAISpawnArea.h"
#include "AI/Spawn/POI/NeonAISpawnPOIActor.h"
#include "AI/Spawn/POI/NeonAIProcessPOIActor.h"
#include "AI/Navigation/NeonRecastNavMesh.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavigationSystem.h"
#include "DrawDebugHelpers.h"
#include "AI/NeonAILog.h"
#include "Components/BillboardComponent.h"
#include "Components/BrushComponent.h"
#include "Engine/Texture2D.h"
//#include "NeonLog.h"
#include "NavFilters/NavigationQueryFilter.h"

#if WITH_EDITOR

#include "UObject/ConstructorHelpers.h"

//#include "Editor.h"
#include "Engine/BrushBuilder.h"
#include "Engine/Polys.h"
#include "Builders/CubeBuilder.h"
#include "UObject/UObjectBase.h"
#include "Model.h"

#include "Editor.h"
#include "ActorFactories/ActorFactoryBoxVolume.h"

#endif //WITH_EDITOR

#include "NeonAISpawnFeedComponent.h"
#include "Runtime/Engine/Classes/Engine/BlueprintGeneratedClass.h"
#include "Tools/NeonLogSetting.h"

// 日志类别
//DEFINE_LOG_CATEGORY_STATIC(LogNeonDemo, Log, All);

// Sets default values
ANeonAISpawnArea::ANeonAISpawnArea(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	//bReplicates = true;

	auto LocalBrushComponent = GetBrushComponent();
	if (LocalBrushComponent)
	{
		LocalBrushComponent->BodyInstance.SetObjectType(ECollisionChannel::ECC_WorldDynamic);
	}

	bColored = true;
	this->BrushColor = SpawnAreaBrushColor;

#if WITH_EDITORONLY_DATA
	SceneViewSprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));

	if (!IsRunningCommandlet())
	{
		// Structure to hold one-time initialization
		struct FConstructorStatics
		{
			ConstructorHelpers::FObjectFinderOptional<UTexture2D> NavigationTextureObject;
			FName ID_Navigation;
			FText NAME_Navigation;
			FConstructorStatics()
				: NavigationTextureObject(TEXT("/Engine/EditorResources/S_TriggerBox"))
				, ID_Navigation(TEXT("SpawnArea"))
				, NAME_Navigation(NSLOCTEXT("NeonAISpawnArea", "SpawnArea", "SpawnArea"))
			{
			}
		};
		static FConstructorStatics ConstructorStatics;

		if (SceneViewSprite)
		{
			SceneViewSprite->Sprite = ConstructorStatics.NavigationTextureObject.Get();
			SceneViewSprite->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
			SceneViewSprite->bHiddenInGame = true;
			SceneViewSprite->SpriteInfo.Category = ConstructorStatics.ID_Navigation;
			SceneViewSprite->SpriteInfo.DisplayName = ConstructorStatics.NAME_Navigation;
			SceneViewSprite->SetupAttachment(RootComponent);
			SceneViewSprite->SetUsingAbsoluteScale(true);
			SceneViewSprite->bIsScreenSizeScaled = true;
		}
	}
#endif // WITH_EDITORONLY_DATA
}

void ANeonAISpawnArea::PostLoad()
{
	Super::PostLoad();
}

FColor ANeonAISpawnArea::GetWireColor() const
{
	return SpawnAreaBrushColor;
}

// Called when the game starts or when spawned
void ANeonAISpawnArea::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		// 获取导航数据
		UNavigationSystemV1* NavSystemV1 = UNavigationSystemV1::GetCurrent(GetWorld());
		if (NavSystemV1)
		{
			TArray<FNavAgentProperties> OutNavAgentProperties;
			NavSystemV1->GetNavAgentPropertiesArray(OutNavAgentProperties);
			for (const FNavAgentProperties& AgentProperties : OutNavAgentProperties)
			{
				InitAreaValidPoints(AgentProperties);
			}
		}
	}



}

//void DemoInFor(int32 N, int32 M)
//{
//	for (int32 i = 0; i < 10; ++i)
//	{
//		NEON_LOG_START(Buf, LogNeonDemo, Log, 4096, TEXT("i=%d "), i)
//		for (int32 j = 0; j < 10; ++j)
//		{
//			NEON_LOG_APPEND(Buf, TEXT("j=%d "), j);
//		}
//	}
//	NEON_LOG_APPEND_NEWLINE(Buf, TEXT("sum=%d"), N + M);
//	NEON_LOG_END(Buf, LogNeonDemo);
//}

// Called every frame
//void ANeonAISpawnArea::Tick(float DeltaTime)
//{
//	Super::Tick(DeltaTime);
//}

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

void ANeonAISpawnArea::InitAreaValidPoints(const FNavAgentProperties& AgentProperties)
{
	TArray<FBox> AreaValidPoints;
	FBox VolumeBounds = this->GetBounds().GetBox();
	if (bIsBoxSpawn)
	{
		VolumeBounds.Max.Z = this->GetActorLocation().Z;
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
					NEON_UE_LOG(this, LogNeonAISpawn, Warning, TEXT("[lvzx] %s Not a NavMesh Tile or Volume has perforations!"), UE_SOURCE_LOCATION);
					//const FVector& ActorLocation = this->GetActorLocation();
					//AreaValidPoints.Add(FBox(ActorLocation, ActorLocation));
					AreaValidPoints.Add(VolumeBounds);
				}
				CacheAreaValidPoints.Add(AgentProperties, AreaValidPoints);
			}
		}
	}
}

bool ANeonAISpawnArea::GetAreaValidRandomPoints(FVector& OutValidPoints, const FNavAgentProperties& AgentProperties)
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
					TestTilePoint.Z = VolumeBounds.GetCenter().Z;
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
					NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] ANeonAISpawnArea::GetAreaValidRandomPoints AreaValidPoints is Empty!"));
					return false;
				}

				//TArray<FBox> AreaValidPointsBak = AreaValidPoints;
				int32 PointsLength = AreaValidPoints.Num();
				int32 LocalIndex = LastValidPointsIndex;
				bool bBlocked = true;

				do
				{
					ANavigationData* LocalNavigationData = NavSystemV1->GetNavDataForProps(AgentProperties);

					int32 RandomIndex = FMath::RandHelper(PointsLength);
					if (PointsLength <= 1 || LastValidPointsIndex != RandomIndex)
					{
						const FBox& RandomBox = AreaValidPoints[RandomIndex];
						TestTilePoint = FMath::RandPointInBox(RandomBox);// /*TestSpawnPoint != nullptr ? TestSpawnPoint->GetActorLocation() : RandomBox.GetCenter();*/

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
									continue;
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
						if (!bBlocked)
						{
							LastValidPointsIndex = RandomIndex;
							break;
						}
					}
				} while (--PointsLength > 0);

				if (bBlocked)
				{
					NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] ANeonAISpawnArea::GetAreaValidRandomPoints NavigationRaycast E-S-W-N Check Faile! TestTilePoint="), *TestTilePoint.ToString());
					return false;
				}
				
				const FBox& VolumeBounds = this->GetBounds().GetBox();
				if (!VolumeBounds.IsInside(TestTilePoint))
				{
					OutValidPoints = VolumeBounds.GetClosestPointTo(TestTilePoint);
					OutValidPoints.Z = VolumeBounds.GetCenter().Z;
				}
				else
				{
					OutValidPoints = TestTilePoint;
				}
				OutValidPoints.Z += ZOffset;
				return true;
			}

		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] ANeonAISpawnArea::GetAreaValidRandomPoints CacheAreaValidPoints is Empty!"));
	}
	return false;
}

bool ANeonAISpawnArea::K2_GetAreaValidRandomPoints(FVector& OutValidPoints, const FNavAgentProperties& AgentProperties)
{
	return GetAreaValidRandomPoints(OutValidPoints, AgentProperties);
}

//+++ 通过 INeonAISpawnableInterface 继承

bool ANeonAISpawnArea::IsActive_Implementation()
{
	return this->bIsActive;
}

void ANeonAISpawnArea::SetActive_Implementation(bool bActive)
{
	this->bIsActive = bActive;
}

bool ANeonAISpawnArea::K2_IsActive()
{
	return IsActive_Implementation();
}

//--- 通过 INeonAISpawnableInterface 继承

//+++ 通过 INeonAISpawnFeedInterface 继承

UNeonAISpawnFeedComponent* ANeonAISpawnArea::GetNeonAISpawnFeedComponent() const
{
	return FindComponentByClass<UNeonAISpawnFeedComponent>();
}

//--- 通过 INeonAISpawnFeedInterface 继承

#if WITH_EDITOR

void ANeonAISpawnArea::CheckAssets()
{
	if (_PrevSpawnableTag.IsValid() && _PrevSpawnableTag != SpawnableTag)
	{
		this->Tags.Remove(_PrevSpawnableTag.GetTagName());
	}
	if (SpawnableTag.IsValid())
	{
		this->Tags.AddUnique(SpawnableTag.GetTagName());
	}
	_PrevSpawnableTag = SpawnableTag;

	for (auto It = this->ReferencedPOIActors.CreateIterator(); It; ++It)
	{
		ANeonAIBasePOIActor* BasePOIActor = (*It).Get();
		ANeonAISpawnPOIActor* POIActor = Cast<ANeonAISpawnPOIActor>(BasePOIActor);
		if (POIActor)
		{
			bool bHasReferenced = false;
			for (const TPair<FName, FNeonAISpawnEntry>& LocalEntryPair : POIActor->SpawnEntryMap)
			{
				const FNeonAISpawnEntry& LocalSubEntry = LocalEntryPair.Value;
				if (LocalSubEntry.SpawnInAreaes.Find(this) != nullptr)
				{
					bHasReferenced = true;
					break;
				}
				for (const FEnemySpawnData& LocalSpawnData : LocalSubEntry.EnemySpawnDatas)
				{
					if (LocalSpawnData.SpawnInAreaes.Find(this) != nullptr)
					{
						bHasReferenced = true;
						break;
					}
				}
				if (bHasReferenced)
				{
					break;
				}
			}
			if (!bHasReferenced && POIActor->SpawnInAreaes.Find(this) != nullptr)
			{
				bHasReferenced = true;
			}
			if (!bHasReferenced)
			{
				It.RemoveCurrent();
			}
		}
	}

	if (UWorld* World = GetWorld())
	{
		TArray<TObjectPtr<ANeonAIProcessPOIActor>> LocalAllProcessPOIActors;
		ANeonAIProcessPOIActor::GetAllActorsOfClass<TArray>(World, LocalAllProcessPOIActors, false, true);
		//ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray, ANeonAIProcessPOIActor>(World, FName(), LocalAllProcessPOIActors, true);

		for (ANeonAIProcessPOIActor* ProcessPOIActor : LocalAllProcessPOIActors)
		{
			if (ProcessPOIActor)
			{
				ProcessPOIActor->CheckAssets();
				if (ProcessPOIActor->AllReferenceSpawnableTags.HasTagExact(this->SpawnableTag))
				{
					this->ReferencedPOIActors.Add(ProcessPOIActor);
				}
				else
				{
					this->ReferencedPOIActors.Remove(ProcessPOIActor);
				}
			}
		}
	}
}

void ANeonAISpawnArea::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UWorld* World = GetWorld();
	if (!Brush && GEditor && World && World->WorldType == EWorldType::Editor)
	{
		if (GetClass()->GetClass()->IsChildOf(::StaticClass<UBlueprintGeneratedClass>()))
		{
			auto ActorFactory = Cast<UActorFactoryBoxVolume>(GEditor->FindActorFactoryByClass(UActorFactoryBoxVolume::StaticClass()));
			if (ActorFactory)
			{
				ActorFactory->PostSpawnActor(GetClass(), this);
			}
		}
	}
	DrawReferenceActorsDebugLine();
}

void ANeonAISpawnArea::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	CheckAssets();
	DrawReferenceActorsDebugLine();
}

void ANeonAISpawnArea::PushSelectionToProxies()
{
	Super::PushSelectionToProxies();
	CheckAssets();
	DrawReferenceActorsDebugLine();
}

void ANeonAISpawnArea::DrawReferenceActorsDebugLine()
{
	if (!IsSelectedInEditor())
	{
		FlushPersistentDebugLines(GetWorld());
		return;
	}
	ANeonAIBasePOIActor::DrawReferenceSpawnAreaLines<TSet>(this, this->ReferencedPOIActors);
}

#endif //WITH_EDITOR
