#pragma once

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "VMM_LocomotionData.h"
#include "VMM_DataMigrationTool.generated.h"

// 前向声明
class UAnimationAsset;
class USkeleton;

/**
 * 动画资源前缀替换规则
 */
USTRUCT(BlueprintType)
struct FAnimationPrefixRule
{
    GENERATED_BODY()

    /** 原始前缀 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FString SourcePrefix;

    /** 目标前缀 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FString TargetPrefix;

    FAnimationPrefixRule()
    {
        SourcePrefix = TEXT("");
        TargetPrefix = TEXT("");
    }

    FAnimationPrefixRule(const FString& InSourcePrefix, const FString& InTargetPrefix)
        : SourcePrefix(InSourcePrefix), TargetPrefix(InTargetPrefix)
    {}
};

/**
 * 缺失动画资源记录
 */
USTRUCT(BlueprintType)
struct FMissingAnimationRecord
{
    GENERATED_BODY()

    /** 原始动画资源名称 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FString SourceAnimationName;

    /** 缺失的目标动画资源名称 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FString MissingTargetName;

    /** 动画类型描述 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FString AnimationType;

    /** 动画在数据中的位置描述 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FString LocationDescription;

    FMissingAnimationRecord()
    {
        SourceAnimationName = TEXT("");
        MissingTargetName = TEXT("");
        AnimationType = TEXT("");
        LocationDescription = TEXT("");
    }

    FMissingAnimationRecord(const FString& InSourceName, const FString& InMissingName, 
                           const FString& InAnimationType, const FString& InLocation)
        : SourceAnimationName(InSourceName)
        , MissingTargetName(InMissingName)
        , AnimationType(InAnimationType)
        , LocationDescription(InLocation)
    {}
};

/**
 * VMM数据迁移工具类
 * 用于在不同版本的VMM_LocomotionData之间迁移配置和动画资源
 */
UCLASS(BlueprintType)
class NEONGAME_API UVMM_DataMigrationTool : public UObject
{
    GENERATED_BODY()

public:
    // ========== 主要接口函数 ==========
    
    /**
     * 迁移运动数据配置
     * @param SourceData 源数据配置
     * @param TargetData 目标数据配置  
     * @param PrefixRules 前缀替换规则数组
     * @param bCopyAimOffset 是否复制瞄准偏移配置
     * @param bCopyAnimations 是否复制动画配置
     * @param bPrintMissingReport 是否打印缺失资源报告
     * @param bOverrideExistingAnimations 是否覆盖已有动画（false=智能保留兼容动画）
     * @return 迁移是否成功
     */
    UFUNCTION(BlueprintCallable, Category = "VMM Migration", meta = (DisplayName = "Migrate Locomotion Data"))
    static bool MigrateLocomotionData(
        const UVMM_LocomotionData* SourceData,
        UVMM_LocomotionData* TargetData,
        const TArray<FAnimationPrefixRule>& PrefixRules,
        bool bCopyAimOffset = true,
        bool bCopyAnimations = true,
        bool bPrintMissingReport = true,
        bool bOverrideExistingAnimations = false
    );

    /**
     * 检查运动数据中所有动画的骨架一致性
     * @param LocomotionData 要检查的运动数据
     * @return 所有动画是否使用相同骨架
     */
    UFUNCTION(BlueprintCallable, Category = "VMM Migration", meta = (DisplayName = "Validate Animation Skeletons"))
    static bool ValidateAnimationSkeletons(UVMM_LocomotionData* LocomotionData);

    /**
     * 获取最近一次迁移的缺失动画记录
     * @return 缺失动画记录数组
     */
    UFUNCTION(BlueprintCallable, Category = "VMM Migration", meta = (DisplayName = "Get Last Missing Animation Records"))
    static TArray<FMissingAnimationRecord> GetLastMissingAnimations() { return LastMissingAnimations; }

private:
    // ========== 静态数据 ==========
    
    /** 最近一次迁移的缺失资源记录 */
    static TArray<FMissingAnimationRecord> LastMissingAnimations;

    // ========== 核心迁移逻辑 ==========
    
    /**
     * 复制基础设置（非动画相关）
     */
    static void CopyBasicSettings(const UVMM_LocomotionData* Source, UVMM_LocomotionData* Target, const TArray<FAnimationPrefixRule>& PrefixRules);
    
    /**
     * 复制瞄准偏移设置
     */
    static void CopyAimOffsetSettings(const UVMM_LocomotionData* Source, UVMM_LocomotionData* Target);

    /**
     * 复制所有动画设置并应用前缀规则
     */
    static void CopyAnimationSettings(
        const UVMM_LocomotionData* Source, 
        UVMM_LocomotionData* Target,
        const TArray<FAnimationPrefixRule>& PrefixRules,
        TArray<FMissingAnimationRecord>& OutMissingAnimations,
        bool bOverrideExistingAnimations
    );

    // ========== 动画处理核心函数 ==========
    
    /**
     * 处理单个动画资源的迁移
     * @param SourceAnim 源动画资源
     * @param ExistingAnim 目标中已有的动画资源
     * @param TargetSkeleton 目标骨架
     * @param PrefixRules 前缀规则
     * @param AnimType 动画类型（用于日志）
     * @param Location 位置描述（用于日志）
     * @param OutMissingAnimations 输出缺失记录
     * @param bOverrideExisting 是否覆盖已有动画
     * @return 处理后的动画资源
     */
    static UAnimationAsset* ProcessAnimation(
        UAnimationAsset* SourceAnim,
        UAnimationAsset* ExistingAnim,
        USkeleton* TargetSkeleton,
        const TArray<FAnimationPrefixRule>& PrefixRules,
        const FString& AnimType,
        const FString& Location,
        TArray<FMissingAnimationRecord>& OutMissingAnimations,
        bool bOverrideExisting
    );

    // ========== 动画名称和路径处理 ==========
    
    /**
     * 根据前缀规则转换动画路径
     * @param SourcePath 源动画路径
     * @param PrefixRules 前缀规则
     * @return 转换后的路径，如果无匹配规则则返回空字符串
     */
    static FString TransformAnimationPath(const FString& SourcePath, const TArray<FAnimationPrefixRule>& PrefixRules);

    /**
     * 根据前缀规则转换字符串（用于DataName、键名等）
     * @param SourceString 源字符串
     * @param PrefixRules 前缀规则
     * @return 转换后的字符串，如果无匹配规则则返回原字符串
     */
    static FString TransformString(const FString& SourceString, const TArray<FAnimationPrefixRule>& PrefixRules);

    /**
     * 检查动画名称是否匹配前缀规则（忽略前缀差异）
     */
    static bool DoAnimationNamesMatch(const FString& Name1, const FString& Name2, const TArray<FAnimationPrefixRule>& PrefixRules);

    /**
     * 检查已有动画是否可以保留
     * @param ExistingAnim 已有动画
     * @param SourceAnimName 源动画名称
     * @param TargetSkeleton 目标骨架
     * @param PrefixRules 前缀规则
     * @return 是否可以保留
     */
    static bool CanKeepExistingAnimation(UAnimationAsset* ExistingAnim, const FString& SourceAnimName, 
                                       USkeleton* TargetSkeleton, const TArray<FAnimationPrefixRule>& PrefixRules);

    // ========== 报告和日志 ==========
    
    /**
     * 打印缺失动画报告
     */
    static void PrintMissingAnimationsReport(const TArray<FMissingAnimationRecord>& MissingAnimations);

    /**
     * 记录缺失动画
     */
    static void RecordMissingAnimation(const FString& SourceName, const FString& TargetName, 
                                     const FString& AnimType, const FString& Location,
                                     TArray<FMissingAnimationRecord>& OutMissingAnimations);

    // ========== 辅助函数（处理特定动画类型） ==========
    
    /**
     * 复制步态动画（简化版本）
     */
    static void CopyGaitAnimations(
        const UVMM_LocomotionData* Source, 
        UVMM_LocomotionData* Target,
        USkeleton* TargetSkeleton,
        const TArray<FAnimationPrefixRule>& PrefixRules,
        TArray<FMissingAnimationRecord>& OutMissingAnimations,
        bool bOverrideExisting
    );

    /**
     * 复制原地转向动画
     */
    static void CopyTurnInPlaceAnimations(
        const UVMM_LocomotionData* Source, 
        UVMM_LocomotionData* Target,
        USkeleton* TargetSkeleton,
        const TArray<FAnimationPrefixRule>& PrefixRules,
        TArray<FMissingAnimationRecord>& OutMissingAnimations,
        bool bOverrideExisting
    );

    /**
     * 复制原地跳跃动画
     */
    static void CopyJumpInPlaceAnimations(
        const UVMM_LocomotionData* Source, 
        UVMM_LocomotionData* Target,
        USkeleton* TargetSkeleton,
        const TArray<FAnimationPrefixRule>& PrefixRules,
        TArray<FMissingAnimationRecord>& OutMissingAnimations,
        bool bOverrideExisting
    );

    /**
     * 复制过渡动画
     */
    static void CopyTransitionAnimations(
        const UVMM_LocomotionData* Source, 
        UVMM_LocomotionData* Target,
        USkeleton* TargetSkeleton,
        const TArray<FAnimationPrefixRule>& PrefixRules,
        TArray<FMissingAnimationRecord>& OutMissingAnimations,
        bool bOverrideExisting
    );
}; 