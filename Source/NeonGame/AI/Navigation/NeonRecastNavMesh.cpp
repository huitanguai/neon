// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Navigation/NeonRecastNavMesh.h"
#include "Algo/RandomShuffle.h"
#include "Detour/DetourNavMesh.h"
#include "NeonNavMarkerActor.h"
#include "EngineUtils.h"
#include "Detour/DetourNavMeshQuery.h"
#include "NavMesh/PImplRecastNavMesh.h"
#include "NavigationSystem.h"
#include "Serialization/CustomVersion.h"
#include "UObject/ObjectSaveContext.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/MemoryReader.h"
#if WITH_EDITOR
#include "DrawDebugHelpers.h"
#include "Editor.h"
#include "EditorViewportClient.h"
#endif
#include "AITypes.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "AI/Navigation/NeonNavigationCommon.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

DEFINE_LOG_CATEGORY(LogNeonNavigation);

const FGuid FNeonRecastNavigationVersion::GUID(0x2A0C6D2B, 0x6AE24C19, 0xB4A2D8B1, 0x0F0C3E7A);

// 注册自定义版本：让它进入包的 CustomVersion 表，从而可判断“旧资产有没有这段数据”
static FCustomVersionRegistration GRegisterNeonNavMeshCustomVersion(
	FNeonRecastNavigationVersion::GUID,
	FNeonRecastNavigationVersion::LatestVersion,
	TEXT("NeonNavMeshCustomVersion")
);

#if WITH_RECAST

ANeonRecastNavMesh::ANeonRecastNavMesh(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bCustomDataValid = false;
	PrimaryActorTick.bCanEverTick = true;
}
#endif	//WITH_RECAST

void ANeonRecastNavMesh::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	//LoadCustomData();
}

#if 0
void ANeonRecastNavMesh::Serialize(FArchive& Ar)
{
	// 记录父类序列化前的位置
	int64 PosBeforeSuper = Ar.Tell();
	Super::Serialize(Ar);
	// 记录父类序列化后的位置
	int64 PosAfterSuper = Ar.Tell();
	int64 RecastNavMeshData = PosAfterSuper - PosBeforeSuper;
	UE_LOG(LogNeonNavigation, Log, TEXT("ANeonRecastNavMesh::Serialize Parent serialized %lld bytes"), RecastNavMeshData);

	// 仅在持久化存储（落盘到 uasset/umap 或从中读取）时写入/读取附加数据
	// 避免影响复制、事务、内存拷贝等非持久化 Archive
	if (!Ar.IsPersistent())
	{
		return;
	}
	// 告诉 Archive：本对象使用这个自定义版本
	Ar.UsingCustomVersion(FNeonRecastNavigationVersion::GUID);
	// 读取当前包里该 GUID 的版本号；如果旧包没有注册过，会返回 -1
	const int32 Ver = Ar.CustomVer(FNeonRecastNavigationVersion::GUID);

	// 根据版本序列化数据
	if (Ver >= FNeonRecastNavigationVersion::AddedRegionData)
	{
		if (Ar.IsSaving() && MainRegionIDs.Num() > 0)
		{
			uint32 NavMeshExtendSizeBytes = 0;
			int64 NavMeshExtendStartPos = Ar.Tell();
			{
				Ar << NavMeshExtendSizeBytes;
			}

			// 序列化自定义数据
			if(!PolyRefToRegionID.IsEmpty())
				Ar << PolyRefToRegionID;
			if(!MainRegionIDs.IsEmpty())
				Ar << MainRegionIDs;
			if(!TempRegionIDs.IsEmpty())
				Ar << TempRegionIDs;
			int64 NavMeshExtendEndPos = Ar.Tell();
			NavMeshExtendSizeBytes = IntCastChecked<uint32>(NavMeshExtendEndPos - NavMeshExtendStartPos);
			Ar.Seek(NavMeshExtendStartPos);
			Ar << NavMeshExtendSizeBytes;
			Ar.Seek(NavMeshExtendEndPos);
		}
		else if (Ar.IsLoading() && RecastNavMeshData > 0)
		{
			// 跳转到存档开头
//			Ar.Seek(PosBeforeSuper);
			// 先读取RecastNavMesh真正数据大小
//			uint32 SuperNavMeshVersion = 0;
//			uint32 SuperRecastNavMeshSizeBytes = 0;
//			Ar << SuperNavMeshVersion;
//			Ar << SuperRecastNavMeshSizeBytes;
//			if (SuperRecastNavMeshSizeBytes > 0)
			{
//				Ar.Seek(SuperRecastNavMeshSizeBytes);
				if (!Ar.AtEnd())
				{
					uint32 NavMeshExtendSizeBytes = 0;
					Ar << NavMeshExtendSizeBytes;
					// 确保有足够数据
					int64 RemainingData = Ar.TotalSize() - Ar.Tell();
					if (NavMeshExtendSizeBytes > 0 && RemainingData == NavMeshExtendSizeBytes)
					{
						// 序列化自定义数据
						Ar << PolyRefToRegionID;
						Ar << MainRegionIDs;
						Ar << TempRegionIDs;
					}
				}
			}
		}
	}
	else if (Ar.IsLoading())
	{
		// 旧版本兼容
		PolyRefToRegionID.Empty();
		MainRegionIDs.Empty();
		TempRegionIDs.Empty();
	}
}
#endif

void ANeonRecastNavMesh::PreSave(FObjectPreSaveContext SaveContext)
{
	Super::PreSave(SaveContext);
}

void ANeonRecastNavMesh::PostLoad()
{
	Super::PostLoad();
	// 加载后从字节数组反序列化
	LoadCustomData();
// #if WITH_EDITOR
// 	if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
// 	{
// 		NavSys->OnNavigationGenerationFinishedDelegate.AddDynamic(
// 			this, &ANeonRecastNavMesh::HandleNavGenFinished
// 		);
// 	}
// #end
}

void ANeonRecastNavMesh::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
#if WITH_EDITOR
	DrawDebug();
#endif
}

void ANeonRecastNavMesh::HandleNavGenFinished(ANavigationData* NavData)
{
// 	if (NavData == this)
// 	{
// 		GenerateConnectedNavRegions();
// 	}
}

void ANeonRecastNavMesh::OnNavMeshGenerationFinished()
{
	Super::OnNavMeshGenerationFinished();

	UWorld* CurrentWorld = GetWorld();
	if (CurrentWorld != nullptr && !CurrentWorld->IsPartitionedWorld())
	{// 传统地图构建模式可以直接用这里即可
		GenerateConnectedNavRegions();
	}
}

dtStatus ANeonRecastNavMesh::GetModifiableTileAndPoly(const dtPolyRef ref, dtMeshTile** tile, dtPoly** poly)
{
	dtNavMesh* navMesh = GetRecastMesh();
	if(!navMesh) return DT_FAILURE;
	if (!ref) return DT_FAILURE;
	unsigned int salt, it, ip;
	navMesh->decodePolyId(ref, salt, it, ip);
	if (it >= (unsigned int)navMesh->m_maxTiles) return DT_FAILURE | DT_INVALID_PARAM;
	if (navMesh->m_tiles[it].salt != salt || navMesh->m_tiles[it].header == 0) return DT_FAILURE | DT_INVALID_PARAM;
	if (ip >= (unsigned int)navMesh->m_tiles[it].header->polyCount) return DT_FAILURE | DT_INVALID_PARAM;
	*tile = &navMesh->m_tiles[it];
	*poly = &navMesh->m_tiles[it].polys[ip];
	return DT_SUCCESS;
}

void ANeonRecastNavMesh::GenerateConnectedNavRegions()
{
	UE_LOG(LogNeonNavigation, Log, TEXT("GenerateConnectedNavRegions for NavMesh %s..."), *GetName());
	ClearNavigationRegionData();
	dtNavMesh* navMesh = GetRecastMesh();
	if (!navMesh)
	{
		UE_LOG(LogNeonNavigation, Error, TEXT("GenerateConnectedNavRegions Failed! NavMesh is null!"));
		return;
	}
	bCustomDataValid = false;
	int CurrentRegionId = 1; // 从1开始分配，默认为0，表示没做区域划分
	int TmpMainRegionID = 0; // 如果没有标记Actor，就选择最大区域的面为主导航面
	int CurrentPolyNum = 0; // 当前Region下的Poly数目
	int MaxPolyNumForRegion = 0; // 存储最大的Poly数目对应的区域
	TMap<uint64, uint32> TmpTileRefToRegionID;
	TMap<uint64, uint32> TmpPolyRefToRegionID;

	for (int it = 0; it < navMesh->m_maxTiles; it++)
	{// 先遍历每个Tile
		dtMeshTile* tile = &navMesh->m_tiles[it];
		if (tile == 0 || tile->header == 0)
			continue;

		const int32 NumPolys = tile->header->polyCount;
		const dtTileRef TileRef = navMesh->getTileRef(tile);
		const dtPolyRef base = navMesh->getPolyRefBase(tile);
		TArray<uint32> CacheRegionIDForTiles;
		for (int polyIdx = 0; polyIdx < tile->header->polyCount; ++polyIdx)
		{
			dtPoly* poly = &tile->polys[polyIdx];
			if(poly == nullptr)
				continue;
			// NOTE: Skip non-ground polys to avoid counting off-mesh links as region seeds.
			if (poly->getType() != DT_POLYTYPE_GROUND)
				continue;
			
			// 这段代码是单独的导航边界判断
			for (int k = 0; k < poly->vertCount; ++k)
			{
				if (poly->neis[k] == 0) //拥有边界边
				{
					// 使用位或操作，保留原有的 Flags（比如原有行走、跳跃等标志）
					poly->flags |= POLYFLAGS_EDGE_EXTRA_COST;
					break;
				}
			}

			//const dtPolyRef polyRef = base | (dtPolyRef)polyIdx;
			const dtPolyRef polyRef = navMesh->encodePolyId(tile->salt, it, polyIdx);
			if (uint32* pRegionID = TmpPolyRefToRegionID.Find(polyRef))
			{// 已经分过区域
				if(!CacheRegionIDForTiles.Contains(*pRegionID))
					CacheRegionIDForTiles.Add(*pRegionID);
				continue;
			}

			TmpPolyRefToRegionID.Add(polyRef, CurrentRegionId);
			if (!CacheRegionIDForTiles.Contains(CurrentRegionId))
				CacheRegionIDForTiles.Add(CurrentRegionId);
			++CurrentPolyNum;
			// Flood fill
			TQueue<dtPolyRef> Q;
			Q.Enqueue(polyRef);
			while (!Q.IsEmpty())
			{
				dtPolyRef curPolyRef;
				Q.Dequeue(curPolyRef);
				dtMeshTile* curTile = 0;
				dtPoly* curPoly = 0;
				if (dtStatusFailed(GetModifiableTileAndPoly(curPolyRef, &curTile, &curPoly)))
				{// 获取当前种子的Tile和Poly
					continue;
				}

				uint32 LinkIdx = curPoly->firstLink;
				while (LinkIdx != DT_NULL_LINK)
				{// 需同时考虑内连接和外连接
					const dtLink& Link = navMesh->getLink(curTile, LinkIdx);
					LinkIdx = Link.next;
					const dtPolyRef neighborPolyRef = Link.ref;

					const dtMeshTile* NeiTile = nullptr;
					const dtPoly* NeiPoly = nullptr;
					if (dtStatusFailed(navMesh->getTileAndPolyByRef(neighborPolyRef, &NeiTile, &NeiPoly)))
						continue;
					if (NeiPoly->getType() != DT_POLYTYPE_GROUND)
						continue;

					if (neighborPolyRef && !TmpPolyRefToRegionID.Contains(neighborPolyRef))
					{
						TmpPolyRefToRegionID.Add(neighborPolyRef, CurrentRegionId);
						++CurrentPolyNum;
						Q.Enqueue(neighborPolyRef);
					}
				}
			}
			if (CurrentPolyNum > MaxPolyNumForRegion)
			{
				MaxPolyNumForRegion = CurrentPolyNum;
				TmpMainRegionID = CurrentRegionId;
			}
			
			++CurrentRegionId;
			CurrentPolyNum = 0;
		}
		if (CacheRegionIDForTiles.Num() == 1)
		{
			TmpTileRefToRegionID.Add(TileRef, CacheRegionIDForTiles[0]);
		}
	}

	// 遍历标记Actor，获取主导航面和临时导航面标记
	for (TActorIterator<ANeonNavMarkerActor> It(GetWorld()); It; ++It)
	{
		ANeonNavMarkerActor* NavMarker = *It;
		if (NavMarker && NavMarker->IsValidLowLevel())
		{
			const FVector& NavMarkerLocation = NavMarker->GetActorLocation();
			dtPolyRef OutPolyRef;
			if (GetPolyRefAtLocation(NavMarkerLocation, OutPolyRef))
			{
				if (uint32* pRegionID = TmpPolyRefToRegionID.Find(OutPolyRef))
				{
					switch (NavMarker->NavigationRegionType)
					{
					case ENeonNavigationRegionType::Main:
					{
						// NOTE: Keep the first Main marker to avoid silent overrides across multiple markers.
						if (MainRegionID == 0 || MainRegionID == *pRegionID)
						{
							MainRegionID = *pRegionID;
						}
						else
						{
							UE_LOG(LogNeonNavigation, Warning,
								TEXT("%s Multiple Main markers found. Keep RegionID %u, ignore RegionID %u."),
								*GetName(), MainRegionID, *pRegionID);
						}
					}
					break;
					case ENeonNavigationRegionType::Temp:
					{
						if(!TempRegionIDs.Contains(*pRegionID))
							TempRegionIDs.Add(*pRegionID);
					}
					break;
					default:
						break;
					}
				}
			}
		}
	}

	// 如果没有找到标记Actor，按最大导航面作为主导航面
	if (MainRegionID == 0)
	{
		MainRegionID = TmpMainRegionID;
	}
	if (TempRegionIDs.Contains(MainRegionID))
	{
		UE_LOG(LogNeonNavigation, Warning, TEXT("%s TempRegionIDs contain MainRegionID!"), *GetName());
		TempRegionIDs.Remove(MainRegionID);
	}
	
	// 数据存储，不用存储主导航数据，其他数据可以先按Tile存储，如果Tile内不连续，再进一步用PolyRef存储
	for (int it = 0; it < navMesh->m_maxTiles; it++)
	{// 先遍历每个Tile
		dtMeshTile* tile = &navMesh->m_tiles[it];
		if (tile == 0 || tile->header == 0)
			continue;

		// 先看Tile是否是完整数据
		const dtTileRef TileRef = navMesh->getTileRef(tile);
		if (uint32* pRegionID = TmpTileRefToRegionID.Find(TileRef))
		{
			if (*pRegionID != MainRegionID)
			{
				TArray<FCustomPolyRegionData>& PolyRegionDatas = CustomPolyRegionDatas.FindOrAdd(FCustomHeaderData(tile->header->x, tile->header->y, tile->header->layer));
				PolyRegionDatas.Add(FCustomPolyRegionData(MAX_uint16, *pRegionID)); // 如果加入了MAX_uint16表示整个Tile下所有的Poly都是属于这个区域ID
			}
			continue;
		}

		// 排查Tile中单个Poly是否是否属于主导航面
		const int32 NumPolys = tile->header->polyCount;
		const dtPolyRef base = navMesh->getPolyRefBase(tile);
		TArray<FCustomPolyRegionData> TmpPolyRegionDatas;
		for (int polyIdx = 0; polyIdx < tile->header->polyCount; ++polyIdx)
		{
			//const dtPolyRef polyRef = base | (dtPolyRef)polyIdx;
			const dtPolyRef polyRef = navMesh->encodePolyId(tile->salt, it, polyIdx);
			if (uint32* pRegionID = TmpPolyRefToRegionID.Find(polyRef))
			{// 已经分过区域
				if (*pRegionID != MainRegionID)
				{
					//PolyRefToRegionID.Add(polyRef, *pRegionID);
					TmpPolyRegionDatas.Add(FCustomPolyRegionData(polyIdx, *pRegionID));
				}
			}
		}
		if (TmpPolyRegionDatas.Num() > 0)
		{
			CustomPolyRegionDatas.Add(FCustomHeaderData(tile->header->x, tile->header->y, tile->header->layer), TmpPolyRegionDatas);
		}
	}

	if(MainRegionID != 0)
		bCustomDataValid = true;

	if (bCustomDataValid)
	{
		SaveCustomData();
	}
	else
	{// 清理旧的缓存数据
		SerializedCustomData.Empty();
	}
}

void ANeonRecastNavMesh::ClearNavigationRegionData()
{
	bCustomDataValid = false;
	MainRegionID = 0;
	TempRegionIDs.Reset();
	SerializedCustomData.Empty();
	CustomPolyRegionDatas.Reset();
	UE_LOG(LogNeonNavigation, Log, TEXT("%s ClearNavigationRegionData"), *GetName());
}

bool ANeonRecastNavMesh::GetPolyRefAtLocation(const FVector& WorldLocation, dtPolyRef& OutPolyRef) const
{
	const FVector Extent(100.f, 100.f, 200.f);
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSys)
	{
		UE_LOG(LogNeonNavigation, Warning, TEXT("%s GetPolyRefAtLocation Failed! NavSys is null!"), *GetName());
		return false;
	}
	FNavLocation NavLoc;
	const bool bProjected = NavSys->ProjectPointToNavigation(WorldLocation, NavLoc, Extent, this);
	if (!bProjected)
	{
		// 该点附近投影不到导航
		UE_LOG(LogNeonNavigation, Warning, TEXT("%s GetPolyRefAtLocation Failed! bProjected false! WorldLocation:%s"), *GetName(), *WorldLocation.ToCompactString());
		return false;
	}

	// NavLoc.NodeRef 就是 poly ref（dtPolyRef）
	OutPolyRef = NavLoc.NodeRef;
	return true;
}

void ANeonRecastNavMesh::SaveCustomData()
{
	SerializedCustomData.Empty();

	// 创建内存写入器
	FMemoryWriter Writer(SerializedCustomData, true);
	Writer.UsingCustomVersion(FNeonRecastNavigationVersion::GUID);

	// 写入魔数标识
	uint32 MagicNumber = 0x4E454F4E;
	Writer << MagicNumber;

	// 写入版本
	int32 Version = FNeonRecastNavigationVersion::LatestVersion;
	Writer << Version;

	// 写入主区域ID
	Writer << MainRegionID;

	// 写入数据计数（用于验证）
	int32 PolyRegionDataCount = CustomPolyRegionDatas.Num();
	int32 TempRegionCount = TempRegionIDs.Num();
	Writer << PolyRegionDataCount;
	Writer << TempRegionCount;

	// 写入实际数据
	Writer << CustomPolyRegionDatas;
	Writer << TempRegionIDs;

	UE_LOG(LogNeonNavigation, Log,
		TEXT("%s Saved custom data: %d bytes, MainRegionID is %d, %d poly mappings, %d temp region."),
		*GetName(), SerializedCustomData.Num(), MainRegionID, PolyRegionDataCount, TempRegionCount);
}

void ANeonRecastNavMesh::LoadCustomData()
{
	//ClearNavigationRegionData();

	if (SerializedCustomData.Num() == 0)
	{
		UE_LOG(LogNeonNavigation, Log, TEXT("%s No serialized custom data found"), *GetName());
		bCustomDataValid = false;
		return;
	}

	// 创建内存读取器
	FMemoryReader Reader(SerializedCustomData, true);
	Reader.UsingCustomVersion(FNeonRecastNavigationVersion::GUID);

	// 验证魔数
	uint32 MagicNumber = 0;
	Reader << MagicNumber;

	if (MagicNumber != 0x4E454F4E)
	{
		UE_LOG(LogNeonNavigation, Error,
			TEXT("%s Invalid custom data magic number: 0x%X, expected 0x4E454F4E"),
			*GetName(), MagicNumber);
		bCustomDataValid = false;
		return;
	}

	// 读取版本
	int32 Version = 0;
	Reader << Version;

	if (Version < FNeonRecastNavigationVersion::AddedRegionData)
	{
		UE_LOG(LogNeonNavigation, Warning,
			TEXT("%s Custom data version too old: %d"), *GetName(), Version);
		bCustomDataValid = false;
		return;
	}

	// 读取主区域ID
	Reader << MainRegionID;

	// 读取数据计数
	int32 PolyRegionDataCount = 0;
	int32 TempRegionCount = 0;
	Reader << PolyRegionDataCount;
	Reader << TempRegionCount;

	// 读取实际数据
	Reader << CustomPolyRegionDatas;
	Reader << TempRegionIDs;

	// 验证数据完整性
	bool bDataValid = true;

	if (CustomPolyRegionDatas.Num() != PolyRegionDataCount)
	{
		UE_LOG(LogNeonNavigation, Warning,
			TEXT("%s CustomPolyToRegionID count mismatch: expected %d, got %d"),
			*GetName(), PolyRegionDataCount, CustomPolyRegionDatas.Num());
		bDataValid = false;
	}

	if (TempRegionIDs.Num() != TempRegionCount)
	{
		UE_LOG(LogNeonNavigation, Warning,
			TEXT("%s TempRegionIDs count mismatch: expected %d, got %d"),
			*GetName(), TempRegionCount, TempRegionIDs.Num());
		bDataValid = false;
	}

	bCustomDataValid = bDataValid;
	if (bDataValid)
	{
		UE_LOG(LogNeonNavigation, Log,
			TEXT("%s Loaded custom data: MainRegionID is %d, %d poly mappings, %d temp regions"),
			*GetName(), MainRegionID, CustomPolyRegionDatas.Num(), TempRegionIDs.Num());
	}
	else
	{
		CustomPolyRegionDatas.Reset();
		TempRegionIDs.Reset();
		UE_LOG(LogNeonNavigation, Error, TEXT("%s Loaded custom data DataValid Failed!, Clear Invalid Data."), *GetName());
	}
}

bool ANeonRecastNavMesh::IsPolyInMainRegion(const dtPolyRef& PolyRef) const
{
	// NOTE: When region data is invalid, return false to avoid false positives.
	if (!bCustomDataValid || MainRegionID == 0)
	{
		return false;
	}
	const int32 RegionID = GetRegionIDFromPolyRef(PolyRef);
	return RegionID > 0 && RegionID == (int32)MainRegionID;
}

bool ANeonRecastNavMesh::IsPolyInTempRegion(const dtPolyRef& PolyRef) const
{
	// NOTE: When region data is invalid, return false to avoid false positives.
	if (!bCustomDataValid)
	{
		return false;
	}
	const int32 RegionID = GetRegionIDFromPolyRef(PolyRef);
	return RegionID > 0 && TempRegionIDs.Contains((uint32)RegionID);
}

bool ANeonRecastNavMesh::IsLocationInMainRegion(const FVector& WorldLocation) const
{
	dtPolyRef PolyRef = 0;
	if (!GetPolyRefAtLocation(WorldLocation, PolyRef))
	{
		return false;
	}
	return IsPolyInMainRegion(PolyRef);
}

bool ANeonRecastNavMesh::IsLocationInTempRegion(const FVector& WorldLocation) const
{
	dtPolyRef PolyRef = 0;
	if (!GetPolyRefAtLocation(WorldLocation, PolyRef))
	{
		return false;
	}
	return IsPolyInTempRegion(PolyRef);
}

bool ANeonRecastNavMesh::ProjectPointToNavMeshWithRegionFilter(const FVector& Point, FNavLocation& OutLocation, const FVector& Extent,
	FSharedConstNavQueryFilter Filter, const UObject* Querier, bool bFilterByMainRegion, bool bAllowTempRegion) const
{
	// NOTE: 如果不需要 Region 过滤或数据无效，直接走引擎 ProjectPoint 保持一致行为。
	if (!bFilterByMainRegion || !IsRegionDataValid())
	{
		return ProjectPoint(Point, OutLocation, Extent, Filter, Querier);
	}

	// NOTE: 引擎 ProjectPoint 只返回最近 poly；当最近 poly 不在主 Region 时会误判失败，这里改为枚举范围内 poly 再取最近允许 poly。
	const FVector QueryExtent = (Extent != INVALID_NAVEXTENT) ? Extent : GetConfig().DefaultQueryExtent;
	const FVector ModifiedExtent = GetModifiedQueryExtent(QueryExtent);

	const FBox QueryBox(Point - ModifiedExtent, Point + ModifiedExtent);
	TArray<FNavPoly> Polys;
	GetPolysInBox(QueryBox, Polys, Filter, Querier);

	double BestDistSq = TNumericLimits<double>::Max();
	FVector BestPoint = FVector::ZeroVector;
	dtPolyRef BestPolyRef = 0;

	for (const FNavPoly& Poly : Polys)
	{
		if (!IsPolyAllowedByRegion(Poly.Ref, bFilterByMainRegion, bAllowTempRegion))
		{
			continue;
		}

		FVector ClosestPoint = FVector::ZeroVector;
		if (!GetClosestPointOnPoly(Poly.Ref, Point, ClosestPoint))
		{
			continue;
		}

		const FVector Delta = ClosestPoint - Point;
		if (FMath::Abs(Delta.X) > ModifiedExtent.X || FMath::Abs(Delta.Y) > ModifiedExtent.Y || FMath::Abs(Delta.Z) > ModifiedExtent.Z)
		{
			continue;
		}

		const double DistSq = Delta.SizeSquared();
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestPoint = ClosestPoint;
			BestPolyRef = Poly.Ref;
		}
	}

	if (BestPolyRef != 0)
	{
		OutLocation = FNavLocation(BestPoint, BestPolyRef);
		return true;
	}

	return false;
}

bool ANeonRecastNavMesh::GetRandomReachablePointInRadiusWithRegionFilter(const FVector& Origin, float Radius, FNavLocation& OutResult,
	FSharedConstNavQueryFilter Filter, const UObject* Querier, bool bFilterByMainRegion, bool bAllowTempRegion) const
{
	// NOTE: Region 过滤关闭或数据无效时，直接使用引擎逻辑。
	if (!bFilterByMainRegion || !IsRegionDataValid())
	{
		return Super::GetRandomReachablePointInRadius(Origin, Radius, OutResult, Filter, Querier);
	}

	if (Radius < 0.f)
	{
		return false;
	}

	TArray<NavNodeRef> FoundPolys;
	if (!GetPolysWithinPathingDistance(Origin, Radius, FoundPolys, Filter, Querier) || FoundPolys.IsEmpty())
	{
		return false;
	}

	TArray<NavNodeRef> AllowedPolys;
	AllowedPolys.Reserve(FoundPolys.Num());
	for (NavNodeRef PolyRef : FoundPolys)
	{
		if (IsPolyAllowedByRegion(PolyRef, bFilterByMainRegion, bAllowTempRegion))
		{
			AllowedPolys.Add(PolyRef);
		}
	}

	while (AllowedPolys.Num() > 0)
	{
		const int32 RandomIndex = FMath::RandHelper(AllowedPolys.Num());
		const NavNodeRef PolyRef = AllowedPolys[RandomIndex];

		FVector PointOnPoly = FVector::ZeroVector;
		if (GetRandomPointInPoly(PolyRef, PointOnPoly))
		{
			OutResult = FNavLocation(PointOnPoly, PolyRef);
			return true;
		}

		AllowedPolys.RemoveAtSwap(RandomIndex, EAllowShrinking::No);
	}

	return false;
}

bool ANeonRecastNavMesh::GetRandomPointInNavigableRadiusWithRegionFilter(const FVector& Origin, float Radius, FNavLocation& OutResult,
	FSharedConstNavQueryFilter Filter, const UObject* Querier, bool bFilterByMainRegion, bool bAllowTempRegion) const
{
	// NOTE: Region 过滤关闭或数据无效时，直接使用引擎逻辑。
	if (!bFilterByMainRegion || !IsRegionDataValid())
	{
		return Super::GetRandomPointInNavigableRadius(Origin, Radius, OutResult, Filter, Querier);
	}

	const FVector ProjectionExtent(NavDataConfig.DefaultQueryExtent.X, NavDataConfig.DefaultQueryExtent.Y, BIG_NUMBER);
	OutResult = FNavLocation(FNavigationSystem::InvalidLocation);

	const FVector::FReal RandomAngle = 2.f * PI * FMath::FRand();
	const FVector::FReal U = FMath::FRand() + FMath::FRand();
	const FVector::FReal RandomRadius = Radius * (U > 1 ? 2.f - U : U);
	const FVector RandomOffset(FMath::Cos(RandomAngle) * RandomRadius, FMath::Sin(RandomAngle) * RandomRadius, 0);
	const FVector RandomLocationInRadius = Origin + RandomOffset;

	// NOTE: 先沿用引擎投射逻辑，但对结果做 Region 校验。
	if (ProjectPointToNavMeshWithRegionFilter(RandomLocationInRadius, OutResult, ProjectionExtent, Filter, Querier, bFilterByMainRegion, bAllowTempRegion))
	{
		return true;
	}

	// NOTE: 若投射失败或不在目标 Region，则退化为 poly 列表筛选。
	const FVector::FReal RadiusSq = FMath::Square(Radius);
	TArray<FNavPoly> Polys;
	// 如果当前关卡垂直复杂度极高（如多层建筑），可能需要关注其性能表现。不过目前逻辑与引擎原生 Fallback 对齐，风险受控
	const FVector FallbackExtent(Radius, Radius, HALF_WORLD_MAX);
	const FVector BoxOrigin(Origin.X, Origin.Y, 0.f);
	const FBox Box(BoxOrigin - FallbackExtent, BoxOrigin + FallbackExtent);
	GetPolysInBox(Box, Polys, Filter, Querier);

	while (Polys.Num() > 0)
	{
		const int32 RandomIndex = FMath::RandHelper(Polys.Num());
		const FNavPoly& Poly = Polys[RandomIndex];

		if (!IsPolyAllowedByRegion(Poly.Ref, bFilterByMainRegion, bAllowTempRegion))
		{
			Polys.RemoveAtSwap(RandomIndex, EAllowShrinking::No);
			continue;
		}

		FVector PointOnPoly(0);
		if (GetClosestPointOnPoly(Poly.Ref, Origin, PointOnPoly)
			&& FVector::DistSquared(PointOnPoly, Origin) < RadiusSq)
		{
			OutResult = FNavLocation(PointOnPoly, Poly.Ref);
			break;
		}

		Polys.RemoveAtSwap(RandomIndex, EAllowShrinking::No);
	}

	return OutResult.HasNodeRef();
}

bool ANeonRecastNavMesh::SamplePoints(const FNeonNavPointSamplingParams& Params, TArray<FNavLocation>& OutPoints,
	const TArray<FVector>* ExistingPoints, const FNeonNavSamplePredicate* ExtraPredicate, FNeonNavPointSamplingStats* OutStats) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonAI.Delivery.PointGen.NavMesh.SamplePoints"));
	QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIDelivery_PointGen_SamplePoints);

	FNeonNavPointSamplingStats LocalStats;
	const int32 RequiredAddCount = FMath::Max(0, Params.TargetCount);
	if (RequiredAddCount <= 0)
	{
		if (OutStats)
		{
			*OutStats = LocalStats;
		}
		return true;
	}

	const float MaxRadius = FMath::Max(0.f, Params.MaxRadius);
	if (MaxRadius <= 0.f)
	{
		if (OutStats)
		{
			*OutStats = LocalStats;
		}
		return false;
	}

	const float MinRadius = FMath::Clamp(Params.MinRadius, 0.f, MaxRadius);
	const float MinRadiusSq = FMath::Square(MinRadius);
	const float MaxRadiusSq = FMath::Square(MaxRadius);
	const float MinSpacingSq = FMath::Square(FMath::Max(0.f, Params.MinSpacing));
	const int32 MaxAttempts = FMath::Max(RequiredAddCount, Params.MaxSampleAttempts);
	const int32 MaxPolyCandidateCount = FMath::Max(1, Params.MaxPolyCandidateCount);
	const int32 InitialOutCount = OutPoints.Num();

	const float QueryHalfHeight = FMath::Max(200.f, GetConfig().DefaultQueryExtent.Z * 2.f);
	const FVector QueryExtent(MaxRadius, MaxRadius, QueryHalfHeight);
	const FBox QueryBox(Params.Origin - QueryExtent, Params.Origin + QueryExtent);
	TArray<FNavPoly> Polys;
	GetPolysInBox(QueryBox, Polys, Params.Filter, Params.Querier);

	TArray<NavNodeRef> AllowedPolys;
	AllowedPolys.Reserve(Polys.Num());
	for (const FNavPoly& Poly : Polys)
	{
		if (!IsPolyAllowedByRegion(Poly.Ref, Params.bFilterByMainRegion, Params.bAllowTempRegion))
		{
			++LocalStats.RejectByRegion;
			continue;
		}
		AllowedPolys.Add(Poly.Ref);
	}

	if (AllowedPolys.IsEmpty())
	{
		if (OutStats)
		{
			*OutStats = LocalStats;
		}
		return false;
	}

	Algo::RandomShuffle(AllowedPolys);
	if (AllowedPolys.Num() > MaxPolyCandidateCount)
	{
		AllowedPolys.SetNum(MaxPolyCandidateCount, EAllowShrinking::No);
	}
	LocalStats.PolyCandidates = AllowedPolys.Num();

	const auto IsTooCloseToExisting = [&OutPoints, ExistingPoints, MinSpacingSq](const FVector& Candidate) -> bool
	{
		if (MinSpacingSq <= 0.f)
		{
			return false;
		}

		if (ExistingPoints)
		{
			for (const FVector& Existing : *ExistingPoints)
			{
				if (FVector::DistSquared(Candidate, Existing) < MinSpacingSq)
				{
					return true;
				}
			}
		}

		for (const FNavLocation& Existing : OutPoints)
		{
			if (FVector::DistSquared(Candidate, Existing.Location) < MinSpacingSq)
			{
				return true;
			}
		}
		return false;
	};

	while (AllowedPolys.Num() > 0 && LocalStats.Attempts < MaxAttempts && (OutPoints.Num() - InitialOutCount) < RequiredAddCount)
	{
		++LocalStats.Attempts;
		const int32 RandomPolyIndex = FMath::RandHelper(AllowedPolys.Num());
		const NavNodeRef PolyRef = AllowedPolys[RandomPolyIndex];

		FVector CandidatePoint = FVector::ZeroVector;
		if (!GetRandomPointInPoly(PolyRef, CandidatePoint))
		{
			AllowedPolys.RemoveAtSwap(RandomPolyIndex, EAllowShrinking::No);
			continue;
		}

		const float DistToOriginSq2D = FVector::DistSquared2D(CandidatePoint, Params.Origin);
		if (DistToOriginSq2D < MinRadiusSq || DistToOriginSq2D > MaxRadiusSq)
		{
			++LocalStats.RejectByRadius;
			continue;
		}

		if (IsTooCloseToExisting(CandidatePoint))
		{
			++LocalStats.RejectBySpacing;
			continue;
		}

		if (Params.bRequireReachableFromOrigin)
		{
			FVector HitLocation = FAISystem::InvalidLocation;
			if (Raycast(Params.Origin, CandidatePoint, HitLocation, Params.Filter, Params.Querier))
			{
				++LocalStats.RejectByReachability;
				continue;
			}
		}

		FNavLocation CandidateLocation(CandidatePoint, PolyRef);
		if (ExtraPredicate && !ExtraPredicate->Execute(CandidateLocation))
		{
			++LocalStats.RejectByPredicate;
			continue;
		}

		OutPoints.Add(CandidateLocation);
		++LocalStats.Accepted;
	}

	if (OutStats)
	{
		*OutStats = LocalStats;
	}
	return (OutPoints.Num() - InitialOutCount) >= RequiredAddCount;
}

int32 ANeonRecastNavMesh::GetRegionIDFromPolyRef(const dtPolyRef& PolyRef) const
{
	const dtNavMesh* DetourNavMesh = GetRecastMesh();
	if (!DetourNavMesh)
		return -1;

	const dtMeshTile* OutTile = nullptr;
	const dtPoly* OutPoly = nullptr;

	// 解码 PolyRef
	unsigned int Salt = 0;
	unsigned int TileIndex = 0;
	unsigned int PolyIndex = 0;

	DetourNavMesh->decodePolyId(PolyRef, Salt, TileIndex, PolyIndex);
	// 通过 TileIndex 获取 Tile
	const dtMeshTile* TargetTile = DetourNavMesh->getTile((int)TileIndex);
	if (TargetTile == nullptr || TargetTile->header == nullptr)
		return -1;

	// 获取该 Tile 中的 Poly
	if (PolyIndex >= (unsigned int)TargetTile->header->polyCount)
		return -1;
	const dtPoly* Poly = &TargetTile->polys[PolyIndex];
	if(Poly == nullptr)
		return -1;

	FCustomHeaderData SearchKey(TargetTile->header->x, TargetTile->header->y, TargetTile->header->layer);
	// 查找该 Key 在 Map 中的内部 ID
	//FSetElementId ElementId = CustomPolyRegionDatas.FindId(SearchKey);

	if (const TArray<FCustomPolyRegionData>* pPolyRegionDatas = CustomPolyRegionDatas.Find(SearchKey))
	{
		const TArray<FCustomPolyRegionData>& PolyRegionDatas = *pPolyRegionDatas;
		if (PolyRegionDatas.Num() == 1 && PolyRegionDatas[0].PolyIndex == MAX_uint16)
		{
			return PolyRegionDatas[0].RegionID;
		}
		else if (const FCustomPolyRegionData* pCustomPolyRegionData = PolyRegionDatas.FindByKey((uint16)(PolyIndex)))
		{
			return pCustomPolyRegionData->RegionID;
		}
		else
		{
			return MainRegionID;
		}
	}
	else
	{
		return MainRegionID;
	}
}

bool ANeonRecastNavMesh::IsPolyAllowedByRegion(const dtPolyRef& PolyRef, bool bFilterByMainRegion, bool bAllowTempRegion) const
{
	if (!bFilterByMainRegion)
	{
		return true;
	}

	// NOTE: Region 数据无效时不要强制过滤，避免影响可用性。
	if (!bCustomDataValid)
	{
		return true;
	}

	if (IsPolyInMainRegion(PolyRef))
	{
		return true;
	}

	return bAllowTempRegion && IsPolyInTempRegion(PolyRef);
}

#if WITH_EDITOR
FColor ANeonRecastNavMesh::GetColorForRegion(uint32 RegionID)
{
	if(RegionID == MainRegionID)
		return FColor::Red;
	if(TempRegionIDs.Contains(RegionID))
		return FColor::Black;

	if (RegionColorMap.Contains(RegionID)) 
		return RegionColorMap[RegionID];

	// 生成伪随机但固定的颜色
	FRandomStream Stream(RegionID);
	FColor NewColor = FColor(Stream.RandRange(50, 255), Stream.RandRange(50, 255), Stream.RandRange(50, 255));
	RegionColorMap.Add(RegionID, NewColor);
	return NewColor;
}

void ANeonRecastNavMesh::DrawDebug()
{
	if(!bShowRegionID && !bShowEdgePoly)
		return;
	if(bShowRegionID && MainRegionID <= 0)
		return;

	const dtNavMesh* DetourMesh = GetRecastMesh();
	if (!DetourMesh)
		return;

	FVector ViewLocation;
	FRotator ViewRotation;

	bool HasSpecifyViewActor = false;
	if (!SpecifyViewActor.IsNull() && SpecifyViewActor.IsValid())
	{
		if (AActor* ViewActor = SpecifyViewActor.Get())
		{
			ViewLocation = ViewActor->GetActorLocation();
			ViewRotation = ViewActor->GetActorRotation();
			HasSpecifyViewActor = true;
		}
	}

	if (!HasSpecifyViewActor)
	{
		// 获取摄像机位置（兼容编辑器和运行模式）
		if (GIsEditor && !GetWorld()->IsGameWorld())
		{
			FEditorViewportClient* Client = (FEditorViewportClient*)GEditor->GetActiveViewport()->GetClient();
			if (Client)
			{
				ViewLocation = Client->GetViewLocation();
			}
		}
		else if (GetWorld()->GetFirstPlayerController())
		{
			GetWorld()->GetFirstPlayerController()->GetPlayerViewPoint(ViewLocation, ViewRotation);
		}
	}

	FBox QueryBox(ViewLocation - FVector(DebugDrawDistance), ViewLocation + FVector(DebugDrawDistance));
	TArray<FNavPoly> ViewPolys;

	// 获取范围内的多边形
	GetPolysInBox(QueryBox, ViewPolys);
	for (const FNavPoly& ViewPoly : ViewPolys)
	{
		if(bShowRegionID)
			DrawRegionID(ViewPoly);
		if(bShowEdgePoly)
			DrawEdgePoly(ViewPoly);
	}	
}

void ANeonRecastNavMesh::DrawRegionID(const FNavPoly& ViewPoly)
{
	uint32 RegionID = GetRegionIDFromPolyRef(ViewPoly.Ref);
	if (RegionID >= 0)
	{
		DrawDebugPoint(GetWorld(), ViewPoly.Center, 25.0f, GetColorForRegion(RegionID), false, 0.0f, 0);
	}
}

void ANeonRecastNavMesh::DrawEdgePoly(const FNavPoly& ViewPoly)
{
	const dtNavMesh* DetourNavMesh = GetRecastMesh();
	if (!DetourNavMesh)
		return;

	const dtMeshTile* OutTile = nullptr;
	const dtPoly* OutPoly = nullptr;
	if (dtStatusSucceed(DetourNavMesh->getTileAndPolyByRef(ViewPoly.Ref, &OutTile, &OutPoly)) && OutTile != nullptr && OutPoly != nullptr)
	{
		// 只处理带有我们自定义边缘标志的多边形
		if (OutPoly->flags & POLYFLAGS_EDGE_EXTRA_COST)
		{
			// 寻找该多边形中具体的边界边
			for (int k = 0, l = (int)OutPoly->vertCount - 1; k < (int)OutPoly->vertCount; l = k++)
			{
				// 如果邻居索引为 0，说明这一条边 [l] -> [k] 是边界
				if (OutPoly->neis[l] == 0)
				{
					// 获取顶点索引
					const dtReal* va = &OutTile->verts[OutPoly->verts[l] * 3];
					const dtReal* vb = &OutTile->verts[OutPoly->verts[k] * 3];

					// 转换为虚幻世界坐标
					FVector WorldA = Recast2UnrealPoint(va);
					FVector WorldB = Recast2UnrealPoint(vb);

					// 加上一点点向上偏移，防止线段与地面重叠导致闪烁
					FVector Offset(0, 0, 5.0f);

					// 6. 绘制线段
					DrawDebugLine(
						GetWorld(),
						WorldA + Offset,
						WorldB + Offset,
						FColor::Red,
						false,
						0,
						0,
						10.0f
					);
				}
			}
		}
	}
}

void ANeonRecastNavMesh::BuildNavigationRegionData()
{
	GenerateConnectedNavRegions();
}

void ANeonRecastNavMesh::ClearRegionData()
{
	ClearNavigationRegionData();
}

#endif
