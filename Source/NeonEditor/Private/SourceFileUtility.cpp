#include "SourceFileUtility.h"
#include "Animation/AnimSequence.h"
#include "EditorFramework/AssetImportData.h"
#include "Logging/LogMacros.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogSourceFileUtility, Log, All);

void USourceFileUtility::SetAnimSequenceSourceFilename(UAnimSequence* AnimSequence, const FString& NewSourceFilename)
{
    if (!AnimSequence)
    {
        UE_LOG(LogSourceFileUtility, Warning, TEXT("传入的动画序列为空"));
        return;
    }

    // 修改源文件名
    if (AnimSequence->AssetImportData)
    {
        const int32 SourceIndex = 0; // 默认使用第一个源文件
        
        if (SourceIndex < AnimSequence->AssetImportData->GetSourceFileCount())
        {
            // 更新现有的源文件名
            AnimSequence->AssetImportData->UpdateFilenameOnly(NewSourceFilename, SourceIndex);
        }
        else
        {
            // 添加新的源文件条目
            AnimSequence->AssetImportData->AddFileName(NewSourceFilename, SourceIndex, FString());
        }
        
        AnimSequence->MarkPackageDirty();
        
        UE_LOG(LogSourceFileUtility, Log, TEXT("成功修改动画序列源文件名: %s -> %s"), *AnimSequence->GetName(), *NewSourceFilename);
    }
    else
    {
        UE_LOG(LogSourceFileUtility, Warning, TEXT("动画序列没有导入数据: %s"), *AnimSequence->GetName());
    }
}

FString USourceFileUtility::GetAnimSequenceSourceFilename(UAnimSequence* AnimSequence)
{
    if (!AnimSequence)
    {
        UE_LOG(LogSourceFileUtility, Warning, TEXT("传入的动画序列为空"));
        return FString();
    }

    if (AnimSequence->AssetImportData && AnimSequence->AssetImportData->GetSourceFileCount() > 0)
    {
        FString SourceFilename = AnimSequence->AssetImportData->GetFirstFilename();
        UE_LOG(LogSourceFileUtility, Log, TEXT("获取动画序列源文件名: %s -> %s"), *AnimSequence->GetName(), *SourceFilename);
        return SourceFilename;
    }
    else
    {
        UE_LOG(LogSourceFileUtility, Warning, TEXT("动画序列没有源文件信息: %s"), *AnimSequence->GetName());
        return FString();
    }
}

FString USourceFileUtility::GetAnimSequenceSourceDirectory(UAnimSequence* AnimSequence)
{
    if (!AnimSequence)
    {
        UE_LOG(LogSourceFileUtility, Warning, TEXT("传入的动画序列为空"));
        return FString();
    }

    // 获取当前源文件名
    FString CurrentSourceFilename = GetAnimSequenceSourceFilename(AnimSequence);
    if (CurrentSourceFilename.IsEmpty())
    {
        UE_LOG(LogSourceFileUtility, Warning, TEXT("无法获取动画序列的源文件名: %s"), *AnimSequence->GetName());
        return FString();
    }

    // 标准化路径分隔符并提取目录
    FString StandardizedPath = CurrentSourceFilename;
    StandardizedPath.ReplaceInline(TEXT("\\"), TEXT("/"));
    
    FString DirectoryPath = FPaths::GetPath(StandardizedPath);
    
    UE_LOG(LogSourceFileUtility, Log, TEXT("获取动画序列源文件目录: %s -> %s"), *AnimSequence->GetName(), *DirectoryPath);
    return DirectoryPath;
}

void USourceFileUtility::RedirectAnimSequenceSourceFilename(UAnimSequence* AnimSequence, const FString& NewDirectory)
{
    if (!AnimSequence)
    {
        UE_LOG(LogSourceFileUtility, Warning, TEXT("传入的动画序列为空"));
        return;
    }

    // 获取当前源文件名
    FString CurrentSourceFilename = GetAnimSequenceSourceFilename(AnimSequence);
    if (CurrentSourceFilename.IsEmpty())
    {
        UE_LOG(LogSourceFileUtility, Warning, TEXT("无法获取动画序列的源文件名: %s"), *AnimSequence->GetName());
        return;
    }

    // 标准化路径分隔符
    FString StandardizedCurrentPath = CurrentSourceFilename;
    FString StandardizedNewDirectory = NewDirectory;
    
    StandardizedCurrentPath.ReplaceInline(TEXT("\\"), TEXT("/"));
    StandardizedNewDirectory.ReplaceInline(TEXT("\\"), TEXT("/"));

    // 提取文件名
    FString FileName = FPaths::GetCleanFilename(StandardizedCurrentPath);
    
    // 构建新的完整路径
    FString NewFullPath = StandardizedNewDirectory;
    
    // 确保新目录以正斜杠结尾
    if (!NewFullPath.EndsWith(TEXT("/")))
    {
        NewFullPath += TEXT("/");
    }
    
    // 组合新路径
    NewFullPath += FileName;
    
    // 设置新的源文件名
    SetAnimSequenceSourceFilename(AnimSequence, NewFullPath);
    
    // 获取旧目录用于日志
    FString OldDirectory = FPaths::GetPath(StandardizedCurrentPath);
    
    UE_LOG(LogSourceFileUtility, Log, TEXT("重定向动画序列源文件名: %s"), *AnimSequence->GetName());
    UE_LOG(LogSourceFileUtility, Log, TEXT("  文件名: %s"), *FileName);
    UE_LOG(LogSourceFileUtility, Log, TEXT("  从目录: %s"), *OldDirectory);
    UE_LOG(LogSourceFileUtility, Log, TEXT("  到目录: %s"), *StandardizedNewDirectory);
    UE_LOG(LogSourceFileUtility, Log, TEXT("  新路径: %s"), *NewFullPath);
}

void USourceFileUtility::RedirectAnimSequenceSourceFilenameFromAsset(UAnimSequence* AnimSequence, const FString& CustomPrefix)
{
    if (!AnimSequence)
    {
        UE_LOG(LogSourceFileUtility, Warning, TEXT("传入的动画序列为空"));
        return;
    }

    // 获取UE资产路径
    FString AssetPath = AnimSequence->GetPathName();
    
    // 标准化路径分隔符
    FString StandardizedAssetPath = AssetPath;
    FString StandardizedCustomPrefix = CustomPrefix;
    
    StandardizedAssetPath.ReplaceInline(TEXT("\\"), TEXT("/"));
    StandardizedCustomPrefix.ReplaceInline(TEXT("\\"), TEXT("/"));

    // 检查是否是有效的UE资产路径（以/Game/开头）
    if (!StandardizedAssetPath.StartsWith(TEXT("/Game/")))
    {
        UE_LOG(LogSourceFileUtility, Warning, TEXT("无效的UE资产路径: %s"), *AssetPath);
        return;
    }

    // 提取相对路径部分（移除/Game/前缀）
    FString RelativePath = StandardizedAssetPath.Mid(6); // 移除"/Game/"
    
    // 移除类名部分（如：.F_AR_ST_Rlx_StaggerB_Small_L）
    int32 DotIndex = RelativePath.Find(TEXT("."));
    if (DotIndex != INDEX_NONE)
    {
        RelativePath = RelativePath.Left(DotIndex);
    }

    // 构建新的源文件路径
    FString NewSourcePath = StandardizedCustomPrefix;
    
    // 确保自定义前缀以正斜杠结尾
    if (!NewSourcePath.EndsWith(TEXT("/")))
    {
        NewSourcePath += TEXT("/");
    }
    
    // 组合完整路径
    NewSourcePath += RelativePath;
    
    // 添加.FBX扩展名
    NewSourcePath += TEXT(".FBX");

    // 设置新的源文件名
    SetAnimSequenceSourceFilename(AnimSequence, NewSourcePath);
    
    UE_LOG(LogSourceFileUtility, Log, TEXT("基于资产路径重定向动画序列源文件名: %s"), *AnimSequence->GetName());
    UE_LOG(LogSourceFileUtility, Log, TEXT("  UE资产路径: %s"), *AssetPath);
    UE_LOG(LogSourceFileUtility, Log, TEXT("  相对路径: %s"), *RelativePath);
    UE_LOG(LogSourceFileUtility, Log, TEXT("  自定义前缀: %s"), *StandardizedCustomPrefix);
    UE_LOG(LogSourceFileUtility, Log, TEXT("  新源文件路径: %s"), *NewSourcePath);
} 