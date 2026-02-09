#include "SkeletalMeshMaxInfluenceCheck.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"

void USkeletalMeshMaxInfluenceCheck::CheckVerticesExceedingFourInfluences(const USkeletalMesh* SkeletalMesh, int32 LODIndex, int32 MaxInfluence)
{
	const FSkeletalMeshRenderData* RenderData = SkeletalMesh->GetResourceForRendering();
	if (!RenderData || RenderData->LODRenderData.Num() <= LODIndex)
	{
		UE_LOG(LogTemp, Warning, TEXT("Invalid LODIndex or no render data"));
		return;
	}

	const FSkeletalMeshLODRenderData& LODRenderData = RenderData->LODRenderData[LODIndex];
	const FSkinWeightVertexBuffer* SkinWeightBuffer = LODRenderData.GetSkinWeightVertexBuffer();

	const int32 NumVertices = SkinWeightBuffer->GetNumVertices();
	int32 CountExceeded = 0;

	int32 ResultMaxInfluences = 0;
	
	for (int32 VertexIndex = 0; VertexIndex < NumVertices; ++VertexIndex)
	{
		FSkinWeightInfo WeightInfo = SkinWeightBuffer->GetVertexSkinWeights(VertexIndex);

		int32 InfluenceCount = 0;
		for (int32 i = 0; i < MAX_TOTAL_INFLUENCES; ++i)
		{
			if (WeightInfo.InfluenceWeights[i] > 0)
			{
				InfluenceCount++;
			}
		}
		if (InfluenceCount > ResultMaxInfluences)
		{
			ResultMaxInfluences = InfluenceCount;
		}
		
		if (InfluenceCount > MaxInfluence)
		{
			CountExceeded++;
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("\n Mesh LOD%i: \n    Max Influence: %i \n    Total vertices with influences > %i: %d"), LODIndex, ResultMaxInfluences, MaxInfluence, CountExceeded);
}