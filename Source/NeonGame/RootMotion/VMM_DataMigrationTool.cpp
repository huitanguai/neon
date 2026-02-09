#include "RootMotion/VMM_DataMigrationTool.h"
#include "Engine/AssetManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace.h"
#include "RootMotion/VMM_Types.h"
#include "Tools/NeonLogSetting.h"

// ========== 静态变量初始化 ==========
TArray<FMissingAnimationRecord> UVMM_DataMigrationTool::LastMissingAnimations;

// ========== 主要接口函数 ==========

bool UVMM_DataMigrationTool::MigrateLocomotionData(
    const UVMM_LocomotionData* SourceData,
    UVMM_LocomotionData* TargetData,
    const TArray<FAnimationPrefixRule>& PrefixRules,
    bool bCopyAimOffset,
    bool bCopyAnimations,
    bool bPrintMissingReport,
    bool bOverrideExistingAnimations)
{
    // 参数验证
    if (!SourceData || !TargetData)
    {
       NEON_UE_LOG(nullptr, LogNeonVMM, Error, TEXT("MigrateLocomotionData: 源数据或目标数据为空"));
        return false;
    }

    if (PrefixRules.Num() == 0)
    {
       NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("MigrateLocomotionData: 未提供前缀规则"));
    }

    // 初始化
    LastMissingAnimations.Empty();
    TargetData->Modify();

   NEON_UE_LOG(nullptr, LogNeonVMM, Log, TEXT("开始迁移数据从 %s 到 %s，覆盖模式: %s"), 
        *SourceData->GetName(), *TargetData->GetName(), 
        bOverrideExistingAnimations ? TEXT("是") : TEXT("否"));

    // 执行迁移步骤
    CopyBasicSettings(SourceData, TargetData, PrefixRules);
    
    if (bCopyAimOffset)
    {
        CopyAimOffsetSettings(SourceData, TargetData);
    }

    if (bCopyAnimations)
    {
        CopyAnimationSettings(SourceData, TargetData, PrefixRules, LastMissingAnimations, bOverrideExistingAnimations);
    }

    // 完成迁移
    TargetData->MarkPackageDirty();

    if (bPrintMissingReport)
    {
        PrintMissingAnimationsReport(LastMissingAnimations);
    }

   NEON_UE_LOG(nullptr, LogNeonVMM, Log, TEXT("数据迁移完成，缺失动画数量: %d"), LastMissingAnimations.Num());
    return true;
}

bool UVMM_DataMigrationTool::ValidateAnimationSkeletons(UVMM_LocomotionData* LocomotionData)
{
    if (!LocomotionData)
    {
       NEON_UE_LOG(nullptr, LogNeonVMM, Error, TEXT("ValidateAnimationSkeletons: 运动数据为空"));
        return false;
    }

    // 获取DA骨架
    bool bInvalid = false;
    USkeleton* DASkeleton = LocomotionData->GetSkeleton(bInvalid, nullptr);
    if (!DASkeleton)
    {
       NEON_UE_LOG(nullptr, LogNeonVMM, Error, TEXT("ValidateAnimationSkeletons: 运动数据未设置骨架"));
        return false;
    }

    FString DASkeletonName = DASkeleton->GetName();
   NEON_UE_LOG(nullptr, LogNeonVMM, Log, TEXT("验证骨架一致性，目标骨架: %s"), *DASkeletonName);

    bool bAllMatch = true;
    int32 CheckedCount = 0;
    int32 MismatchCount = 0;

    // 定义骨架检查的Lambda函数
    auto CheckAnimationSkeleton = [&](const UAnimSequence* Anim, const FString& AnimType) -> void
    {
        if (Anim)
        {
            CheckedCount++;
            if (Anim->GetSkeleton() != DASkeleton)
            {
               NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("%s 骨架不匹配 - 动画: %s, 骨架: %s"), 
                    *AnimType, *Anim->GetName(), *Anim->GetSkeleton()->GetName());
                bAllMatch = false;
                MismatchCount++;
            }
        }
    };

    // 检查基础姿势
    CheckAnimationSkeleton(Cast<UAnimSequence>(LocomotionData->GetBasePose()), TEXT("基础姿势 (BasePose)"));

    // @Todo Muchen：IdleParam已弃用
    // 检查待机动画
    /*for (const auto& IdleParam : LocomotionData->GetIdlesParams())
    {
        CheckAnimationSkeleton(Cast<UAnimSequence>(IdleParam.Asset.Get()), TEXT("待机动画 (IdleAnim)"));
    }*/

    // @Todo Muchen：GaitParams已弃用
    // 检查步态动画
    /*for (int32 GaitIndex = 0; GaitIndex < LocomotionData->GetGaitParams().Num(); ++GaitIndex)
    {
        const auto& GaitAnim = LocomotionData->GetGaitParams()[GaitIndex];
        
        // 开始动画
        for (int32 i = 0; i < GaitAnim.StartAnims.Num(); ++i)
        {
            CheckAnimationSkeleton(Cast<UAnimSequence>(GaitAnim.StartAnims[i].Asset.Get()), 
                FString::Printf(TEXT("步态[%d]开始动画[%d] (GaitParams[%d].StartAnims[%d])"), GaitIndex, i, GaitIndex, i));
        }
        
        // 移动动画
        for (int32 i = 0; i < GaitAnim.MovingAnims.Num(); ++i)
        {
            CheckAnimationSkeleton(Cast<UAnimSequence>(GaitAnim.MovingAnims[i].Asset.Get()), 
                FString::Printf(TEXT("步态[%d]移动动画[%d] (GaitParams[%d].MovingAnims[%d])"), GaitIndex, i, GaitIndex, i));
        }
        
        // 转向动画
        for (int32 i = 0; i < GaitAnim.PivotAnims.Num(); ++i)
        {
            CheckAnimationSkeleton(Cast<UAnimSequence>(GaitAnim.PivotAnims[i].Asset.Get()), 
                FString::Printf(TEXT("步态[%d]转向动画[%d] (GaitParams[%d].PivotAnims[%d])"), GaitIndex, i, GaitIndex, i));
        }
        
        // 停止动画（左脚）
        for (const auto& Pair : GaitAnim.StopAnims_LF)
        {
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]停止动画(左脚) (GaitParams[%d].StopAnims_LF)"), GaitIndex, GaitIndex));
        }
        
        // 停止动画（右脚）
        for (const auto& Pair : GaitAnim.StopAnims_RF)
        {
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]停止动画(右脚) (GaitParams[%d].StopAnims_RF)"), GaitIndex, GaitIndex));
        }
        
        // 跳跃动画
        for (int32 i = 0; i < GaitAnim.JumpAnims.Num(); ++i)
        {
            const auto& JumpAnim = GaitAnim.JumpAnims[i];
            CheckAnimationSkeleton(Cast<UAnimSequence>(JumpAnim.JumpStart.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]跳跃开始[%d] (GaitParams[%d].JumpAnims[%d].JumpStart)"), GaitIndex, i, GaitIndex, i));
            CheckAnimationSkeleton(Cast<UAnimSequence>(JumpAnim.JumpLand.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]跳跃着陆[%d] (GaitParams[%d].JumpAnims[%d].JumpLand)"), GaitIndex, i, GaitIndex, i));
            CheckAnimationSkeleton(Cast<UAnimSequence>(JumpAnim.JumpMobileLand.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]跳跃移动着陆[%d] (GaitParams[%d].JumpAnims[%d].JumpMobileLand)"), GaitIndex, i, GaitIndex, i));
            
            for (int32 j = 0; j < JumpAnim.JumpFallings.Num(); ++j)
            {
                CheckAnimationSkeleton(Cast<UAnimSequence>(JumpAnim.JumpFallings[j].Asset.Get()), 
                    FString::Printf(TEXT("步态[%d]跳跃下落[%d][%d] (GaitParams[%d].JumpAnims[%d].JumpFallings[%d])"), GaitIndex, i, j, GaitIndex, i, j));
            }
        }
        
        // 目标开始动画（左脚）
        for (const auto& Pair : GaitAnim.TargetedStartAnims_LF)
        {
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]目标开始动画(左脚)[%s] (GaitParams[%d].TargetedStartAnims_LF[%s])"), GaitIndex, *KeyString, GaitIndex, *KeyString));
        }
        
        // 目标开始动画（右脚）
        for (const auto& Pair : GaitAnim.TargetedStartAnims_RF)
        {
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]目标开始动画(右脚)[%s] (GaitParams[%d].TargetedStartAnims_RF[%s])"), GaitIndex, *KeyString, GaitIndex, *KeyString));
        }
        
        // 目标移动动画
        for (const auto& Pair : GaitAnim.TargetetMovingAnims)
        {
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]目标移动动画[%s] (GaitParams[%d].TargetetMovingAnims[%s])"), GaitIndex, *KeyString, GaitIndex, *KeyString));
        }
        
        // 目标停止动画（左脚）
        for (const auto& Pair : GaitAnim.TargetetStopAnims_LF)
        {
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]目标停止动画(左脚)[%s] (GaitParams[%d].TargetetStopAnims_LF[%s])"), GaitIndex, *KeyString, GaitIndex, *KeyString));
        }
        
        // 目标停止动画（右脚）
        for (const auto& Pair : GaitAnim.TargetetStopAnims_RF)
        {
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]目标停止动画(右脚)[%s] (GaitParams[%d].TargetetStopAnims_RF[%s])"), GaitIndex, *KeyString, GaitIndex, *KeyString));
        }
        
        // 转换到步行动画（左脚）
        for (const auto& Pair : GaitAnim.ToWalkAnims_LF)
        {
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]转换到步行(左脚)[%s] (GaitParams[%d].ToWalkAnims_LF[%s])"), GaitIndex, *KeyString, GaitIndex, *KeyString));
        }
        
        // 转换到步行动画（右脚）
        for (const auto& Pair : GaitAnim.ToWalkAnims_RF)
        {
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]转换到步行(右脚)[%s] (GaitParams[%d].ToWalkAnims_RF[%s])"), GaitIndex, *KeyString, GaitIndex, *KeyString));
        }
        
        // 转换到跑步动画（左脚）
        for (const auto& Pair : GaitAnim.ToRunAnims_LF)
        {
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]转换到跑步(左脚)[%s] (GaitParams[%d].ToRunAnims_LF[%s])"), GaitIndex, *KeyString, GaitIndex, *KeyString));
        }
        
        // 转换到跑步动画（右脚）
        for (const auto& Pair : GaitAnim.ToRunAnims_RF)
        {
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]转换到跑步(右脚)[%s] (GaitParams[%d].ToRunAnims_RF[%s])"), GaitIndex, *KeyString, GaitIndex, *KeyString));
        }
        
        // 转换到冲刺动画（左脚）
        for (const auto& Pair : GaitAnim.ToSprintAnims_LF)
        {
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]转换到冲刺(左脚)[%s] (GaitParams[%d].ToSprintAnims_LF[%s])"), GaitIndex, *KeyString, GaitIndex, *KeyString));
        }
        
        // 转换到冲刺动画（右脚）
        for (const auto& Pair : GaitAnim.ToSprintAnims_RF)
        {
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.Asset.Get()), 
                FString::Printf(TEXT("步态[%d]转换到冲刺(右脚)[%s] (GaitParams[%d].ToSprintAnims_RF[%s])"), GaitIndex, *KeyString, GaitIndex, *KeyString));
        }
    }*/

    // @Todo Mochen：已废弃，可以删除
    // 检查原地转向动画
    /*for (int32 i = 0; i < LocomotionData->GetTurnInPlaceParamsArray().Num(); ++i)
    {
        CheckAnimationSkeleton(Cast<UAnimSequence>(LocomotionData->GetTurnInPlaceParamsArray()[i].Asset.Get()), 
            FString::Printf(TEXT("原地转向[%d] (TurnInPlaceParams[%d])"), i, i));
    }*/

    // @Todo Mochen：已废弃，可以删除
    // 检查原地跳跃动画
    /*for (int32 i = 0; i < LocomotionData->GetJumpInPlaceParams().Num(); ++i)
    {
        const auto& JumpAnim = LocomotionData->GetJumpInPlaceParams()[i];
        CheckAnimationSkeleton(Cast<UAnimSequence>(JumpAnim.JumpStart.Asset.Get()), 
            FString::Printf(TEXT("原地跳跃开始[%d] (JumpInPlaceParams[%d].JumpStart)"), i, i));
        CheckAnimationSkeleton(Cast<UAnimSequence>(JumpAnim.JumpLand.Asset.Get()), 
            FString::Printf(TEXT("原地跳跃着陆[%d] (JumpInPlaceParams[%d].JumpLand)"), i, i));
        CheckAnimationSkeleton(Cast<UAnimSequence>(JumpAnim.JumpMobileLand.Asset.Get()), 
            FString::Printf(TEXT("原地跳跃移动着陆[%d] (JumpInPlaceParams[%d].JumpMobileLand)"), i, i));
        
        for (int32 j = 0; j < JumpAnim.JumpFallings.Num(); ++j)
        {
            CheckAnimationSkeleton(Cast<UAnimSequence>(JumpAnim.JumpFallings[j].Asset.Get()), 
                FString::Printf(TEXT("原地跳跃下落[%d][%d] (JumpInPlaceParams[%d].JumpFallings[%d])"), i, j, i, j));
        }
    }*/

    // @Todo Mochen：已废弃，可以删除
    // 检查过渡动画
    /*for (const auto& Pair : LocomotionData->GetTransitionParamsMap())
    {
        for (int32 i = 0; i < Pair.Value.MultiParams.Num(); ++i)
        {
            FString KeyString = Pair.Key.ToString();
            CheckAnimationSkeleton(Cast<UAnimSequence>(Pair.Value.MultiParams[i].Asset.Get()), 
                FString::Printf(TEXT("过渡动画[%s][%d] (TransitionParams[%s].MultiParams[%d])"), *KeyString, i, *KeyString, i));
        }
    }*/

    // 输出验证结果
    if (bAllMatch)
    {
       NEON_UE_LOG(nullptr, LogNeonVMM, Log, TEXT("骨架验证通过: 所有 %d 个动画都使用骨架 %s"), CheckedCount, *DASkeletonName);
    }
    else
    {
       NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("骨架验证失败: %d/%d 个动画骨架不匹配"), MismatchCount, CheckedCount);
    }

    return bAllMatch;
}

// ========== 核心迁移逻辑 ==========

void UVMM_DataMigrationTool::CopyBasicSettings(const UVMM_LocomotionData* Source, UVMM_LocomotionData* Target, const TArray<FAnimationPrefixRule>& PrefixRules)
{
    if (!Source || !Target)
    {
        return;
    }

    // 复制基础配置参数，应用前缀规则转换DataName
    FString SourceDataName = Source->GetDataName().ToString();
    FString TransformedDataName = TransformString(SourceDataName, PrefixRules);
    Target->SetDataName(FName(*TransformedDataName));
    
   NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("DataName转换: %s -> %s"), *SourceDataName, *TransformedDataName);
    
    // 复制曲线名称配置，应用前缀规则转换
    FString SourceFootWeightCurveName = Source->GetFootWeightCurveName().ToString();
    FString TransformedFootWeightCurveName = TransformString(SourceFootWeightCurveName, PrefixRules);
    Target->SetFootWeightCurveName(FName(*TransformedFootWeightCurveName));
    
    FString SourceFootPositionCurveName = Source->GetFootPositionCurveName().ToString();
    FString TransformedFootPositionCurveName = TransformString(SourceFootPositionCurveName, PrefixRules);
    Target->SetFootPositionCurveName(FName(*TransformedFootPositionCurveName));
    
    if (SourceFootWeightCurveName != TransformedFootWeightCurveName)
    {
       NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("FootWeightCurveName转换: %s -> %s"), *SourceFootWeightCurveName, *TransformedFootWeightCurveName);
    }
    if (SourceFootPositionCurveName != TransformedFootPositionCurveName)
    {
       NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("FootPositionCurveName转换: %s -> %s"), *SourceFootPositionCurveName, *TransformedFootPositionCurveName);
    }
    
    Target->SetPoseDistanceCurvesNameMap(Source->GetPoseDistanceCurvesNameMap());
    Target->SetPoseSearchBones(Source->PoseSearchBones);
    
    // 复制其他非动画相关的参数
    Target->SetGaitAttributesData(Source->GetGaitAttributesData());
    Target->SetResponseTurnInPlace(Source->CanResponseTurnInPlace());
    Target->SetResponseTurnInPlaceIntervalTime(Source->GetResponseTurnInPlaceIntervalTime());
    Target->SetResponseTurnInPlaceAngleRange(Source->GetResponseTurnInPlaceAngleRange());
    // @Todo Muchen: 已废弃
    /*Target->SetGlobalJumpHeight(Source->GetGlobalJumpHeight());*/
    
   NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("基础设置复制完成"));
}

void UVMM_DataMigrationTool::CopyAimOffsetSettings(const UVMM_LocomotionData* Source, UVMM_LocomotionData* Target)
{
    if (!Source || !Target)
    {
        return;
    }

    // 复制AimOffset BlendSpace
    Target->SetAimOffsetAsset(Source->GetAimOffsetAsset());
    
    // 复制物理骨骼名称
    Target->SetPhysicsBonesName(Source->GetPhysicsBonesName());
    
   NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("瞄准偏移设置复制完成"));
}

void UVMM_DataMigrationTool::CopyAnimationSettings(
    const UVMM_LocomotionData* Source,
    UVMM_LocomotionData* Target,
    const TArray<FAnimationPrefixRule>& PrefixRules,
    TArray<FMissingAnimationRecord>& OutMissingAnimations,
    bool bOverrideExistingAnimations)
{
    if (!Source || !Target)
    {
        return;
    }

    // 获取目标DA的骨架用于验证
    bool bInvalid = false;
    USkeleton* TargetSkeleton = Target->GetSkeleton(bInvalid, nullptr);
    
   NEON_UE_LOG(nullptr, LogNeonVMM, Log, TEXT("开始复制动画设置，覆盖模式: %s"), bOverrideExistingAnimations ? TEXT("是") : TEXT("否"));

    // 1. 复制基础动画
    Target->SetBasePose(Cast<UAnimSequence>(ProcessAnimation(
        Source->GetBasePose(), Target->GetBasePose(), TargetSkeleton, PrefixRules, 
        TEXT("基础姿势"), TEXT("BasePose"), OutMissingAnimations, bOverrideExistingAnimations)));
    
    // 2. 复制待机动画
    // @Todo Muchen：IdleParams已废弃
    /*TArray<FLocomotionParams> IdlesParams = Source->GetIdlesParams();
    TArray<FLocomotionParams> TargetIdlesParams = Target->GetIdlesParams();
    
    for (int32 i = 0; i < IdlesParams.Num(); ++i)
    {
        auto& Param = IdlesParams[i];
        UAnimSequence* ExistingAnim = TargetIdlesParams.IsValidIndex(i) ? 
            Cast<UAnimSequence>(TargetIdlesParams[i].Asset.Get()) : nullptr;
        
        FString Location = FString::Printf(TEXT("IdlesParams[%d]"), i);
        Param.Asset = Cast<UAnimSequence>(ProcessAnimation(
            Param.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
            TEXT("待机动画"), Location, OutMissingAnimations, bOverrideExistingAnimations));
    }
    Target->SetIdlesParams(IdlesParams);*/
    
    // 3. 复制步态动画（使用辅助函数）
    CopyGaitAnimations(Source, Target, TargetSkeleton, PrefixRules, OutMissingAnimations, bOverrideExistingAnimations);
    
    // 4. 复制原地转向动画（使用辅助函数）
    CopyTurnInPlaceAnimations(Source, Target, TargetSkeleton, PrefixRules, OutMissingAnimations, bOverrideExistingAnimations);
    
    // 5. 复制原地跳跃动画（使用辅助函数）
    CopyJumpInPlaceAnimations(Source, Target, TargetSkeleton, PrefixRules, OutMissingAnimations, bOverrideExistingAnimations);
    
    // 6. 复制过渡动画（使用辅助函数）
    CopyTransitionAnimations(Source, Target, TargetSkeleton, PrefixRules, OutMissingAnimations, bOverrideExistingAnimations);
    
   NEON_UE_LOG(nullptr, LogNeonVMM, Log, TEXT("动画设置复制完成"));
}

// ========== 动画处理核心函数 ==========

UAnimationAsset* UVMM_DataMigrationTool::ProcessAnimation(
    UAnimationAsset* SourceAnim,
    UAnimationAsset* ExistingAnim,
    USkeleton* TargetSkeleton,
    const TArray<FAnimationPrefixRule>& PrefixRules,
    const FString& AnimType,
    const FString& Location,
    TArray<FMissingAnimationRecord>& OutMissingAnimations,
    bool bOverrideExisting)
{
    // 如果源动画为空
    if (!SourceAnim)
    {
        // 检查是否可以保留已有动画
        if (!bOverrideExisting && CanKeepExistingAnimation(ExistingAnim, TEXT(""), TargetSkeleton, PrefixRules))
        {
           NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("保留已有动画（源为空）: %s [%s] - %s"), 
                *ExistingAnim->GetName(), *AnimType, *Location);
            return ExistingAnim;
        }
        return nullptr;
    }

    // 尝试转换动画路径
    FString SourcePath = SourceAnim->GetPathName();
    FString TargetPath = TransformAnimationPath(SourcePath, PrefixRules);
    
    if (TargetPath.IsEmpty())
    {
       NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("未找到匹配的前缀规则: %s [%s]"), *SourcePath, *AnimType);
        
        // 检查是否可以保留已有动画
        if (!bOverrideExisting && CanKeepExistingAnimation(ExistingAnim, SourceAnim->GetName(), TargetSkeleton, PrefixRules))
        {
           NEON_UE_LOG(nullptr, LogNeonVMM, Log, TEXT("保留已有动画（无匹配规则）: %s [%s] - %s"), 
                *ExistingAnim->GetName(), *AnimType, *Location);
            return ExistingAnim;
        }
        return nullptr;
    }

    // 尝试加载目标动画
    UAnimationAsset* TargetAnim = Cast<UAnimationAsset>(StaticLoadObject(
        UAnimationAsset::StaticClass(), nullptr, *TargetPath));
    
    if (TargetAnim)
    {
       NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("成功加载目标动画: %s [%s]"), *TargetPath, *AnimType);
        return TargetAnim;
    }
    
    // 加载失败，记录缺失动画
    FString SourceName = SourceAnim->GetName();
    FString TargetName = FPaths::GetBaseFilename(TargetPath);
    RecordMissingAnimation(SourceName, TargetName, AnimType, Location, OutMissingAnimations);
    
    // 检查是否可以保留已有动画
    if (!bOverrideExisting && CanKeepExistingAnimation(ExistingAnim, SourceName, TargetSkeleton, PrefixRules))
    {
       NEON_UE_LOG(nullptr, LogNeonVMM, Log, TEXT("保留符合条件的已有动画: %s [%s] - %s"), 
            *ExistingAnim->GetName(), *AnimType, *Location);
        return ExistingAnim;
    }
    
    return nullptr;
}

// ========== 动画名称和路径处理 ==========

FString UVMM_DataMigrationTool::TransformAnimationPath(const FString& SourcePath, const TArray<FAnimationPrefixRule>& PrefixRules)
{
    FString SourceName = FPaths::GetBaseFilename(SourcePath);
    
    for (const auto& Rule : PrefixRules)
    {
        if (SourceName.StartsWith(Rule.SourcePrefix))
        {
            // 构建新的资源路径
            FString NewPath = SourcePath;
            NewPath = NewPath.Replace(
                *FString::Printf(TEXT("/%s/"), *Rule.SourcePrefix),
                *FString::Printf(TEXT("/%s/"), *Rule.TargetPrefix)
            );
            
            // 替换资源名称中的前缀
            FString NewName = Rule.TargetPrefix + SourceName.Mid(Rule.SourcePrefix.Len());
            int32 LastSlashIndex;
            if (NewPath.FindLastChar('/', LastSlashIndex))
            {
                NewPath = NewPath.Left(LastSlashIndex + 1) + NewName;
            }
            
            return NewPath;
        }
    }
    
    return FString(); // 返回空字符串表示没有匹配的规则
}

FString UVMM_DataMigrationTool::TransformString(const FString& SourceString, const TArray<FAnimationPrefixRule>& PrefixRules)
{
    for (const auto& Rule : PrefixRules)
    {
        if (SourceString.StartsWith(Rule.SourcePrefix))
        {
            // 替换字符串中的前缀
            FString NewString = Rule.TargetPrefix + SourceString.Mid(Rule.SourcePrefix.Len());
            return NewString;
        }
    }
    
    return SourceString; // 返回原字符串表示没有匹配的规则
}

bool UVMM_DataMigrationTool::DoAnimationNamesMatch(const FString& Name1, const FString& Name2, const TArray<FAnimationPrefixRule>& PrefixRules)
{
    for (const auto& Rule : PrefixRules)
    {
        FString CleanName1 = Name1;
        FString CleanName2 = Name2;
        
        // 移除前缀
        if (CleanName1.StartsWith(Rule.SourcePrefix))
        {
            CleanName1 = CleanName1.Mid(Rule.SourcePrefix.Len());
        }
        
        if (CleanName2.StartsWith(Rule.TargetPrefix))
        {
            CleanName2 = CleanName2.Mid(Rule.TargetPrefix.Len());
        }
        else if (CleanName2.StartsWith(Rule.SourcePrefix))
        {
            CleanName2 = CleanName2.Mid(Rule.SourcePrefix.Len());
        }
        
        // 比较清理后的名称
        if (CleanName1.Equals(CleanName2, ESearchCase::IgnoreCase))
        {
            return true;
        }
    }
    
    return false;
}

bool UVMM_DataMigrationTool::CanKeepExistingAnimation(UAnimationAsset* ExistingAnim, const FString& SourceAnimName, 
                                                    USkeleton* TargetSkeleton, const TArray<FAnimationPrefixRule>& PrefixRules)
{
    if (!ExistingAnim || !TargetSkeleton)
    {
        return false;
    }

    UAnimSequence* ExistingAnimSeq = Cast<UAnimSequence>(ExistingAnim);
    if (!ExistingAnimSeq)
    {
        return false;
    }

    // 检查骨架是否匹配
    if (ExistingAnimSeq->GetSkeleton() != TargetSkeleton)
    {
        return false;
    }

    // 如果没有源动画名称，只要骨架匹配就可以保留
    if (SourceAnimName.IsEmpty())
    {
        return true;
    }

    // 检查名称是否匹配（忽略前缀差异）
    return DoAnimationNamesMatch(SourceAnimName, ExistingAnimSeq->GetName(), PrefixRules);
}

// ========== 报告和日志 ==========

void UVMM_DataMigrationTool::RecordMissingAnimation(const FString& SourceName, const FString& TargetName, 
                                                   const FString& AnimType, const FString& Location,
                                                   TArray<FMissingAnimationRecord>& OutMissingAnimations)
{
    OutMissingAnimations.Add(FMissingAnimationRecord(SourceName, TargetName, AnimType, Location));
   NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("缺失动画: %s -> %s [%s] 位置: %s"), 
        *SourceName, *TargetName, *AnimType, *Location);
}

void UVMM_DataMigrationTool::PrintMissingAnimationsReport(const TArray<FMissingAnimationRecord>& MissingAnimations)
{
    if (MissingAnimations.Num() == 0)
    {
       NEON_UE_LOG(nullptr, LogNeonVMM, Log, TEXT("✓ 所有动画资源都找到了对应的目标版本"));
        return;
    }

   NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT(""));
   NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("========== 缺失动画资源报告 =========="));
   NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("总共发现 %d 个缺失的动画资源"), MissingAnimations.Num());
   NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT(""));

    // 按动画类型分组显示
    TMap<FString, TArray<FMissingAnimationRecord>> GroupedByType;
    for (const auto& Record : MissingAnimations)
    {
        GroupedByType.FindOrAdd(Record.AnimationType).Add(Record);
    }

    for (const auto& Pair : GroupedByType)
    {
        const FString& AnimType = Pair.Key;
        const TArray<FMissingAnimationRecord>& Records = Pair.Value;

       NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("【%s】- %d 个缺失:"), *AnimType, Records.Num());

        for (const auto& Record : Records)
        {
           NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("  源动画: %s"), *Record.SourceAnimationName);
           NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("  目标名: %s"), *Record.MissingTargetName);
           NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("  位置: %s"), *Record.LocationDescription);
           NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT(""));
        }
    }

   NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("========================================"));
}

// ========== 辅助函数实现 ==========

void UVMM_DataMigrationTool::CopyGaitAnimations(
    const UVMM_LocomotionData* Source, 
    UVMM_LocomotionData* Target,
    USkeleton* TargetSkeleton,
    const TArray<FAnimationPrefixRule>& PrefixRules,
    TArray<FMissingAnimationRecord>& OutMissingAnimations,
    bool bOverrideExisting)
{
    if (!Source || !Target)
    {
        return;
    }

    // @Todo Muchen：GaitParams已弃用
    TArray<FLocomotionGaitAnims> GaitParams /*= Source->GetGaitParams()*/;
    TArray<FLocomotionGaitAnims> TargetGaitParams /*= Target->GetGaitParams()*/;
    
    for (int32 GaitIndex = 0; GaitIndex < GaitParams.Num(); ++GaitIndex)
    {
        auto& GaitAnim = GaitParams[GaitIndex];
        FLocomotionGaitAnims* TargetGaitAnim = TargetGaitParams.IsValidIndex(GaitIndex) ? &TargetGaitParams[GaitIndex] : nullptr;
        
        // 处理Start动画
        for (int32 i = 0; i < GaitAnim.StartAnims.Num(); ++i)
        {
            auto& StartAnim = GaitAnim.StartAnims[i];
            UAnimSequence* ExistingAnim = (TargetGaitAnim && TargetGaitAnim->StartAnims.IsValidIndex(i)) ?
                Cast<UAnimSequence>(TargetGaitAnim->StartAnims[i].Asset.Get()) : nullptr;
            
            FString Location = FString::Printf(TEXT("GaitParams[%d].StartAnims[%d]"), GaitIndex, i);
            StartAnim.Asset = Cast<UAnimSequence>(ProcessAnimation(
                StartAnim.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("开始动画"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理Moving动画
        for (int32 i = 0; i < GaitAnim.MovingAnims.Num(); ++i)
        {
            auto& MovingAnim = GaitAnim.MovingAnims[i];
            UAnimSequence* ExistingAnim = (TargetGaitAnim && TargetGaitAnim->MovingAnims.IsValidIndex(i)) ?
                Cast<UAnimSequence>(TargetGaitAnim->MovingAnims[i].Asset.Get()) : nullptr;
            
            FString Location = FString::Printf(TEXT("GaitParams[%d].MovingAnims[%d]"), GaitIndex, i);
            MovingAnim.Asset = Cast<UAnimSequence>(ProcessAnimation(
                MovingAnim.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("移动动画"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理Pivot动画
        for (int32 i = 0; i < GaitAnim.PivotAnims.Num(); ++i)
        {
            auto& PivotAnim = GaitAnim.PivotAnims[i];
            UAnimSequence* ExistingAnim = (TargetGaitAnim && TargetGaitAnim->PivotAnims.IsValidIndex(i)) ?
                Cast<UAnimSequence>(TargetGaitAnim->PivotAnims[i].Asset.Get()) : nullptr;
            
            FString Location = FString::Printf(TEXT("GaitParams[%d].PivotAnims[%d]"), GaitIndex, i);
            PivotAnim.Asset = Cast<UAnimSequence>(ProcessAnimation(
                PivotAnim.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("转向动画"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理停止动画（左脚）
        for (auto& Pair : GaitAnim.StopAnims_LF)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->StopAnims_LF.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->StopAnims_LF[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].StopAnims_LF[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("停止动画(左脚)"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理停止动画（右脚）
        for (auto& Pair : GaitAnim.StopAnims_RF)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->StopAnims_RF.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->StopAnims_RF[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].StopAnims_RF[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("停止动画(右脚)"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理目标开始动画（左脚）
        for (auto& Pair : GaitAnim.TargetedStartAnims_LF)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->TargetedStartAnims_LF.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->TargetedStartAnims_LF[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].TargetedStartAnims_LF[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("目标开始动画(左脚)"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理目标开始动画（右脚）
        for (auto& Pair : GaitAnim.TargetedStartAnims_RF)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->TargetedStartAnims_RF.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->TargetedStartAnims_RF[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].TargetedStartAnims_RF[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("目标开始动画(右脚)"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理目标移动动画
        for (auto& Pair : GaitAnim.TargetetMovingAnims)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->TargetetMovingAnims.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->TargetetMovingAnims[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].TargetetMovingAnims[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("目标移动动画"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理目标停止动画（左脚）
        for (auto& Pair : GaitAnim.TargetetStopAnims_LF)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->TargetetStopAnims_LF.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->TargetetStopAnims_LF[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].TargetetStopAnims_LF[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("目标停止动画(左脚)"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理目标停止动画（右脚）
        for (auto& Pair : GaitAnim.TargetetStopAnims_RF)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->TargetetStopAnims_RF.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->TargetetStopAnims_RF[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].TargetetStopAnims_RF[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("目标停止动画(右脚)"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理转换到步行动画（左脚）
        for (auto& Pair : GaitAnim.ToWalkAnims_LF)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->ToWalkAnims_LF.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->ToWalkAnims_LF[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].ToWalkAnims_LF[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("转换到步行(左脚)"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理转换到步行动画（右脚）
        for (auto& Pair : GaitAnim.ToWalkAnims_RF)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->ToWalkAnims_RF.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->ToWalkAnims_RF[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].ToWalkAnims_RF[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("转换到步行(右脚)"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理转换到跑步动画（左脚）
        for (auto& Pair : GaitAnim.ToRunAnims_LF)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->ToRunAnims_LF.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->ToRunAnims_LF[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].ToRunAnims_LF[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("转换到跑步(左脚)"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理转换到跑步动画（右脚）
        for (auto& Pair : GaitAnim.ToRunAnims_RF)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->ToRunAnims_RF.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->ToRunAnims_RF[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].ToRunAnims_RF[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("转换到跑步(右脚)"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理转换到冲刺动画（左脚）
        for (auto& Pair : GaitAnim.ToSprintAnims_LF)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->ToSprintAnims_LF.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->ToSprintAnims_LF[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].ToSprintAnims_LF[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("转换到冲刺(左脚)"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理转换到冲刺动画（右脚）
        for (auto& Pair : GaitAnim.ToSprintAnims_RF)
        {
            UAnimSequence* ExistingAnim = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->ToSprintAnims_RF.Contains(Pair.Key))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetGaitAnim->ToSprintAnims_RF[Pair.Key].Asset.Get());
            }
            
            FString KeyString = UEnum::GetValueAsString(Pair.Key);
            FString Location = FString::Printf(TEXT("GaitParams[%d].ToSprintAnims_RF[%s]"), GaitIndex, *KeyString);
            Pair.Value.Asset = Cast<UAnimSequence>(ProcessAnimation(
                Pair.Value.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("转换到冲刺(右脚)"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 处理跳跃动画
        for (int32 i = 0; i < GaitAnim.JumpAnims.Num(); ++i)
        {
            auto& JumpAnim = GaitAnim.JumpAnims[i];
            
            // 获取已有的跳跃动画
            UAnimSequence* ExistingJumpStart = nullptr;
            UAnimSequence* ExistingJumpLand = nullptr;
            UAnimSequence* ExistingJumpMobileLand = nullptr;
            if (TargetGaitAnim && TargetGaitAnim->JumpAnims.IsValidIndex(i))
            {
                ExistingJumpStart = Cast<UAnimSequence>(TargetGaitAnim->JumpAnims[i].JumpStart.Asset.Get());
                ExistingJumpLand = Cast<UAnimSequence>(TargetGaitAnim->JumpAnims[i].JumpLand.Asset.Get());
                ExistingJumpMobileLand = Cast<UAnimSequence>(TargetGaitAnim->JumpAnims[i].JumpMobileLand.Asset.Get());
            }
            
            FString Location = FString::Printf(TEXT("GaitParams[%d].JumpAnims[%d].JumpStart"), GaitIndex, i);
            JumpAnim.JumpStart.Asset = Cast<UAnimSequence>(ProcessAnimation(
                JumpAnim.JumpStart.Asset, ExistingJumpStart, TargetSkeleton, PrefixRules, 
                TEXT("跳跃开始"), Location, OutMissingAnimations, bOverrideExisting));
            
            FString Location2 = FString::Printf(TEXT("GaitParams[%d].JumpAnims[%d].JumpLand"), GaitIndex, i);
            JumpAnim.JumpLand.Asset = Cast<UAnimSequence>(ProcessAnimation(
                JumpAnim.JumpLand.Asset, ExistingJumpLand, TargetSkeleton, PrefixRules, 
                TEXT("跳跃着陆"), Location2, OutMissingAnimations, bOverrideExisting));
            
            FString Location3 = FString::Printf(TEXT("GaitParams[%d].JumpAnims[%d].JumpMobileLand"), GaitIndex, i);
            JumpAnim.JumpMobileLand.Asset = Cast<UAnimSequence>(ProcessAnimation(
                JumpAnim.JumpMobileLand.Asset, ExistingJumpMobileLand, TargetSkeleton, PrefixRules, 
                TEXT("跳跃移动着陆"), Location3, OutMissingAnimations, bOverrideExisting));
            
            // 处理JumpFallings数组
            for (int32 j = 0; j < JumpAnim.JumpFallings.Num(); ++j)
            {
                auto& FallingAnim = JumpAnim.JumpFallings[j];
                UAnimSequence* ExistingFallingAnim = nullptr;
                if (TargetGaitAnim && TargetGaitAnim->JumpAnims.IsValidIndex(i) && 
                    TargetGaitAnim->JumpAnims[i].JumpFallings.IsValidIndex(j))
                {
                    ExistingFallingAnim = Cast<UAnimSequence>(TargetGaitAnim->JumpAnims[i].JumpFallings[j].Asset.Get());
                }
                
                FString Location4 = FString::Printf(TEXT("GaitParams[%d].JumpAnims[%d].JumpFallings[%d]"), GaitIndex, i, j);
                FallingAnim.Asset = Cast<UAnimSequence>(ProcessAnimation(
                    FallingAnim.Asset, ExistingFallingAnim, TargetSkeleton, PrefixRules, 
                    TEXT("跳跃下落"), Location4, OutMissingAnimations, bOverrideExisting));
            }
        }
    }
    // @muchen ：GaitParams已废弃
    /*Target->SetGaitParams(GaitParams);*/
    
   NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("步态动画复制完成"));
}

void UVMM_DataMigrationTool::CopyTurnInPlaceAnimations(
    const UVMM_LocomotionData* Source, 
    UVMM_LocomotionData* Target,
    USkeleton* TargetSkeleton,
    const TArray<FAnimationPrefixRule>& PrefixRules,
    TArray<FMissingAnimationRecord>& OutMissingAnimations,
    bool bOverrideExisting)
{
    if (!Source || !Target)
    {
        return;
    }

    // @Todo Muchen：已废弃，可以删掉
    /*TArray<FLocomotionParams> TurnInPlaceParams = Source->GetTurnInPlaceParamsArray();
    TArray<FLocomotionParams> TargetTurnInPlaceParams = Target->GetTurnInPlaceParamsArray();
    
    for (int32 i = 0; i < TurnInPlaceParams.Num(); ++i)
    {
        auto& TurnAnim = TurnInPlaceParams[i];
        UAnimSequence* ExistingAnim = TargetTurnInPlaceParams.IsValidIndex(i) ?
            Cast<UAnimSequence>(TargetTurnInPlaceParams[i].Asset.Get()) : nullptr;
        
        FString Location = FString::Printf(TEXT("TurnInPlaceParams[%d]"), i);
        TurnAnim.Asset = Cast<UAnimSequence>(ProcessAnimation(
            TurnAnim.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
            TEXT("原地转向"), Location, OutMissingAnimations, bOverrideExisting));
    }
    Target->SetTurnInPlaceParams(TurnInPlaceParams);*/
    
   NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("原地转向动画复制完成"));
}

void UVMM_DataMigrationTool::CopyJumpInPlaceAnimations(
    const UVMM_LocomotionData* Source, 
    UVMM_LocomotionData* Target,
    USkeleton* TargetSkeleton,
    const TArray<FAnimationPrefixRule>& PrefixRules,
    TArray<FMissingAnimationRecord>& OutMissingAnimations,
    bool bOverrideExisting)
{
    if (!Source || !Target)
    {
        return;
    }

    // @Todo Muchen：JumpParams 已废弃
    /*TArray<FLocomotionJumpAnims> JumpParams = Source->GetJumpInPlaceParams();
    TArray<FLocomotionJumpAnims> TargetJumpParams = Target->GetJumpInPlaceParams();
    
    for (int32 i = 0; i < JumpParams.Num(); ++i)
    {
        auto& JumpAnim = JumpParams[i];
        
        // 获取已有的跳跃动画
        UAnimSequence* ExistingJumpStart = nullptr;
        UAnimSequence* ExistingJumpLand = nullptr;
        UAnimSequence* ExistingJumpMobileLand = nullptr;
        if (TargetJumpParams.IsValidIndex(i))
        {
            ExistingJumpStart = Cast<UAnimSequence>(TargetJumpParams[i].JumpStart.Asset.Get());
            ExistingJumpLand = Cast<UAnimSequence>(TargetJumpParams[i].JumpLand.Asset.Get());
            ExistingJumpMobileLand = Cast<UAnimSequence>(TargetJumpParams[i].JumpMobileLand.Asset.Get());
        }
        
        FString Location = FString::Printf(TEXT("JumpInPlaceParams[%d].JumpStart"), i);
        JumpAnim.JumpStart.Asset = Cast<UAnimSequence>(ProcessAnimation(
            JumpAnim.JumpStart.Asset, ExistingJumpStart, TargetSkeleton, PrefixRules, 
            TEXT("原地跳跃开始"), Location, OutMissingAnimations, bOverrideExisting));
        
        FString Location2 = FString::Printf(TEXT("JumpInPlaceParams[%d].JumpLand"), i);
        JumpAnim.JumpLand.Asset = Cast<UAnimSequence>(ProcessAnimation(
            JumpAnim.JumpLand.Asset, ExistingJumpLand, TargetSkeleton, PrefixRules, 
            TEXT("原地跳跃着陆"), Location2, OutMissingAnimations, bOverrideExisting));
        
        FString Location3 = FString::Printf(TEXT("JumpInPlaceParams[%d].JumpMobileLand"), i);
        JumpAnim.JumpMobileLand.Asset = Cast<UAnimSequence>(ProcessAnimation(
            JumpAnim.JumpMobileLand.Asset, ExistingJumpMobileLand, TargetSkeleton, PrefixRules, 
            TEXT("原地跳跃移动着陆"), Location3, OutMissingAnimations, bOverrideExisting));
        
        // 处理JumpFallings数组
        for (int32 j = 0; j < JumpAnim.JumpFallings.Num(); ++j)
        {
            auto& FallingAnim = JumpAnim.JumpFallings[j];
            UAnimSequence* ExistingFallingAnim = nullptr;
            if (TargetJumpParams.IsValidIndex(i) && TargetJumpParams[i].JumpFallings.IsValidIndex(j))
            {
                ExistingFallingAnim = Cast<UAnimSequence>(TargetJumpParams[i].JumpFallings[j].Asset.Get());
            }
            
            FString Location4 = FString::Printf(TEXT("JumpInPlaceParams[%d].JumpFallings[%d]"), i, j);
            FallingAnim.Asset = Cast<UAnimSequence>(ProcessAnimation(
                FallingAnim.Asset, ExistingFallingAnim, TargetSkeleton, PrefixRules, 
                TEXT("原地跳跃下落"), Location4, OutMissingAnimations, bOverrideExisting));
        }
    }
    Target->SetJumpInPlaceParams(JumpParams);*/
    
   NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("原地跳跃动画复制完成"));
}

void UVMM_DataMigrationTool::CopyTransitionAnimations(
    const UVMM_LocomotionData* Source, 
    UVMM_LocomotionData* Target,
    USkeleton* TargetSkeleton,
    const TArray<FAnimationPrefixRule>& PrefixRules,
    TArray<FMissingAnimationRecord>& OutMissingAnimations,
    bool bOverrideExisting)
{
    if (!Source || !Target)
    {
        return;
    }

    // @Todo Mochen：GetTransitionParamsMap 已废弃，可以删除
    
    /*TMap<FName, FLocomotionTransitionAnims> TransitionParams = Source->GetTransitionParamsMap();
    TMap<FName, FLocomotionTransitionAnims> TargetTransitionParams = Target->GetTransitionParamsMap();
    
    // 创建新的映射，用于存储最终结果
    TMap<FName, FLocomotionTransitionAnims> NewTransitionParams;
    
    // 处理源数据，源键名保持不变，但需要确定在目标中应该使用什么键名
    for (auto& Pair : TransitionParams)
    {
        // 源键名保持原样
        FString SourceKeyString = Pair.Key.ToString();
        
        // 确定在目标中应该使用的键名（转换后的键名）
        FString TargetKeyString = TransformString(SourceKeyString, PrefixRules);
        FName TargetKey = FName(*TargetKeyString);
        
        if (SourceKeyString != TargetKeyString)
        {
           NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("源数据将存储为目标键名: %s -> %s"), *SourceKeyString, *TargetKeyString);
        }
        
        // 创建新的过渡动画数据
        FLocomotionTransitionAnims NewTransitionAnim = Pair.Value;
        
        // 处理MultiParams数组
        for (int32 i = 0; i < NewTransitionAnim.MultiParams.Num(); ++i)
        {
            auto& TransitionParam = NewTransitionAnim.MultiParams[i];
            UAnimSequence* ExistingAnim = nullptr;
            
            // 获取已有的过渡动画（使用目标键名查找）
            if (TargetTransitionParams.Contains(TargetKey) && 
                TargetTransitionParams[TargetKey].MultiParams.IsValidIndex(i))
            {
                ExistingAnim = Cast<UAnimSequence>(TargetTransitionParams[TargetKey].MultiParams[i].Asset.Get());
            }
            
            FString Location = FString::Printf(TEXT("TransitionParams[%s].MultiParams[%d]"), *TargetKeyString, i);
            TransitionParam.Asset = Cast<UAnimSequence>(ProcessAnimation(
                TransitionParam.Asset, ExistingAnim, TargetSkeleton, PrefixRules, 
                TEXT("过渡动画"), Location, OutMissingAnimations, bOverrideExisting));
        }
        
        // 使用目标键名存储源数据
        NewTransitionParams.Add(TargetKey, NewTransitionAnim);
    }
    
    // 如果是非覆盖模式，处理目标中不在源数据中的键值对
    if (!bOverrideExisting)
    {
        for (auto& TargetPair : TargetTransitionParams)
        {
            // 转换目标键名以确保统一命名
            FString OriginalTargetKeyString = TargetPair.Key.ToString();
            FString TransformedTargetKeyString = TransformString(OriginalTargetKeyString, PrefixRules);
            FName TransformedTargetKey = FName(*TransformedTargetKeyString);
            
            // 检查这个转换后的键是否已经被源数据占用
            if (!NewTransitionParams.Contains(TransformedTargetKey))
            {
                // 保留目标数据，但使用转换后的键名
                NewTransitionParams.Add(TransformedTargetKey, TargetPair.Value);
                if (OriginalTargetKeyString != TransformedTargetKeyString)
                {
                   NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("保留并转换目标键名: %s -> %s"), *OriginalTargetKeyString, *TransformedTargetKeyString);
                }
                else
                {
                   NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("保留目标键名: %s"), *TransformedTargetKeyString);
                }
            }
            else
            {
               NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("目标键名被源数据覆盖: %s"), *TransformedTargetKeyString);
            }
        }
    }
    
    Target->SetTransitionParamsMap(NewTransitionParams);*/
    
   NEON_UE_LOG(nullptr, LogNeonVMM, Verbose, TEXT("过渡动画复制完成"));
} 