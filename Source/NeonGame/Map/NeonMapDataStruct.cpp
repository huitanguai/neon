#include "NeonMapDataStruct.h"

#include "NeonMapComponent.h"

void FNeonMapExploredCellList::PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize)
{
}

void FNeonMapExploredCellList::PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize)
{
	if (Owner == nullptr) return;
	
	for (auto Index : AddedIndices)
	{
		Owner->SetGridExplored(Items[Index].CellIndex);
	}
}

void FNeonMapExploredCellList::PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize)
{
}
