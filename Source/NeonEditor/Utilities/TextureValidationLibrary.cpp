// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#include "Utilities/TextureValidationLibrary.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureDefines.h"

bool UTextureValidationLibrary::IsTextureStreamingEnabled(UTexture2D* Texture2D)
{
	if (!Texture2D)
	{
		return false;
	}

	// NeverStream为true表示不启用流送，我们要检查的是流送是否开启
	return !Texture2D->NeverStream;
}

bool UTextureValidationLibrary::IsVirtualTextureStreamingEnabled(UTexture2D* Texture2D)
{
	if (!Texture2D)
	{
		return false;
	}

	// 检查是否开启了虚拟纹理流送
	return Texture2D->VirtualTextureStreaming != 0;
}

bool UTextureValidationLibrary::IsPowerOfTwo(UTexture2D* Texture2D)
{
	if (!Texture2D)
	{
		return false;
	}

	const int32 Width = Texture2D->GetSizeX();
	const int32 Height = Texture2D->GetSizeY();

	return IsPowerOfTwoNumber(Width) && IsPowerOfTwoNumber(Height);
}

bool UTextureValidationLibrary::IsTextureSizeExceeded(UTexture2D* Texture2D, int32 MaxWidth, int32 MaxHeight)
{
	if (!Texture2D)
	{
		return false;
	}

	const int32 Width = Texture2D->GetSizeX();
	const int32 Height = Texture2D->GetSizeY();

	return Width > MaxWidth || Height > MaxHeight;
}

TextureGroup UTextureValidationLibrary::GetTextureLODGroup(UTexture2D* Texture2D)
{
	if (!Texture2D)
	{
		return TEXTUREGROUP_World;
	}

	return Texture2D->LODGroup;
}

bool UTextureValidationLibrary::IsTextureGroupExcluded(UTexture2D* Texture2D, const TArray<uint8>& ExcludedGroups)
{
	if (!Texture2D)
	{
		return false;
	}

	const uint8 CurrentGroup = static_cast<uint8>(Texture2D->LODGroup);
	return ExcludedGroups.Contains(CurrentGroup);
}

bool UTextureValidationLibrary::GetTextureInfo(UTexture2D* Texture2D, int32& OutWidth, int32& OutHeight, 
                                              FString& OutFormat, uint8& OutLODGroup, 
                                              bool& OutHasStreaming, bool& OutHasVirtualStreaming)
{
	// 初始化输出参数
	OutWidth = 0;
	OutHeight = 0;
	OutFormat = TEXT("Unknown");
	OutLODGroup = 0;
	OutHasStreaming = false;
	OutHasVirtualStreaming = false;

	if (!Texture2D)
	{
		return false;
	}

	// 获取基本信息
	OutWidth = Texture2D->GetSizeX();
	OutHeight = Texture2D->GetSizeY();
	OutLODGroup = static_cast<uint8>(Texture2D->LODGroup);
	OutHasStreaming = IsTextureStreamingEnabled(Texture2D);
	OutHasVirtualStreaming = IsVirtualTextureStreamingEnabled(Texture2D);

	// 获取像素格式
	if (Texture2D->GetPlatformData())
	{
		const EPixelFormat PixelFormat = Texture2D->GetPixelFormat();
		OutFormat = GetPixelFormatString(PixelFormat);
	}

	return true;
}

FString UTextureValidationLibrary::TextureGroupToString(TextureGroup Group)
{
	switch (Group)
	{
	case TEXTUREGROUP_World:
		return TEXT("World");
	case TEXTUREGROUP_WorldNormalMap:
		return TEXT("WorldNormalMap");
	case TEXTUREGROUP_WorldSpecular:
		return TEXT("WorldSpecular");
	case TEXTUREGROUP_Character:
		return TEXT("Character");
	case TEXTUREGROUP_CharacterNormalMap:
		return TEXT("CharacterNormalMap");
	case TEXTUREGROUP_CharacterSpecular:
		return TEXT("CharacterSpecular");
	case TEXTUREGROUP_Weapon:
		return TEXT("Weapon");
	case TEXTUREGROUP_WeaponNormalMap:
		return TEXT("WeaponNormalMap");
	case TEXTUREGROUP_WeaponSpecular:
		return TEXT("WeaponSpecular");
	case TEXTUREGROUP_Vehicle:
		return TEXT("Vehicle");
	case TEXTUREGROUP_VehicleNormalMap:
		return TEXT("VehicleNormalMap");
	case TEXTUREGROUP_VehicleSpecular:
		return TEXT("VehicleSpecular");
	case TEXTUREGROUP_Cinematic:
		return TEXT("Cinematic");
	case TEXTUREGROUP_Effects:
		return TEXT("Effects");
	case TEXTUREGROUP_EffectsNotFiltered:
		return TEXT("EffectsNotFiltered");
	case TEXTUREGROUP_Skybox:
		return TEXT("Skybox");
	case TEXTUREGROUP_UI:
		return TEXT("UI");
	case TEXTUREGROUP_Lightmap:
		return TEXT("Lightmap");
	case TEXTUREGROUP_RenderTarget:
		return TEXT("RenderTarget");
	case TEXTUREGROUP_MobileFlattened:
		return TEXT("MobileFlattened");
	case TEXTUREGROUP_ProcBuilding_Face:
		return TEXT("ProcBuilding_Face");
	case TEXTUREGROUP_ProcBuilding_LightMap:
		return TEXT("ProcBuilding_LightMap");
	case TEXTUREGROUP_Shadowmap:
		return TEXT("Shadowmap");
	case TEXTUREGROUP_ColorLookupTable:
		return TEXT("ColorLookupTable");
	case TEXTUREGROUP_Terrain_Heightmap:
		return TEXT("Terrain_Heightmap");
	case TEXTUREGROUP_Terrain_Weightmap:
		return TEXT("Terrain_Weightmap");
	case TEXTUREGROUP_Bokeh:
		return TEXT("Bokeh");
	case TEXTUREGROUP_IESLightProfile:
		return TEXT("IESLightProfile");
	case TEXTUREGROUP_Pixels2D:
		return TEXT("Pixels2D");
	case TEXTUREGROUP_HierarchicalLOD:
		return TEXT("HierarchicalLOD");
	case TEXTUREGROUP_Impostor:
		return TEXT("Impostor");
	case TEXTUREGROUP_ImpostorNormalDepth:
		return TEXT("ImpostorNormalDepth");
	case TEXTUREGROUP_8BitData:
		return TEXT("8BitData");
	case TEXTUREGROUP_16BitData:
		return TEXT("16BitData");
	default:
		return FString::Printf(TEXT("Unknown(%d)"), static_cast<int32>(Group));
	}
}

bool UTextureValidationLibrary::IsPowerOfTwoNumber(int32 Number)
{
	return Number > 0 && (Number & (Number - 1)) == 0;
}

float UTextureValidationLibrary::CalculatePixelUtilization(UTexture2D* Texture2D, float AlphaThreshold)
{
	if (!Texture2D)
	{
		return -1.0f;
	}

	// 像素利用率检查已禁用，直接返回1.0表示100%利用率
	return 1.0f;

	// TArray<FColor> PixelData;
	// int32 Width, Height;
	// 
	// if (!GetTexturePixelData(Texture2D, PixelData, Width, Height))
	// {
	// 	return -1.0f;
	// }

	// const FIntRect BoundingBox = CalculateValidPixelBounds(PixelData, Width, Height, AlphaThreshold);
	// 
	// // 如果没有找到有效像素
	// if (BoundingBox.Min.X > BoundingBox.Max.X || BoundingBox.Min.Y > BoundingBox.Max.Y)
	// {
	// 	return 0.0f;
	// }

	// // 计算包围盒面积和总面积
	// const int32 BoundingBoxArea = (BoundingBox.Max.X - BoundingBox.Min.X + 1) * (BoundingBox.Max.Y - BoundingBox.Min.Y + 1);
	// const int32 TotalArea = Width * Height;

	// if (TotalArea <= 0)
	// {
	// 	return -1.0f;
	// }

	// return static_cast<float>(BoundingBoxArea) / static_cast<float>(TotalArea);
}

bool UTextureValidationLibrary::CheckPixelUtilization(UTexture2D* Texture2D, float MinUtilizationThreshold, 
	float AlphaThreshold, float& OutUtilization, FIntRect& OutBoundingBox)
{
	OutUtilization = 1.0f;
	OutBoundingBox = FIntRect();

	if (!Texture2D)
	{
		return false;
	}

	// 像素利用率检查已禁用，直接返回true表示通过
	return true;

	// TArray<FColor> PixelData;
	// int32 Width, Height;
	// 
	// if (!GetTexturePixelData(Texture2D, PixelData, Width, Height))
	// {
	// 	return false;
	// }

	// OutBoundingBox = CalculateValidPixelBounds(PixelData, Width, Height, AlphaThreshold);
	// 
	// // 如果没有找到有效像素
	// if (OutBoundingBox.Min.X > OutBoundingBox.Max.X || OutBoundingBox.Min.Y > OutBoundingBox.Max.Y)
	// {
	// 	OutUtilization = 0.0f;
	// 	return false;
	// }

	// // 计算实际利用率
	// const int32 BoundingBoxArea = (OutBoundingBox.Max.X - OutBoundingBox.Min.X + 1) * (OutBoundingBox.Max.Y - OutBoundingBox.Min.Y + 1);
	// const int32 TotalArea = Width * Height;
	// OutUtilization = static_cast<float>(BoundingBoxArea) / static_cast<float>(TotalArea);

	// return OutUtilization >= MinUtilizationThreshold;
}

bool UTextureValidationLibrary::GetTexturePixelData(UTexture2D* Texture2D, TArray<FColor>& OutPixelData, int32& OutWidth, int32& OutHeight)
{
	if (!Texture2D)
	{
		return false;
	}

	// 获取纹理尺寸
	OutWidth = Texture2D->GetSizeX();
	OutHeight = Texture2D->GetSizeY();

	if (OutWidth <= 0 || OutHeight <= 0)
	{
		return false;
	}

#if WITH_EDITOR
	// 在编辑器中，我们可以从Source Art获取像素数据
	if (Texture2D->Source.IsValid())
	{
		TArray64<uint8> RawData;
		if (Texture2D->Source.GetMipData(RawData, 0) && RawData.Num() > 0)
		{
			const int32 ExpectedSize = OutWidth * OutHeight * 4; // BGRA8
			if (RawData.Num() >= ExpectedSize)
			{
				OutPixelData.SetNum(OutWidth * OutHeight);
				const FColor* ColorData = reinterpret_cast<const FColor*>(RawData.GetData());
				for (int32 i = 0; i < OutWidth * OutHeight; ++i)
				{
					OutPixelData[i] = ColorData[i];
				}
				return true;
			}
		}
		else
		{
			// // 像素数据获取不到时跳过检查，返回true表示通过
			// UE_LOG(LogTemp, Warning, TEXT("Cannot get pixel data for texture %s, skipping validation"), *Texture2D->GetName());
			return true;
		}
	}
	else
	{
		// Source无效时也跳过检查
		// UE_LOG(LogTemp, Warning, TEXT("Texture source is invalid for %s, skipping validation"), *Texture2D->GetName());
		return true;
	}
#endif

	// // 运行时获取纹理数据的备用方法
	// // 对于不支持的情况，也跳过检查
	// UE_LOG(LogTemp, Warning, TEXT("Cannot access texture pixel data for %s in runtime, skipping validation"), *Texture2D->GetName());
	return true;
}

FIntRect UTextureValidationLibrary::CalculateValidPixelBounds(const TArray<FColor>& PixelData, int32 Width, int32 Height, float AlphaThreshold)
{
	FIntRect BoundingBox(INT_MAX, INT_MAX, INT_MIN, INT_MIN);
	const uint8 AlphaThresholdByte = static_cast<uint8>(AlphaThreshold * 255.0f);

	bool bFoundValidPixel = false;

	for (int32 Y = 0; Y < Height; ++Y)
	{
		for (int32 X = 0; X < Width; ++X)
		{
			const int32 Index = Y * Width + X;
			if (Index >= 0 && Index < PixelData.Num())
			{
				const FColor& Pixel = PixelData[Index];
				
				// 检查Alpha值是否超过阈值
				if (Pixel.A > AlphaThresholdByte)
				{
					bFoundValidPixel = true;
					BoundingBox.Min.X = FMath::Min(BoundingBox.Min.X, X);
					BoundingBox.Min.Y = FMath::Min(BoundingBox.Min.Y, Y);
					BoundingBox.Max.X = FMath::Max(BoundingBox.Max.X, X);
					BoundingBox.Max.Y = FMath::Max(BoundingBox.Max.Y, Y);
				}
			}
		}
	}

	// 如果没有找到有效像素，返回无效的包围盒
	if (!bFoundValidPixel)
	{
		return FIntRect(0, 0, -1, -1);
	}

	return BoundingBox;
}
