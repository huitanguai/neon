// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "StaticMeshResources.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/StaticMeshVertexBuffer.h"

/**
 * 网格体验证通用接口
 * 提供统一的验证逻辑实现
 */
namespace MeshValidationCommon
{
	/**
	 * 网格体数据访问器接口
	 * 为不同类型的网格体提供统一的数据访问接口
	 */
	struct IMeshDataAccessor
	{
		virtual ~IMeshDataAccessor() {}
		virtual uint32 GetNumTriangles() const = 0;
		virtual uint32 GetNumVertices() const = 0;
		virtual uint32 GetNumTexCoords() const = 0;
		virtual uint32 GetIndexValue(uint32 Index) const = 0;
		virtual FVector2f GetVertexUV(uint32 VertexIndex, uint32 UVChannel) const = 0;
		virtual bool IsValid() const = 0;
	};

	/**
	 * 静态网格体数据访问器
	 */
	class FStaticMeshDataAccessor : public IMeshDataAccessor
	{
	private:
		const FStaticMeshLODResources* LODResource;
		const FRawStaticIndexBuffer* IndexBuffer;
		const FStaticMeshVertexBuffer* VertexBuffer;

	public:
		FStaticMeshDataAccessor(UStaticMesh* StaticMesh);

		virtual uint32 GetNumTriangles() const override;
		virtual uint32 GetNumVertices() const override;
		virtual uint32 GetNumTexCoords() const override;
		virtual uint32 GetIndexValue(uint32 Index) const override;
		virtual FVector2f GetVertexUV(uint32 VertexIndex, uint32 UVChannel) const override;
		virtual bool IsValid() const override;
	};

	/**
	 * 骨骼网格体数据访问器
	 */
	class FSkeletalMeshDataAccessor : public IMeshDataAccessor
	{
	private:
		const FSkeletalMeshLODRenderData* LODData;
		const FRawStaticIndexBuffer16or32Interface* IndexBuffer;
		const FStaticMeshVertexBuffer* VertexBuffer;

	public:
		FSkeletalMeshDataAccessor(USkeletalMesh* SkeletalMesh);

		virtual uint32 GetNumTriangles() const override;
		virtual uint32 GetNumVertices() const override;
		virtual uint32 GetNumTexCoords() const override;
		virtual uint32 GetIndexValue(uint32 Index) const override;
		virtual FVector2f GetVertexUV(uint32 VertexIndex, uint32 UVChannel) const override;
		virtual bool IsValid() const override;
	};

	/**
	 * 通用UV利用率计算函数（核心逻辑）
	 * @param MeshAccessor 网格体数据访问器
	 * @param UVChannel UV通道索引
	 * @return UV利用率（0.0-1.0之间）
	 */
	float CalculateUVUtilizationCore(const IMeshDataAccessor& MeshAccessor, int32 UVChannel);

	/**
	 * 通用UV利用率检查函数
	 * @param MeshAccessor 网格体数据访问器
	 * @param UVChannelsToCheck 要检查的UV通道数组
	 * @param MinUtilizationThreshold 最小利用率阈值
	 * @param bAnyPassMode true=任意一个通道满足即可，false=所有通道都必须满足
	 * @param OutPassedChannels 输出通过的通道列表
	 * @param OutFailedChannels 输出未通过的通道列表
	 * @return 是否通过检查
	 */
	bool CheckUVUtilizationCore(const IMeshDataAccessor& MeshAccessor,
		const TArray<int32>& UVChannelsToCheck,
		float MinUtilizationThreshold,
		bool bAnyPassMode,
		TArray<int32>& OutPassedChannels,
		TArray<int32>& OutFailedChannels);

	/**
	 * 模板化的便捷函数 - 计算UV利用率
	 */
	template<typename TMeshType>
	float CalculateUVUtilization(TMeshType* Mesh, int32 UVChannel)
	{
		if (!Mesh)
		{
			return -1.0f;
		}

		// 根据类型创建相应的访问器
		if constexpr (std::is_same_v<TMeshType, UStaticMesh>)
		{
			FStaticMeshDataAccessor Accessor(Mesh);
			return Accessor.IsValid() ? CalculateUVUtilizationCore(Accessor, UVChannel) : -1.0f;
		}
		else if constexpr (std::is_same_v<TMeshType, USkeletalMesh>)
		{
			FSkeletalMeshDataAccessor Accessor(Mesh);
			return Accessor.IsValid() ? CalculateUVUtilizationCore(Accessor, UVChannel) : -1.0f;
		}
		else
		{
			static_assert(sizeof(TMeshType) == 0, "Unsupported mesh type");
			return -1.0f;
		}
	}

	/**
	 * 模板化的便捷函数 - 检查UV利用率
	 */
	template<typename TMeshType>
	bool CheckUVUtilization(TMeshType* Mesh,
		const TArray<int32>& UVChannelsToCheck,
		float MinUtilizationThreshold,
		bool bAnyPassMode,
		TArray<int32>& OutPassedChannels,
		TArray<int32>& OutFailedChannels)
	{
		if (!Mesh || UVChannelsToCheck.Num() == 0)
		{
			return false;
		}

		// 根据类型创建相应的访问器
		if constexpr (std::is_same_v<TMeshType, UStaticMesh>)
		{
			FStaticMeshDataAccessor Accessor(Mesh);
			return Accessor.IsValid() ?
				CheckUVUtilizationCore(Accessor, UVChannelsToCheck, MinUtilizationThreshold, bAnyPassMode, OutPassedChannels, OutFailedChannels) :
				false;
		}
		else if constexpr (std::is_same_v<TMeshType, USkeletalMesh>)
		{
			FSkeletalMeshDataAccessor Accessor(Mesh);
			return Accessor.IsValid() ?
				CheckUVUtilizationCore(Accessor, UVChannelsToCheck, MinUtilizationThreshold, bAnyPassMode, OutPassedChannels, OutFailedChannels) :
				false;
		}
		else
		{
			static_assert(sizeof(TMeshType) == 0, "Unsupported mesh type");
			return false;
		}
	}
}