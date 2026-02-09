// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NavMesh/RecastNavMesh.h"
#include "Detour/DetourStatus.h"
#include "Detour/DetourNavMesh.h"
#include "Misc/Guid.h"
#include "NeonRecastNavMesh.generated.h"

NEONGAME_API DECLARE_LOG_CATEGORY_EXTERN(LogNeonNavigation, Log, All);

DECLARE_DELEGATE_RetVal_OneParam(bool, FNeonNavSamplePredicate, const FNavLocation&);

struct FNeonNavPointSamplingParams
{
	FVector Origin = FVector::ZeroVector;
	float MinRadius = 0.f;
	float MaxRadius = 0.f;
	int32 TargetCount = 1;
	float MinSpacing = 0.f;
	int32 MaxSampleAttempts = 32;
	int32 MaxPolyCandidateCount = 256;
	bool bRequireReachableFromOrigin = false;
	FSharedConstNavQueryFilter Filter = nullptr;
	const UObject* Querier = nullptr;
	bool bFilterByMainRegion = true;
	bool bAllowTempRegion = false;
};

struct FNeonNavPointSamplingStats
{
	int32 PolyCandidates = 0;
	int32 Attempts = 0;
	int32 Accepted = 0;
	int32 RejectByRadius = 0;
	int32 RejectBySpacing = 0;
	int32 RejectByRegion = 0;
	int32 RejectByReachability = 0;
	int32 RejectByPredicate = 0;

	void Append(const FNeonNavPointSamplingStats& Other)
	{
		PolyCandidates += Other.PolyCandidates;
		Attempts += Other.Attempts;
		Accepted += Other.Accepted;
		RejectByRadius += Other.RejectByRadius;
		RejectBySpacing += Other.RejectBySpacing;
		RejectByRegion += Other.RejectByRegion;
		RejectByReachability += Other.RejectByReachability;
		RejectByPredicate += Other.RejectByPredicate;
	}
};

struct FNeonRecastNavigationVersion
{
	static const FGuid GUID;

	enum Type : int32
	{
		BeforeCustomVersionWasAdded = 0,
		// 添加PolyRefToRegionID和RegionIDs
		AddedRegionData = 1,

		// 未来可能的版本
		// AddedNewFeature = 2,

		// -----<新版本应添加在此之上>-----
		VersionPlusOne,
		LatestVersion = VersionPlusOne - 1
	};
};

// 自定义Poly信息，如果整个Tile中所有Poly都是同一个区域id，则不用存储每个Poly索引，直接默认置空，减少内存
struct FCustomHeaderData
{
	FCustomHeaderData()
	{
		TileX = 0;
		TileY = 0;
		TileLayer = 0;
	}
	FCustomHeaderData(int32 InTileX, int32 InTileY, int32 InTileLayer)
	{
		TileX = InTileX;
		TileY = InTileY;
		TileLayer = InTileLayer;
		
	}

	int32 TileX = 0;
	int32 TileY = 0;
	uint16 TileLayer = 0;
	// 相等性比较运算符
	friend bool operator==(const FCustomHeaderData& Lhs, const FCustomHeaderData& Rhs)
	{
		return Lhs.TileX == Rhs.TileX && Lhs.TileY == Rhs.TileY && Lhs.TileLayer == Rhs.TileLayer;
	}

	// 不相等运算符（可选，但推荐）
	friend bool operator!=(const FCustomHeaderData& Lhs, const FCustomHeaderData& Rhs)
	{
		return !(Lhs == Rhs);
	}

	// 用于排序的比较（可选，如果需要有序容器）
	friend bool operator<(const FCustomHeaderData& Lhs, const FCustomHeaderData& Rhs)
	{
		if (Lhs.TileLayer != Rhs.TileLayer)
			// NOTE: Compare against Rhs to keep ordering correct for ordered containers.
			return Lhs.TileLayer < Rhs.TileLayer;
		else if (Lhs.TileX != Rhs.TileX)
			return Lhs.TileX < Rhs.TileX;
		return Lhs.TileY < Rhs.TileY;
	}

	// 添加序列化支持
	friend FArchive& operator<<(FArchive& Ar, FCustomHeaderData& Data)
	{
		// 序列化
		Ar << Data.TileX;
		Ar << Data.TileY;
		Ar << Data.TileLayer;
		return Ar;
	}

	// 更好的哈希组合（减少碰撞）
	friend uint32 GetTypeHash(const FCustomHeaderData& Data)
	{
		uint32 Hash = GetTypeHash(Data.TileX);
		Hash = HashCombine(Hash, GetTypeHash(Data.TileY));
		Hash = HashCombine(Hash, GetTypeHash(Data.TileLayer));
		return Hash;
	}
};

struct FCustomPolyRegionData
{
	FCustomPolyRegionData()
	{
		PolyIndex = 0;
		RegionID = 0;
	}
	FCustomPolyRegionData(uint16 InPolyIndex, uint32 InRegionID)
	{
		PolyIndex = InPolyIndex;
		RegionID = InRegionID;
	}
	uint16 PolyIndex = 0;
	uint32 RegionID = 0;

	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(const uint16& InPolyIndex) const
	{
		return InPolyIndex == PolyIndex;
	}

	friend FArchive& operator<<(FArchive& Ar, FCustomPolyRegionData& Data)
	{
		// 序列化
		Ar << Data.PolyIndex;
		Ar << Data.RegionID;
		return Ar;
	}
};


/**
 * [liuxinghun] 自定义导航数据，用于扩展引擎导航相关功能，如主导航块，飞行导航等
 */
UCLASS()
class NEONGAME_API ANeonRecastNavMesh : public ARecastNavMesh
{
	GENERATED_UCLASS_BODY()
public:
	// 导航数据构建完毕时添加一些自定义的数据
	virtual void OnNavMeshGenerationFinished() override;
	void GenerateConnectedNavRegions();
	// 清理缓存的导航区域数据
	void ClearNavigationRegionData();

	// Region 查询接口
	// NOTE: Expose region queries for AI sampling/path filters without touching internal maps.
	bool IsRegionDataValid() const { return bCustomDataValid; }
	uint32 GetMainRegionID() const { return MainRegionID; }
	bool IsPolyInMainRegion(const dtPolyRef& PolyRef) const;
	bool IsPolyInTempRegion(const dtPolyRef& PolyRef) const;
	bool IsLocationInMainRegion(const FVector& WorldLocation) const;
	bool IsLocationInTempRegion(const FVector& WorldLocation) const;

	// NOTE: 为了避免“先投射后过滤”导致找不到主导航面，补充基于 poly 的 Region 过滤查询。
	bool ProjectPointToNavMeshWithRegionFilter(const FVector& Point, FNavLocation& OutLocation, const FVector& Extent,
		FSharedConstNavQueryFilter Filter = nullptr, const UObject* Querier = nullptr,
		bool bFilterByMainRegion = true, bool bAllowTempRegion = false) const;
	bool GetRandomReachablePointInRadiusWithRegionFilter(const FVector& Origin, float Radius, FNavLocation& OutResult,
		FSharedConstNavQueryFilter Filter = nullptr, const UObject* Querier = nullptr,
		bool bFilterByMainRegion = true, bool bAllowTempRegion = false) const;
	bool GetRandomPointInNavigableRadiusWithRegionFilter(const FVector& Origin, float Radius, FNavLocation& OutResult,
		FSharedConstNavQueryFilter Filter = nullptr, const UObject* Querier = nullptr,
		bool bFilterByMainRegion = true, bool bAllowTempRegion = false) const;

	// NOTE: Delivery/Spawn 等选点链路统一使用的批量采样接口，避免重复“随机+投射”查询。
	bool SamplePoints(const FNeonNavPointSamplingParams& Params, TArray<FNavLocation>& OutPoints,
		const TArray<FVector>* ExistingPoints = nullptr, const FNeonNavSamplePredicate* ExtraPredicate = nullptr,
		FNeonNavPointSamplingStats* OutStats = nullptr) const;
protected:
	virtual void Serialize(FArchive& Ar) override;
	// 不重写Serialize
	virtual void PreSave(FObjectPreSaveContext SaveContext) override;
	virtual void PostLoad() override;

	dtStatus GetModifiableTileAndPoly(const dtPolyRef ref, dtMeshTile** tile, dtPoly** poly);

	// 根据位置点获取对应的PolyRef
	bool GetPolyRefAtLocation(const FVector& WorldLocation, dtPolyRef& OutPolyRef) const;

	UFUNCTION()
	void HandleNavGenFinished(ANavigationData* NavData);

	// 序列化辅助函数
	void SaveCustomData();
	void LoadCustomData();

protected:
	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override { return true; }

	// 根据PolyRef获取对应的RegionID，返回-1的话对应无效ID
	int32 GetRegionIDFromPolyRef(const dtPolyRef& PolyRef) const;
	// NOTE: Region 过滤工具函数，集中处理 Main/Temp 逻辑，便于后续维护。
	bool IsPolyAllowedByRegion(const dtPolyRef& PolyRef, bool bFilterByMainRegion, bool bAllowTempRegion) const;

	// 主区域ID，按策划需求默认只有1个，为0则表示没有数据
	uint32 MainRegionID = 0;
	// 临时区域ID
	TArray<uint32> TempRegionIDs;

	// 存储关键的导航标记数据，主要标记非导航面区域
	TMap<FCustomHeaderData, TArray<FCustomPolyRegionData>> CustomPolyRegionDatas;

	// 用于存储序列化到蓝图中后的数据
	UPROPERTY()
	TArray<uint8> SerializedCustomData;

	// 标记数据是否有效
	bool bCustomDataValid = false;

#pragma region DrawDebug

#if WITH_EDITORONLY_DATA
	// 是否显示区域 ID 调试信息
	UPROPERTY(EditAnywhere, Category = "Debug|Regions")
	bool bShowRegionID = false;

	// 是否显示边缘Poly信息(只绘制靠导航边界的线)
	UPROPERTY(EditAnywhere, Category = "Debug|Edge")
	bool bShowEdgePoly = false;

	// 绘制范围
	UPROPERTY(EditAnywhere, Category = "Debug")
	float DebugDrawDistance = 5000.0f;

	// 缓存每个区域的颜色，保证同一个 ID 颜色一致
	TMap<uint32, FColor> RegionColorMap;

	// 默认用当前视野位置，如果选择了某个场景Actor，则使用Actor的位置作为视野位置去绘制
	UPROPERTY(EditAnywhere, Category = "Debug")
	TSoftObjectPtr<AActor> SpecifyViewActor;
#endif

#if WITH_EDITOR
	FColor GetColorForRegion(uint32 RegionID);
	// 绘制Poly的区域ID
	void DrawRegionID(const FNavPoly& ViewPoly);
	// 绘制导航边缘的Poly
	void DrawEdgePoly(const FNavPoly& ViewPoly);
	// 编辑器下手动重新创建，便于调试
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Debug|Build")
	void BuildNavigationRegionData();

	// 编辑器下手动清理导航区域数据，便于调试
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Debug|Build")
	void ClearRegionData();

	void DrawDebug();
#endif

#pragma endregion
};
