// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#include "MeshValidationCommon.h"

namespace MeshValidationCommon
{
	// ========== 静态网格体数据访问器实现 ==========

	FStaticMeshDataAccessor::FStaticMeshDataAccessor(UStaticMesh* StaticMesh)
		: LODResource(nullptr)
		, IndexBuffer(nullptr)
		, VertexBuffer(nullptr)
	{
		if (StaticMesh && StaticMesh->GetRenderData() && StaticMesh->GetRenderData()->LODResources.Num() > 0)
		{
			LODResource = &StaticMesh->GetRenderData()->LODResources[0];
			IndexBuffer = &LODResource->IndexBuffer;
			VertexBuffer = &LODResource->VertexBuffers.StaticMeshVertexBuffer;
		}
	}

	uint32 FStaticMeshDataAccessor::GetNumTriangles() const
	{
		return LODResource ? LODResource->GetNumTriangles() : 0;
	}

	uint32 FStaticMeshDataAccessor::GetNumVertices() const
	{
		return VertexBuffer ? VertexBuffer->GetNumVertices() : 0;
	}

	uint32 FStaticMeshDataAccessor::GetNumTexCoords() const
	{
		return VertexBuffer ? VertexBuffer->GetNumTexCoords() : 0;
	}

	uint32 FStaticMeshDataAccessor::GetIndexValue(uint32 Index) const
	{
		return IndexBuffer ? IndexBuffer->GetIndex(Index) : 0;
	}

	FVector2f FStaticMeshDataAccessor::GetVertexUV(uint32 VertexIndex, uint32 UVChannel) const
	{
		return VertexBuffer ? VertexBuffer->GetVertexUV(VertexIndex, UVChannel) : FVector2f::ZeroVector;
	}

	bool FStaticMeshDataAccessor::IsValid() const
	{
		return LODResource && IndexBuffer && VertexBuffer &&
			IndexBuffer->GetNumIndices() > 0 && VertexBuffer->GetNumVertices() > 0;
	}

	// ========== 骨骼网格体数据访问器实现 ==========

	FSkeletalMeshDataAccessor::FSkeletalMeshDataAccessor(USkeletalMesh* SkeletalMesh)
		: LODData(nullptr)
		, IndexBuffer(nullptr)
		, VertexBuffer(nullptr)
	{
		if (SkeletalMesh && SkeletalMesh->GetResourceForRendering())
		{
			FSkeletalMeshRenderData* RenderData = SkeletalMesh->GetResourceForRendering();
			if (RenderData && RenderData->LODRenderData.Num() > 0)
			{
				LODData = &RenderData->LODRenderData[0];
				IndexBuffer = LODData->MultiSizeIndexContainer.GetIndexBuffer();
				VertexBuffer = &LODData->StaticVertexBuffers.StaticMeshVertexBuffer;
			}
		}
	}

	uint32 FSkeletalMeshDataAccessor::GetNumTriangles() const
	{
		return IndexBuffer ? IndexBuffer->Num() / 3 : 0;
	}

	uint32 FSkeletalMeshDataAccessor::GetNumVertices() const
	{
		return LODData ? LODData->GetNumVertices() : 0;
	}

	uint32 FSkeletalMeshDataAccessor::GetNumTexCoords() const
	{
		return LODData ? LODData->GetNumTexCoords() : 0;
	}

	uint32 FSkeletalMeshDataAccessor::GetIndexValue(uint32 Index) const
	{
		return IndexBuffer ? IndexBuffer->Get(Index) : 0;
	}

	FVector2f FSkeletalMeshDataAccessor::GetVertexUV(uint32 VertexIndex, uint32 UVChannel) const
	{
		return VertexBuffer ? VertexBuffer->GetVertexUV(VertexIndex, UVChannel) : FVector2f::ZeroVector;
	}

	bool FSkeletalMeshDataAccessor::IsValid() const
	{
		return LODData && IndexBuffer && VertexBuffer &&
			IndexBuffer->Num() > 0 && LODData->GetNumVertices() > 0;
	}

	// ========== 通用UV利用率计算实现 ==========

	float CalculateUVUtilizationCore(const IMeshDataAccessor& MeshAccessor, int32 UVChannel)
	{
		if (!MeshAccessor.IsValid())
		{
			return -1.0f;
		}

		const uint32 NumTexCoords = MeshAccessor.GetNumTexCoords();
		if (NumTexCoords == 0 || UVChannel >= static_cast<int32>(NumTexCoords) || UVChannel < 0)
		{
			return -1.0f;
		}

		// 使用光栅化方法精确计算UV覆盖率
		const int32 Resolution = 512;
		TBitArray<> CoveredPixels(false, Resolution * Resolution);

		const uint32 NumTriangles = MeshAccessor.GetNumTriangles();
		const uint32 NumVertices = MeshAccessor.GetNumVertices();

		for (uint32 TriangleIndex = 0; TriangleIndex < NumTriangles; ++TriangleIndex)
		{
			const uint32 Index0 = MeshAccessor.GetIndexValue(TriangleIndex * 3 + 0);
			const uint32 Index1 = MeshAccessor.GetIndexValue(TriangleIndex * 3 + 1);
			const uint32 Index2 = MeshAccessor.GetIndexValue(TriangleIndex * 3 + 2);

			if (Index0 >= NumVertices || Index1 >= NumVertices || Index2 >= NumVertices)
			{
				continue;
			}

			// 获取指定通道的UV坐标
			const FVector2D UV0(MeshAccessor.GetVertexUV(Index0, UVChannel));
			const FVector2D UV1(MeshAccessor.GetVertexUV(Index1, UVChannel));
			const FVector2D UV2(MeshAccessor.GetVertexUV(Index2, UVChannel));

			// 跳过UV范围外的三角形
			if (!FMath::IsWithinInclusive(UV0.X, 0.0, 1.0) || !FMath::IsWithinInclusive(UV0.Y, 0.0, 1.0) ||
				!FMath::IsWithinInclusive(UV1.X, 0.0, 1.0) || !FMath::IsWithinInclusive(UV1.Y, 0.0, 1.0) ||
				!FMath::IsWithinInclusive(UV2.X, 0.0, 1.0) || !FMath::IsWithinInclusive(UV2.Y, 0.0, 1.0))
			{
				continue;
			}

			// 转换UV到像素坐标
			const int32 X0 = FMath::Clamp(FMath::RoundToInt(UV0.X * (Resolution - 1)), 0, Resolution - 1);
			const int32 Y0 = FMath::Clamp(FMath::RoundToInt(UV0.Y * (Resolution - 1)), 0, Resolution - 1);
			const int32 X1 = FMath::Clamp(FMath::RoundToInt(UV1.X * (Resolution - 1)), 0, Resolution - 1);
			const int32 Y1 = FMath::Clamp(FMath::RoundToInt(UV1.Y * (Resolution - 1)), 0, Resolution - 1);
			const int32 X2 = FMath::Clamp(FMath::RoundToInt(UV2.X * (Resolution - 1)), 0, Resolution - 1);
			const int32 Y2 = FMath::Clamp(FMath::RoundToInt(UV2.Y * (Resolution - 1)), 0, Resolution - 1);

			// 计算三角形包围盒
			const int32 MinX = FMath::Min3(X0, X1, X2);
			const int32 MaxX = FMath::Max3(X0, X1, X2);
			const int32 MinY = FMath::Min3(Y0, Y1, Y2);
			const int32 MaxY = FMath::Max3(Y0, Y1, Y2);

			// 光栅化三角形
			for (int32 Y = MinY; Y <= MaxY; ++Y)
			{
				for (int32 X = MinX; X <= MaxX; ++X)
				{
					// 使用重心坐标判断点是否在三角形内
					const double Denominator = double((Y1 - Y2) * (X0 - X2) + (X2 - X1) * (Y0 - Y2));
					if (FMath::IsNearlyZero(Denominator))
					{
						continue;
					}

					const double A = ((Y1 - Y2) * (X - X2) + (X2 - X1) * (Y - Y2)) / Denominator;
					const double B = ((Y2 - Y0) * (X - X2) + (X0 - X2) * (Y - Y2)) / Denominator;
					const double C = 1.0 - A - B;

					// 如果点在三角形内，标记像素为覆盖
					if (A >= -KINDA_SMALL_NUMBER && B >= -KINDA_SMALL_NUMBER && C >= -KINDA_SMALL_NUMBER)
					{
						CoveredPixels[Y * Resolution + X] = true;
					}
				}
			}
		}

		// 计算覆盖率
		const int32 CoveredPixelCount = CoveredPixels.CountSetBits();
		const int32 TotalPixels = Resolution * Resolution;

		return static_cast<float>(CoveredPixelCount) / static_cast<float>(TotalPixels);
	}

	bool CheckUVUtilizationCore(const IMeshDataAccessor& MeshAccessor,
		const TArray<int32>& UVChannelsToCheck,
		float MinUtilizationThreshold,
		bool bAnyPassMode,
		TArray<int32>& OutPassedChannels,
		TArray<int32>& OutFailedChannels)
	{
		OutPassedChannels.Empty();
		OutFailedChannels.Empty();

		if (!MeshAccessor.IsValid() || UVChannelsToCheck.Num() == 0)
		{
			return false;
		}

		int32 PassedCount = 0;
		int32 TotalChecked = 0;

		for (int32 Channel : UVChannelsToCheck)
		{
			const float Utilization = CalculateUVUtilizationCore(MeshAccessor, Channel);

			// 跳过无效通道
			if (Utilization < 0.0f)
			{
				continue;
			}

			TotalChecked++;

			if (Utilization >= MinUtilizationThreshold)
			{
				OutPassedChannels.Add(Channel);
				PassedCount++;
			}
			else
			{
				OutFailedChannels.Add(Channel);
			}
		}

		// 如果没有任何有效通道，返回失败
		if (TotalChecked == 0)
		{
			return false;
		}

		// 根据模式判断结果
		if (bAnyPassMode)
		{
			// ANY模式：只要有一个通道通过就算成功
			return PassedCount > 0;
		}
		else
		{
			// ALL模式：所有通道都必须通过
			return PassedCount == TotalChecked;
		}
	}
}