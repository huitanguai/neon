// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "NeonMapDataStruct.generated.h"


//元素状态
UENUM()
enum class ENeonMapSubjectState : uint8
{
	Hidden,
	Normal,
	Highlight,
	Complete,
};

//需要FastArray同步的任务数据
USTRUCT(Blueprintable)
struct FNeonMapTaskSubjectData : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	FGuid TaskGuid;

	UPROPERTY(BlueprintReadWrite)
	ENeonMapSubjectState State = ENeonMapSubjectState::Hidden;
	
	bool operator==(const FNeonMapTaskSubjectData& Other) const
	{
		return TaskGuid == Other.TaskGuid;
	}
};


USTRUCT(BlueprintType)
struct FNeonMapTaskSubjectDataList : public FFastArraySerializer
{
	GENERATED_USTRUCT_BODY()

	FNeonMapTaskSubjectDataList() = default;

	void MarkTaskSubjectDataDirty(const int32& Index)
	{
		MarkItemDirty(Items[Index]);
	}

	void MarkTaskSubjectDataListDirty()
	{
		MarkArrayDirty();
	}
	
	UPROPERTY(BlueprintReadWrite)
	TArray<FNeonMapTaskSubjectData>	Items;

	bool NetDeltaSerialize(FNetDeltaSerializeInfo & DeltaParms)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FNeonMapTaskSubjectData, FNeonMapTaskSubjectDataList>( Items, DeltaParms, *this );
	}
};

template<>
struct TStructOpsTypeTraits<FNeonMapTaskSubjectDataList> : public TStructOpsTypeTraitsBase2<FNeonMapTaskSubjectDataList>
{
	enum 
	{
		WithNetDeltaSerializer = true,
   };
};

USTRUCT(Blueprintable)
struct FNeonMapExploredCell : public FFastArraySerializerItem
{
	GENERATED_BODY()
	
	FNeonMapExploredCell() = default;
	FNeonMapExploredCell(int32 CellIndex)
		:CellIndex(CellIndex)
	{
	}

	UPROPERTY(BlueprintReadWrite)
	int32 CellIndex;
	
	bool operator==(const FNeonMapExploredCell& Other) const
	{
		return CellIndex == Other.CellIndex;
	}
};

USTRUCT(BlueprintType)
struct FNeonMapExploredCellList : public FFastArraySerializer
{
	GENERATED_USTRUCT_BODY()

	FNeonMapExploredCellList() = default;

	void MarkExploredCellDirty(const int32& Index)
	{
		MarkItemDirty(Items[Index]);
	}

	void MarkExploredCellListDirty()
	{
		MarkArrayDirty();
	}
	
	UPROPERTY(BlueprintReadWrite)
	TArray<FNeonMapExploredCell> Items;

	bool NetDeltaSerialize(FNetDeltaSerializeInfo & DeltaParms)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FNeonMapExploredCell, FNeonMapExploredCellList>( Items, DeltaParms, *this );
	}
	
	void PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize);
	void PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize);
	
	TObjectPtr<class UNeonMapComponent>	Owner = nullptr;
};

template<>
struct TStructOpsTypeTraits<FNeonMapExploredCellList> : public TStructOpsTypeTraitsBase2<FNeonMapExploredCellList>
{
	enum 
	{
		WithNetDeltaSerializer = true,
   };
};




