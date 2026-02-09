// Copyright 2025-2026 LuoYiyan . All Rights Reserved.
// Modified by xc on the basis of the original work by LuoYiyan.
#include "EUBFunctionLibrary.h"
#include "SkeletalMeshEditorSubsystem.h"
#include "Engine/SkeletalMesh.h"
#include "Logging/MessageLog.h"
#include "Editor.h"
#include "Materials/MaterialInterface.h"
#include "Tools/AudioConfigSheet/AudioConfigDataAsset.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "EditorAssetLibrary.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AkAudioEvent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/SavePackage.h"
#include "Engine/Texture.h"
#include "Engine/Texture2D.h"

FString UEUBFunctionLibrary::GetPrefixFromString(const FString& InputString)
{
	//查找第一个下划线的位置
	int32 UnderScoreIndex = InputString.Find(TEXT("_"));
	if (UnderScoreIndex != INDEX_NONE && UnderScoreIndex >= 0)
	{
		//范围第一个下划线左边的内容即为前缀
		FString Prefix = InputString.Left(UnderScoreIndex);
		return Prefix;
	}
	return  TEXT("");
}

TSoftClassPtr<UAnimNotify> UEUBFunctionLibrary::GetAnimNotifyClassByAnimationName(UAudioConfigDataAsset* AudioConfigAsset, const FString& AnimationName)
{
	// 检查输入参数有效性
	if (!AudioConfigAsset)
	{
		return nullptr;
	}
	
	// 转发调用AudioConfigAsset的成员函数
	return AudioConfigAsset->GetAnimNotifyClassByAnimationName(AnimationName);
}

//xc

bool UEUBFunctionLibrary::SetSkeletalMeshLODScreenSize(USkeletalMesh* SkeletalMesh, int32 LODIndex, float NewScreenSize)
{
	if (!SkeletalMesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("SkeletalMesh is nullptr!"));
		return false;
	}

	if (!SkeletalMesh->GetResourceForRendering())
	{
		UE_LOG(LogTemp, Warning, TEXT("SkeletalMesh has no rendering resource!"));
		return false;
	}

	int32 NumLODs = SkeletalMesh->GetLODNum();
	if (LODIndex < 0 || LODIndex >= NumLODs)
	{
		UE_LOG(LogTemp, Warning, TEXT("Invalid LODIndex %d, SkeletalMesh only has %d LODs."), LODIndex, NumLODs);
		return false;
	}

	// 获取 LODInfo
	FSkeletalMeshLODInfo* LODInfo = SkeletalMesh->GetLODInfo(LODIndex);
	if (!LODInfo)
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot get LODInfo for LOD %d."), LODIndex);
		return false;
	}

	LODInfo->ScreenSize.Default = NewScreenSize;

	SkeletalMesh->MarkPackageDirty();
	SkeletalMesh->PostEditChange();

	UE_LOG(LogTemp, Log, TEXT("Set LOD %d ScreenSize to %.3f for %s."), LODIndex, NewScreenSize, *SkeletalMesh->GetName());

	return true;
}

bool UEUBFunctionLibrary::RegenerateSkeletalMeshLODs(USkeletalMesh* SkeletalMesh, int32 NewLODCount, bool bRegenerateEvenIfImported, bool bGenerateBaseLOD)
{
	if (!SkeletalMesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("SkeletalMesh is null"));
		return false;
	}

	USkeletalMeshEditorSubsystem* Subsystem = GEditor->GetEditorSubsystem<USkeletalMeshEditorSubsystem>();
	if (!Subsystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("SkeletalMeshEditorSubsystem not found"));
		return false;
	}

	return Subsystem->RegenerateLOD(SkeletalMesh, NewLODCount, bRegenerateEvenIfImported, bGenerateBaseLOD);


	
}

void UEUBFunctionLibrary::ReplaceMaterialsBySlotName(USkeletalMesh* SkeletalMesh,
	const TMap<FString, UMaterialInterface*>& SlotNameToMaterialMap)
{
#if WITH_EDITOR
	if (!SkeletalMesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("No SkeletalMesh provided."));
		return;
	}

	bool bChanged = false;

	// 遍历 SkeletalMesh 的材质槽
	for (FSkeletalMaterial& SkeletalMaterial : SkeletalMesh->GetMaterials())
	{
		FString SlotName = SkeletalMaterial.MaterialSlotName.ToString();

		if (UMaterialInterface* const* FoundMaterial = SlotNameToMaterialMap.Find(SlotName))
		{
			SkeletalMaterial.MaterialInterface = *FoundMaterial;
			UE_LOG(LogTemp, Log, TEXT("Replaced slot %s with material %s"), *SlotName, *(*FoundMaterial)->GetName());
			bChanged = true;
		}
	}

	if (bChanged)
	{
		SkeletalMesh->MarkPackageDirty();
		SkeletalMesh->PostEditChange();
		UE_LOG(LogTemp, Log, TEXT("SkeletalMesh %s updated."), *SkeletalMesh->GetName());
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("No slots matched."));
	}
#endif
}

void UEUBFunctionLibrary::RenameSkeletalMeshMaterialSlot(USkeletalMesh* SkeletalMesh, const FName& OldSlotName,
const FName& NewSlotName)
{
	if (!SkeletalMesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("SkeletalMesh is null."));
		return;
	}

	bool bModified = false;
	TArray<FSkeletalMaterial>& Materials = SkeletalMesh->GetMaterials();

	for (FSkeletalMaterial& Mat : Materials)
	{
		if (Mat.MaterialSlotName == OldSlotName)
		{
			Mat.MaterialSlotName = NewSlotName;
			bModified = true;
		}
#if WITH_EDITORONLY_DATA
		if (Mat.ImportedMaterialSlotName == OldSlotName)
		{
			Mat.ImportedMaterialSlotName = NewSlotName;
			bModified = true;
		}
#endif
	}

	if (bModified)
	{
		SkeletalMesh->MarkPackageDirty();
		SkeletalMesh->PostEditChange();
		UE_LOG(LogTemp, Log, TEXT("Renamed material slot from '%s' to '%s'."), *OldSlotName.ToString(), *NewSlotName.ToString());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Material slot '%s' not found."), *OldSlotName.ToString());
	}
}

void UEUBFunctionLibrary::AddPrefixToAssets(const TArray<UObject*>& Assets, const FString& Prefix)
{
	if (Assets.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("No assets provided."));
		return;
	}

	for (UObject* Asset : Assets)
	{
		if (!Asset)
			continue;

		FString OldName = Asset->GetName();
		FString NewName = Prefix + OldName;

		FString AssetPath = Asset->GetPathName();
		FString PackagePath = Asset->GetOutermost()->GetName();

		FString AssetDirectory = FPackageName::GetLongPackagePath(PackagePath);

		FString NewPackagePath = AssetDirectory + TEXT("/") + NewName;

		// 重命名资产
		bool bSuccess = UEditorAssetLibrary::RenameAsset(PackagePath, NewPackagePath);
		if (bSuccess)
		{
			UE_LOG(LogTemp, Log, TEXT("Renamed asset: %s -> %s"), *OldName, *NewName);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to rename asset: %s"), *OldName);
		}
	}
}

void UEUBFunctionLibrary::BatchRemoveSuffixFromAssets(const TArray<UObject*>& Assets, const FString& SuffixToRemove)
{
	if (Assets.Num() == 0 || SuffixToRemove.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("No assets or suffix is empty."));
		return;
	}

	for (UObject* Asset : Assets)
	{
		if (!Asset) continue;

		const FString OldName = Asset->GetName();

		if (!OldName.EndsWith(SuffixToRemove))
		{
			UE_LOG(LogTemp, Log, TEXT("Asset '%s' does not end with '%s', skipping."), *OldName, *SuffixToRemove);
			continue;
		}

		const FString NewName = OldName.LeftChop(SuffixToRemove.Len());

		const FString PackagePath = Asset->GetOutermost()->GetName();
		const FString AssetFolder = FPackageName::GetLongPackagePath(PackagePath);
		const FString NewAssetPath = AssetFolder / NewName;

		if (UEditorAssetLibrary::RenameAsset(PackagePath, NewAssetPath))
		{
			UE_LOG(LogTemp, Log, TEXT("Renamed asset: %s -> %s"), *OldName, *NewName);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to rename asset: %s"), *OldName);
		}
	}
}

TArray<UAnimNotify*> UEUBFunctionLibrary::GetAnimNotifyByTrackName(UAnimSequenceBase* AnimationSequence, const FString& TrackName)
{
	TArray<UAnimNotify*> Result;
	
	if (!AnimationSequence)
	{
		return Result;
	}
	
	// 首先找到匹配的轨道索引
	int32 TargetTrackIndex = INDEX_NONE;
	for (int32 TrackIndex = 0; TrackIndex < AnimationSequence->AnimNotifyTracks.Num(); ++TrackIndex)
	{
		const FAnimNotifyTrack& Track = AnimationSequence->AnimNotifyTracks[TrackIndex];
		if (Track.TrackName.ToString() == TrackName)
		{
			TargetTrackIndex = TrackIndex;
			break;
		}
	}
	
	if (TargetTrackIndex == INDEX_NONE)
	{
		return Result;
	}
	
	// 然后查找该轨道上的所有通知
	for (const FAnimNotifyEvent& NotifyEvent : AnimationSequence->Notifies)
	{
		// 检查轨道索引是否匹配
		if (NotifyEvent.TrackIndex == TargetTrackIndex && NotifyEvent.Notify)
		{
			Result.Add(NotifyEvent.Notify.Get());
		}
	}
	
	return Result;
}

TArray<UAnimNotify*> UEUBFunctionLibrary::GetAllAnimNotify(UAnimSequenceBase* AnimSequence)
{
	TArray<UAnimNotify*> Result;
	if (!AnimSequence)
	{
		return Result;
	}

	for (const FAnimNotifyEvent & NotifyEvent :AnimSequence->Notifies)
	{
		if (NotifyEvent.Notify)
		{
			Result.Add(NotifyEvent.Notify.Get());
		}
	}
	return Result;
}

TArray<UAnimNotifyState*> UEUBFunctionLibrary::GetAllAnimNotifyState(UAnimSequenceBase* AnimSequence)
{
	TArray<UAnimNotifyState*> Result;
	if (!AnimSequence)
	{
		return Result;
	}

	for (const FAnimNotifyEvent & NotifyEvent :AnimSequence->Notifies)
	{
		if (NotifyEvent.NotifyStateClass)
		{
			Result.Add(NotifyEvent.NotifyStateClass.Get());
		}
	}
	return Result;
}

int32 UEUBFunctionLibrary::GetAnimNotifyStateStartFrame(UAnimSequence* AnimSequence, UAnimNotifyState* NotifyState)
{
	if (!AnimSequence || !NotifyState)
	{
		return -1;
	}

	for (const FAnimNotifyEvent& NotifyEvent : AnimSequence->Notifies)
	{
		// NotifyStateClass 存储的是 NotifyState 实例，而不是类
		if (NotifyEvent.NotifyStateClass && NotifyEvent.NotifyStateClass.Get() == NotifyState)
		{
			float StartTime = NotifyEvent.GetTime();
			float FrameRate = AnimSequence->GetSamplingFrameRate().AsDecimal();

			return FMath::RoundToInt(StartTime * FrameRate);
		}
	}
	return -1;
}

int32 UEUBFunctionLibrary::CopyBlendProfiles(USkeleton* SourceSkeleton, USkeleton* TargetSkeleton)
{
	if (!SourceSkeleton || !TargetSkeleton)
	{
		return 0;
	}
	if (SourceSkeleton == TargetSkeleton)
	{
		return 0;
	}

	int32 TransferredCount = 0;
	const TArray<TObjectPtr<UBlendProfile>>& SourceProfiles = SourceSkeleton->BlendProfiles;
	const FReferenceSkeleton& TargetRefSkeleton = TargetSkeleton->GetReferenceSkeleton();

	// 遍历所有源BlendProfile
	for (UBlendProfile* SourceProfile : SourceProfiles)
	{
		if (!SourceProfile)
		{
			continue;
		}

		FName ProfileName = FName(*SourceProfile->GetName());

		// 检查目标骨架是否已有同名BlendProfile，如果有则先删除以实现 override
		UBlendProfile* ExistingProfile = TargetSkeleton->GetBlendProfile(ProfileName);
		if (ExistingProfile)
		{
			// 从目标骨架的 BlendProfiles 数组中移除
			TargetSkeleton->BlendProfiles.Remove(ExistingProfile);
		}

		// 创建新的BlendProfile
		UBlendProfile* NewProfile = TargetSkeleton->CreateNewBlendProfile(ProfileName);
		if (!NewProfile)
		{
			continue;
		}
		//设置Mode（三种枚举之一BlendMask）
		NewProfile->Mode = SourceProfile->Mode;
		// 复制骨骼条目
		int32 MappedBoneCount = 0;
		for (int32 EntryIdx = 0; EntryIdx < SourceProfile->GetNumBlendEntries(); ++EntryIdx)
		{
			const FBlendProfileBoneEntry& SourceEntry = SourceProfile->GetEntry(EntryIdx);
			// 获取源骨骼名称
			FName SourceBoneName = SourceEntry.BoneReference.BoneName;
			if (SourceBoneName == NAME_None)
			{
				continue;
			}
			// 在目标骨架中查找对应的骨骼
			int32 TargetBoneIndex = TargetRefSkeleton.FindBoneIndex(SourceBoneName);
			if (TargetBoneIndex != INDEX_NONE)
			{
				NewProfile->SetBoneBlendScale(TargetBoneIndex, SourceEntry.BlendScale, false, true);
				MappedBoneCount++;
			}
		}
		TransferredCount++;
		UE_LOG(LogTemp, Log, TEXT("Successfully transferred BlendProfile '%s' with %d bones mapped"),
			   *ProfileName.ToString(), MappedBoneCount);
	}

	// 标记目标骨架为脏状态
	if (TransferredCount > 0)
	{
		TargetSkeleton->MarkPackageDirty();
	}
	return TransferredCount;
}

//拷贝骨骼蒙太奇插槽
int32 UEUBFunctionLibrary::CopyMontageSlots(USkeleton* SourceSkeleton, USkeleton* TargetSkeleton)
{
	// 校验源和目标骨架有效性
	if (!SourceSkeleton || !TargetSkeleton)
	{
		UE_LOG(LogTemp, Warning, TEXT("CopyMontageSlots: Source or Target Skeleton is null"));
		return 0;
	}

	// 避免源和目标为同一骨架
	if (SourceSkeleton == TargetSkeleton)
	{
		UE_LOG(LogTemp, Warning, TEXT("CopyMontageSlots: Source and Target are the same skeleton"));
		return 0;
	}

	int32 CopiedCount = 0;
	// 获取源骨架的所有蒙太奇插槽
	const TArray<FAnimSlotGroup>& SourceSlotGroups = SourceSkeleton->GetSlotGroups();
	const FReferenceSkeleton& TargetSlotGroups = TargetSkeleton->GetReferenceSkeleton();

	// 遍历源骨架的每个蒙太奇插槽
	for (const FAnimSlotGroup& SourceSlotGroup : SourceSlotGroups)
	{
		FName SlotName = SourceSlotGroup.GroupName;
		// 跳过无名插槽
		if (SlotName == NAME_None)
		{
			UE_LOG(LogTemp, Warning, TEXT("Skipping unnamed montage slot in source skeleton"));
			continue;
		}

		// 检查目标骨架是否已存在同名插槽
		FName SlotGroupName = FName(SourceSlotGroup.GroupName);
		//int32 ExistingSlotIndex = TargetSkeleton->GetSlotGroupName(SlotName);
		if (TargetSkeleton->GetSlotGroupName(SlotGroupName) == SlotName)
		{
			UE_LOG(LogTemp, Warning, TEXT("Montage slot '%s' already exists in target skeleton, skipping"), *SlotName.ToString());
			continue;
		}

		// 复制插槽属性并添加到目标骨架
		FAnimSlotGroup NewSlot = SourceSlotGroup;
		// 确保插槽名称正确（避免源数据中可能的异常）
		NewSlot.GroupName = SlotName;
		// 添加到目标骨架的插槽列表
		TargetSkeleton->AddSlotGroupName(NewSlot.GroupName);

		CopiedCount++;
		//UE_LOG(LogTemp, Log, TEXT("Successfully copied montage slot '%s' (BlendIn: %.2f, BlendOut: %.2f)"),
		//*SlotName.ToString(), NewSlot.BlendInTime, NewSlot.BlendOutTime);
	}

	// 若有复制内容，标记目标骨架为脏状态（触发保存）
	if (CopiedCount > 0)
	{
		TargetSkeleton->MarkPackageDirty();
	}

	return CopiedCount;
}

int32 UEUBFunctionLibrary::CopySkeletonSockets(USkeleton* SourceSkeleton, USkeleton* TargetSkeleton)
{
    UE_LOG(LogTemp, Log, TEXT("=== Starting CopySkeletonSockets ==="));
    UE_LOG(LogTemp, Log, TEXT("Source Skeleton: %s (Path: %s)"), 
        *GetNameSafe(SourceSkeleton), *GetPathNameSafe(SourceSkeleton));
    UE_LOG(LogTemp, Log, TEXT("Target Skeleton: %s (Path: %s)"), 
        *GetNameSafe(TargetSkeleton), *GetPathNameSafe(TargetSkeleton));

    // 1. 校验有效性
    if (!SourceSkeleton || !TargetSkeleton)
    {
        UE_LOG(LogTemp, Error, TEXT("SourceSkeleton or TargetSkeleton is null."));
        return 0;
    }
    if (SourceSkeleton == TargetSkeleton)
    {
        UE_LOG(LogTemp, Warning, TEXT("Source and Target are the same skeleton."));
        return 0;
    }

    // 2. 准备引用骨骼数据
    const FReferenceSkeleton& TargetRefSkeleton = TargetSkeleton->GetReferenceSkeleton();

    int32 CopiedCount = 0;

    // 3. 遍历源骨骼的所有 Sockets
    for (USkeletalMeshSocket* SourceSocket : SourceSkeleton->Sockets)
    {
        if (!SourceSocket) continue;

        FName SocketName     = SourceSocket->SocketName;
        FName SourceBoneName = SourceSocket->BoneName;

        if (SocketName == NAME_None) 
        {
            UE_LOG(LogTemp, Warning, TEXT("Skipped unnamed socket."));
            continue;
        }

        // 验证目标骨骼是否存在该骨骼
        if (TargetRefSkeleton.FindBoneIndex(SourceBoneName) == INDEX_NONE)
        {
            UE_LOG(LogTemp, Warning, TEXT("Socket '%s' bone '%s' is not in target skeleton."),
                *SocketName.ToString(), *SourceBoneName.ToString());
            continue;
        }

        // 查找目标骨骼是否已有同名 Socket
        USkeletalMeshSocket* ExistingSocket = nullptr;
        for (USkeletalMeshSocket* TargetSocket : TargetSkeleton->Sockets)
        {
            if (TargetSocket && TargetSocket->SocketName == SocketName)
            {
                ExistingSocket = TargetSocket;
                break;
            }
        }

        if (ExistingSocket)
        {
            // 覆盖属性
            ExistingSocket->BoneName         = SourceSocket->BoneName;
            ExistingSocket->RelativeLocation = SourceSocket->RelativeLocation;
            ExistingSocket->RelativeRotation = SourceSocket->RelativeRotation;
            ExistingSocket->RelativeScale    = SourceSocket->RelativeScale;
            UE_LOG(LogTemp, Log, TEXT("Overwritten socket '%s' in target skeleton."), *SocketName.ToString());
        }
        else
        {
            // 新增 Socket
            USkeletalMeshSocket* NewSocket = DuplicateObject<USkeletalMeshSocket>(SourceSocket, TargetSkeleton);
            TargetSkeleton->Sockets.Add(NewSocket);
            UE_LOG(LogTemp, Log, TEXT("Added new socket '%s' to target skeleton."), *SocketName.ToString());
        }

        CopiedCount++;
    }

    // 4. 更新目标骨骼刷新编辑器 UI
    if (CopiedCount > 0)
    {
        TargetSkeleton->Modify();
        TargetSkeleton->MarkPackageDirty();
        TargetSkeleton->PostEditChange();

        UE_LOG(LogTemp, Log, TEXT("Copied %d sockets to target skeleton."), CopiedCount);
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("No sockets copied."));
    }

    UE_LOG(LogTemp, Log, TEXT("=== Copy Finished ==="));
    return CopiedCount;
}

bool  UEUBFunctionLibrary::CopySkeletalMeshPhysicsAsset(USkeletalMesh* SourceMesh, USkeletalMesh* TargetMesh,const FString& AssetPath, bool bOverwriteExisting)
{
    // 1. 校验源和目标网格体有效性
    if (!SourceMesh || !TargetMesh)
    {
        UE_LOG(LogTemp, Warning, TEXT("CopySkeletalMeshPhysicsAsset: Source or Target SkeletalMesh is null"));
        return false;
    }

    // 2. 避免源和目标为同一网格体
    if (SourceMesh == TargetMesh)
    {
        UE_LOG(LogTemp, Warning, TEXT("CopySkeletalMeshPhysicsAsset: Source and Target are the same mesh"));
        return false;
    }

    // 3. 获取源网格体的物理资产
    UPhysicsAsset* SourcePhysicsAsset = SourceMesh->GetPhysicsAsset();
    if (!SourcePhysicsAsset)
    {
        UE_LOG(LogTemp, Warning, TEXT("CopySkeletalMeshPhysicsAsset: Source mesh has no physics asset"));
        return false;
    }

    // 4. 检查目标网格体现有物理资产，根据bOverwriteExisting决定是否跳过
    UPhysicsAsset* TargetExistingPhysicsAsset = TargetMesh->GetPhysicsAsset();
    if (TargetExistingPhysicsAsset && !bOverwriteExisting)
    {
        UE_LOG(LogTemp, Warning, TEXT("CopySkeletalMeshPhysicsAsset: Target mesh already has a physics asset. Use bOverwriteExisting=true to replace it"));
        return false;
    }

    // 5. 从传入的AssetPath中提取资产名称并构造物理资产名称
    // 处理格式如：/Game/Path/AssetName.AssetName 的路径
    FString CleanPackagePath = AssetPath;
    FString AssetName;

    // 检查是否包含点号（表示有重复的资产名称）
    int32 DotIndex = AssetPath.Find(TEXT("."), ESearchCase::IgnoreCase, ESearchDir::FromEnd);
    if (DotIndex != INDEX_NONE)
    {
        // 提取点号前的完整路径作为包路径
        CleanPackagePath = AssetPath.Left(DotIndex);

        // 从包路径中提取资产名称
        TArray<FString> PathParts;
        CleanPackagePath.ParseIntoArray(PathParts, TEXT("/"), true);
        AssetName = PathParts.Last();
    }
    else
    {
        // 没有点号，直接解析路径
        TArray<FString> PathParts;
        AssetPath.ParseIntoArray(PathParts, TEXT("/"), true);
        AssetName = PathParts.Last();
    }

    // 构造物理资产名称：动态替换前缀为PHYS_
    FString PhysAssetName;
    FString CurrentPrefix = GetPrefixFromString(AssetName);

    if (!CurrentPrefix.IsEmpty())
    {
        // 有前缀，替换为PHYS_
        FString NameWithoutPrefix = AssetName.Mid(CurrentPrefix.Len() + 1); // +1 跳过下划线
        PhysAssetName = TEXT("PHYS_") + NameWithoutPrefix;
    }
    else
    {
        // 没有前缀，直接添加PHYS_前缀
        PhysAssetName = TEXT("PHYS_") + AssetName;
    }

    // 构造保存路径：与原资产在同一目录下
    FString DirectoryPath = FPackageName::GetLongPackagePath(CleanPackagePath);
    FString SavePath = DirectoryPath + TEXT("/") + PhysAssetName;

    // 创建物理资产副本
    UPhysicsAsset* NewPhysicsAsset = DuplicateObject<UPhysicsAsset>(SourcePhysicsAsset, TargetMesh->GetPackage(), FName(PhysAssetName));

    if (!NewPhysicsAsset)
    {
        UE_LOG(LogTemp, Error, TEXT("CopySkeletalMeshPhysicsAsset: Failed to duplicate physics asset from source"));
        return false;
    }

    // 保存物理资产到指定路径
    bool bSaveSuccess = SavePhysicalAsset(NewPhysicsAsset, SavePath);
    if (!bSaveSuccess)
    {
        UE_LOG(LogTemp, Error, TEXT("CopySkeletalMeshPhysicsAsset: Failed to save physics asset"));
        return false;
    }

    // 重新加载保存的物理资产
    UPhysicsAsset* SavedPhysicsAsset = LoadObject<UPhysicsAsset>(nullptr, *SavePath);
    if (!SavedPhysicsAsset)
    {
        UE_LOG(LogTemp, Error, TEXT("CopySkeletalMeshPhysicsAsset: Failed to reload saved physics asset"));
        return false;
    }

    // 6. 校验物理资产与目标网格体的骨骼兼容性
    const FReferenceSkeleton& TargetRefSkeleton = TargetMesh->GetRefSkeleton();
    for (const USkeletalBodySetup* BodySetup : SavedPhysicsAsset->SkeletalBodySetups)
    {
        if (!BodySetup || BodySetup->BoneName == NAME_None)
            continue;

        // 检查物理资产中的骨骼在目标网格体中是否存在
        if (TargetRefSkeleton.FindBoneIndex(BodySetup->BoneName) == INDEX_NONE)
        {
            UE_LOG(LogTemp, Warning, TEXT("Physics asset body '%s' references bone '%s' (not found in target mesh)"),
                *BodySetup->GetName(), *BodySetup->BoneName.ToString());
        }
    }

    // 8. 将保存的物理资产关联到目标网格体
    TargetMesh->SetPhysicsAsset(SavedPhysicsAsset);

    // 9. 刷新目标网格体的物理资产缓存
    TargetMesh->InvalidateDeriveDataCacheGUID();
    TargetMesh->MarkPackageDirty();

    UE_LOG(LogTemp, Log, TEXT("CopySkeletalMeshPhysicsAsset: Successfully completed"));
    return true;
}

bool UEUBFunctionLibrary::SavePhysicalAsset(const UPhysicsAsset* SourcePhysicsAsset, const FString& AssetPath)
{
    if (!SourcePhysicsAsset) return false;

    FString PackageName = AssetPath;
    FString PackageFilename;

    if (!FPackageName::TryConvertLongPackageNameToFilename(PackageName, PackageFilename, FPackageName::GetAssetPackageExtension()))
    {
       UE_LOG(LogTemp, Error, TEXT("Invalid asset path: %s"), *PackageName);
       return false;
    }

    // 获取 Asset 名（包里对象的名字）
    FString AssetName = FPackageName::GetLongPackageAssetName(PackageName);

    // 创建 Package
    UPackage* Package = CreatePackage(*PackageName);
    Package->FullyLoad();

    // 创建新 PhysicsAsset
    UPhysicsAsset* NewPhysicsAsset = DuplicateObject<UPhysicsAsset>(SourcePhysicsAsset, Package, *AssetName);
    if (!NewPhysicsAsset)
    {
       UE_LOG(LogTemp, Error, TEXT("Failed to duplicate PhysicsAsset"));
       return false;
    }

    Package->MarkPackageDirty();
    FAssetRegistryModule::AssetCreated(NewPhysicsAsset);

    // 使用EditorAssetLibrary保存资产
    bool bSuccess = UEditorAssetLibrary::SaveAsset(AssetPath, false);

    return bSuccess;
}

void UEUBFunctionLibrary::FocusAndMaybeOpenAsset(const FString& AssetPath, bool bOpen)
{
	UObject* Asset = LoadObject<UObject>(nullptr, *AssetPath);
	if (!Asset) return;

	// 1) 定位到内容浏览器并选中
	TArray<UObject*> ToSync; ToSync.Add(Asset);
	GEditor->SyncBrowserToObjects(ToSync);

	// 2) 可选：打开资源编辑器（动画序列会打开动画编辑器）
	if (bOpen)
	{
		if (UAssetEditorSubsystem* AES = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>())
		{
			AES->OpenEditorForAsset(Asset);
		}
	}
}

namespace
{
    FORCEINLINE bool ContainsAny(const FString& Name, const TArray<FString>& Needles, ESearchCase::Type Case)
    {
        if (Needles.Num() == 0) return true; // 为空表示不过滤（全包含）
        for (const FString& S : Needles)
        {
            if (!S.IsEmpty() && Name.Contains(S, Case))
            {
                return true;
            }
        }
        return false;
    }

    FORCEINLINE bool ContainsNone(const FString& Name, const TArray<FString>& Needles, ESearchCase::Type Case)
    {
        for (const FString& S : Needles)
        {
            if (!S.IsEmpty() && Name.Contains(S, Case))
            {
                return false;
            }
        }
        return true;
    }
}

TArray<FAssetData> UEUBFunctionLibrary::FindAssetsByNameFilters(
    const FString& InPath,
    const TArray<FString>& IncludeSubstrings,
    const TArray<FString>& ExcludeSubstrings)
{
    TArray<FAssetData> Result;

    if (InPath.IsEmpty())
    {
        return Result;
    }

    // 规范化路径：AssetRegistry 期望 "/Game/Path"（不带末尾斜杠）
    FString PackagePath = InPath;
    if (PackagePath.EndsWith(TEXT("/")))
    {
        PackagePath.LeftChopInline(1);
    }
    if (!PackagePath.StartsWith(TEXT("/")))
    {
        // 非长包路径则直接返回空（需要 /Game 开头）
        return Result;
    }

    IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();

    // 递归获取路径下全部资产（含子目录），不限制仅磁盘上
    TArray<FAssetData> All;
    AR.GetAssetsByPath(FName(*PackagePath), All, /*bRecursive*/ true, /*bIncludeOnlyOnDiskAssets*/ false);

    Result.Reserve(All.Num());

    const ESearchCase::Type Case = ESearchCase::IgnoreCase; // 忽略大小写
    for (const FAssetData& AD : All)
    {
        const FString Name = AD.AssetName.ToString();

        // 规则：包含关键词数组为“任一命中即可”；排除关键词数组为“任一命中则丢弃”
        if (ContainsAny(Name, IncludeSubstrings, Case) && ContainsNone(Name, ExcludeSubstrings, Case))
        {
            Result.Add(AD);
        }
    }

    // 稳定输出：按名称排序
    Result.Sort([](const FAssetData& A, const FAssetData& B)
    {
        return A.AssetName.LexicalLess(B.AssetName);
    });

    return Result;
}

void UEUBFunctionLibrary::LoadAssetsFromAssetData(const TArray<FAssetData>& InAssetData, TArray<UObject*>& OutAssets)
{
    OutAssets.Reset(InAssetData.Num());
    for (const FAssetData& AD : InAssetData)
    {
        if (UObject* Obj = AD.FastGetAsset())
        {
            OutAssets.Add(Obj);
        }
    }
}

#pragma region TextureSettingsCopy
bool UEUBFunctionLibrary::CopyAllTextureSettings(UTexture* SourceTexture, UTexture* DestTexture, bool bUpdateResource)
{
    // 1. 验证输入参数
    if (!SourceTexture || !DestTexture)
    {
        UE_LOG(LogTemp, Warning, TEXT("CopyAllTextureSettings: Source or destination texture is null"));
        return false;
    }

    if (SourceTexture == DestTexture)
    {
        UE_LOG(LogTemp, Warning, TEXT("CopyAllTextureSettings: Source and destination are the same texture"));
        return false;
    }

    // 2. 标记要修改（用于编辑器undo/redo）
    DestTexture->Modify();

    // 3. 开始修改前的通知
    DestTexture->PreEditChange(nullptr);

    // 4. 复制运行时属性
    DestTexture->LODBias = SourceTexture->LODBias;
    DestTexture->CompressionSettings = SourceTexture->CompressionSettings;
    DestTexture->Filter = SourceTexture->Filter;
    DestTexture->MipLoadOptions = SourceTexture->MipLoadOptions;
    DestTexture->VirtualTextureStreamingPriority = SourceTexture->VirtualTextureStreamingPriority;
    DestTexture->VirtualTexturePrefetchMips = SourceTexture->VirtualTexturePrefetchMips;
    DestTexture->CookPlatformTilingSettings = SourceTexture->CookPlatformTilingSettings;
    DestTexture->bOodlePreserveExtremes = SourceTexture->bOodlePreserveExtremes;
    DestTexture->LODGroup = SourceTexture->LODGroup;
    DestTexture->Downscale = SourceTexture->Downscale;
    DestTexture->DownscaleOptions = SourceTexture->DownscaleOptions;
    DestTexture->Availability = SourceTexture->Availability;
    DestTexture->SRGB = SourceTexture->SRGB;
    DestTexture->bNoTiling = SourceTexture->bNoTiling;
    DestTexture->VirtualTextureStreaming = SourceTexture->VirtualTextureStreaming;
    DestTexture->bUseVirtualTextureStreamingPriority = SourceTexture->bUseVirtualTextureStreamingPriority;
    DestTexture->CompressionYCoCg = SourceTexture->CompressionYCoCg;
    DestTexture->bNotOfflineProcessed = SourceTexture->bNotOfflineProcessed;

#if WITH_EDITORONLY_DATA
    // 5. 复制编辑器专用属性
    DestTexture->AdjustBrightness = SourceTexture->AdjustBrightness;
    DestTexture->AdjustBrightnessCurve = SourceTexture->AdjustBrightnessCurve;
    DestTexture->AdjustVibrance = SourceTexture->AdjustVibrance;
    DestTexture->AdjustSaturation = SourceTexture->AdjustSaturation;
    DestTexture->AdjustRGBCurve = SourceTexture->AdjustRGBCurve;
    DestTexture->AdjustHue = SourceTexture->AdjustHue;
    DestTexture->AdjustMinAlpha = SourceTexture->AdjustMinAlpha;
    DestTexture->AdjustMaxAlpha = SourceTexture->AdjustMaxAlpha;
    DestTexture->CompressionNoAlpha = SourceTexture->CompressionNoAlpha;
    DestTexture->CompressionForceAlpha = SourceTexture->CompressionForceAlpha;
    DestTexture->CompressionNone = SourceTexture->CompressionNone;
    DestTexture->CompressFinal = SourceTexture->CompressFinal;
    DestTexture->DeferCompression = SourceTexture->DeferCompression;
    DestTexture->LossyCompressionAmount = SourceTexture->LossyCompressionAmount;
    DestTexture->OodleTextureSdkVersion = SourceTexture->OodleTextureSdkVersion;
    DestTexture->MaxTextureSize = SourceTexture->MaxTextureSize;
    DestTexture->CompressionQuality = SourceTexture->CompressionQuality;
    DestTexture->CompressionCacheId = SourceTexture->CompressionCacheId;
    DestTexture->bDoScaleMipsForAlphaCoverage = SourceTexture->bDoScaleMipsForAlphaCoverage;
    DestTexture->AlphaCoverageThresholds = SourceTexture->AlphaCoverageThresholds;
    DestTexture->bUseNewMipFilter = SourceTexture->bUseNewMipFilter;
    DestTexture->bPreserveBorder = SourceTexture->bPreserveBorder;
    DestTexture->bFlipGreenChannel = SourceTexture->bFlipGreenChannel;
    DestTexture->PowerOfTwoMode = SourceTexture->PowerOfTwoMode;
    DestTexture->PaddingColor = SourceTexture->PaddingColor;
    DestTexture->bPadWithBorderColor = SourceTexture->bPadWithBorderColor;
    DestTexture->ResizeDuringBuildX = SourceTexture->ResizeDuringBuildX;
    DestTexture->ResizeDuringBuildY = SourceTexture->ResizeDuringBuildY;
    DestTexture->bChromaKeyTexture = SourceTexture->bChromaKeyTexture;
    DestTexture->ChromaKeyThreshold = SourceTexture->ChromaKeyThreshold;
    DestTexture->ChromaKeyColor = SourceTexture->ChromaKeyColor;
    DestTexture->MipGenSettings = SourceTexture->MipGenSettings;
    DestTexture->SetCompositeTexture(SourceTexture->GetCompositeTexture());
    DestTexture->CompositeTextureMode = SourceTexture->CompositeTextureMode;
    DestTexture->CompositePower = SourceTexture->CompositePower;
    DestTexture->LayerFormatSettings = SourceTexture->LayerFormatSettings;
    DestTexture->bNormalizeNormals = SourceTexture->bNormalizeNormals;
    DestTexture->bUseLegacyGamma = SourceTexture->bUseLegacyGamma;
    DestTexture->SourceColorSettings = SourceTexture->SourceColorSettings;
#endif

    // 6. 修改完成后的通知
    FPropertyChangedEvent PropertyChangedEvent(nullptr);
    DestTexture->PostEditChangeProperty(PropertyChangedEvent);

    // 7. 更新纹理资源（如果需要）
    if (bUpdateResource)
    {
        DestTexture->UpdateResource();
    }

    UE_LOG(LogTemp, Log, TEXT("Successfully copied all texture settings from '%s' to '%s'"),
           *SourceTexture->GetName(), *DestTexture->GetName());

    return true;
}

#pragma endregion


