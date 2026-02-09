// Copyright 2025-2026 LuoYiyan . All Rights Reserved.
// Modified by xc on the basis of the original work by LuoYiyan.
#pragma once

#include "CoreMinimal.h"
#include "Animation/BlendProfile.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Engine/Texture.h"
#include "EUBFunctionLibrary.generated.h"

class UAnimNotify;
class UAudioConfigDataAsset;
class UAkAudioEvent;

/**
 * 编辑器蓝图函数库，提供音频配置相关的功能包装
 */
UCLASS()
class NEONEDITOR_API UEUBFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:

#pragma region UtilitiesFunction	

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "AnimationTool")
	static FString GetPrefixFromString(const FString& InputString);

#pragma endregion
	
#pragma region MonsterAudio
	
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Audio Config")
	static TSoftClassPtr<UAnimNotify> GetAnimNotifyClassByAnimationName(UAudioConfigDataAsset* AudioConfigAsset, const FString& AnimationName);

#pragma endregion
	
#pragma region AnimNotify
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "AudioTool")
	static TArray<UAnimNotify*> GetAnimNotifyByTrackName(UAnimSequenceBase* AnimationSequence, const FString& TrackName);

	UFUNCTION(BlueprintCallable, CallInEditor, Category= "AudioTool")
	static TArray<UAnimNotify*> GetAllAnimNotify(UAnimSequenceBase *AnimSequence);

	// 获取动画序列中所有的 AnimNotifyState
	UFUNCTION(BlueprintCallable, CallInEditor, Category= "AudioTool")
	static TArray<UAnimNotifyState*> GetAllAnimNotifyState(UAnimSequenceBase *AnimSequence);

	// 获取 AnimNotifyState 的起始帧数
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "AudioTool")
	static int32 GetAnimNotifyStateStartFrame(UAnimSequence* AnimSequence, UAnimNotifyState* NotifyState);

#pragma endregion	

	
#pragma region SkeletonDataTransfer

	/**BlendProfileTransfer*/
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "BlendProfile")
	static int32 CopyBlendProfiles(USkeleton* SourceSkeleton, USkeleton* TargetSkeleton);

	//拷贝骨骼蒙太奇插槽
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Montage Slot")
	static int32 CopyMontageSlots(USkeleton* SourceSkeleton, USkeleton* TargetSkeleton);

	//拷贝骨骼网格体插槽
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Skeletal Mesh Socket")
	static int32 CopySkeletonSockets(USkeleton* SourceSkeleton, USkeleton* TargetSkeleton);

	//拷贝骨骼网格体物理资产
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Skeletal Mesh Physics")
	static bool CopySkeletalMeshPhysicsAsset(USkeletalMesh* SourceMesh, USkeletalMesh* TargetMesh,const FString&AssetPath, bool bOverwriteExisting = false);

	/**辅助工具函数-保存物理资产*/
	static bool SavePhysicalAsset(const UPhysicsAsset* SourcePhysicsAsset, const FString& AssetPath);

#pragma endregion

	//xc
	/**
	 * 批量修改 SkeletalMesh 指定 LOD 的屏幕显示比例（ScreenSize）//@xc
	 * @param SkeletalMesh 目标骨骼网格体
	 * @param LODIndex 要修改的 LOD 索引（例如 0 表示 LOD0）
	 * @param NewScreenSize 新的屏幕尺寸值（范围 0~1，值越小代表 LOD 出现得越靠近摄像机）
	 * @return 是否修改成功
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "SkeletalMesh|LOD")
	static bool SetSkeletalMeshLODScreenSize(USkeletalMesh* SkeletalMesh, int32 LODIndex, float NewScreenSize);

	/**
	 * 批量重新生成 SkeletalMesh 的 LOD 资源
	 * @param SkeletalMesh 目标骨骼网格体
	 * @param NewLODCount 需要生成的 LOD 总数量（包括 LOD0）
	 * @param bRegenerateEvenIfImported 是否强制重生成即使该 LOD 已被导入（不会使用缓存）
	 * @param bGenerateBaseLOD 是否重新生成 LOD0（默认不推荐）
	 * @return 是否生成成功
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "SkeletalMesh|LOD")
	static bool RegenerateSkeletalMeshLODs(USkeletalMesh* SkeletalMesh, int32 NewLODCount, bool bRegenerateEvenIfImported, bool bGenerateBaseLOD);

	/**
	 * 根据插槽名称批量替换 SkeletalMesh 的材质
	 * @param SkeletalMesh 目标骨骼网格体
	 * @param SlotNameToMaterialMap 插槽名称与新材质的映射表
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "SkeletalMesh|SlotName")
	static void ReplaceMaterialsBySlotName(USkeletalMesh* SkeletalMesh, const TMap<FString, UMaterialInterface*>& SlotNameToMaterialMap);

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "SkeletalMesh|SlotName")
	static void RenameSkeletalMeshMaterialSlot(USkeletalMesh* SkeletalMesh, const FName& OldSlotName, const FName& NewSlotName);
	
	/** 给选中的资产添加前缀 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Asset Utilities")
	static void AddPrefixToAssets(const TArray<UObject*>& Assets, const FString& Prefix);

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Asset Utilities")
	static void BatchRemoveSuffixFromAssets(const TArray<UObject*>& Assets, const FString& SuffixToRemove);
	
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Asset Utilities")
	static void FocusAndMaybeOpenAsset(const FString& AssetPath, bool bOpen = true);

	/** 在指定路径下递归查找，按名称包含/排除关键字过滤，返回资产数据数组 */
	UFUNCTION(BlueprintCallable, Category="Asset Utilities")
	static TArray<FAssetData> FindAssetsByNameFilters(
		const FString& InPath,
		const TArray<FString>& IncludeSubstrings,
		const TArray<FString>& ExcludeSubstrings
	);

	/** 可选：把 FAssetData 批量加载成 UObject*（如果你需要真正的对象） */
	UFUNCTION(BlueprintCallable, Category="Asset Utilities")
	static void LoadAssetsFromAssetData(const TArray<FAssetData>& InAssetData, TArray<UObject*>& OutAssets);

#pragma region TextureSettingsCopy

	/**
	 * 复制源贴图的所有设置到目标贴图
	 * @param SourceTexture 源贴图
	 * @param DestTexture 目标贴图
	 * @param bUpdateResource 是否更新贴图资源（默认：true）
	 * @return 是否复制成功
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Texture Settings")
	static bool CopyAllTextureSettings(UTexture* SourceTexture, UTexture* DestTexture, bool bUpdateResource = true);

#pragma endregion

};
