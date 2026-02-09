// Copyright 2025-2026 LuoYiyan . All Rights Reserved.

#include "InterchangePipelineCacheUtils.h"
#include "Engine/Engine.h"
#include "InterchangeAssetImportData.h"
#include "InterchangePipelineBase.h"

bool UInterchangePipelineCacheUtils::ClearAssetPipelineCache(UObject* Asset)
{
    if (!Asset)
    {
        UE_LOG(LogTemp, Warning, TEXT("ClearAssetPipelineCache: Asset is null"));
        return false;
    }

    // 直接获取InterchangeAssetImportData
    UInterchangeAssetImportData* ImportData = UInterchangeAssetImportData::GetFromObject(Asset);
    if (!ImportData)
    {
        UE_LOG(LogTemp, Warning, TEXT("ClearAssetPipelineCache: Asset '%s' does not have InterchangeAssetImportData"), *Asset->GetName());
        return false;
    }

    // 直接调用SetPipelines方法，完全清除
    TArray<UObject*> EmptyPipelines;
    ImportData->SetPipelines(EmptyPipelines);

    // 标记资产为脏，保存更改
    Asset->MarkPackageDirty();

    UE_LOG(LogTemp, Log, TEXT("ClearAssetPipelineCache: Successfully cleared pipeline cache for asset '%s'"), *Asset->GetName());
    return true;
}

TArray<UObject*> UInterchangePipelineCacheUtils::GetAssetPipelines(UObject* Asset)
{
    TArray<UObject*> Pipelines;
    
    if (!Asset)
    {
        UE_LOG(LogTemp, Warning, TEXT("GetAssetPipelines: Asset is null"));
        return Pipelines;
    }

    // 直接获取InterchangeAssetImportData
    UInterchangeAssetImportData* ImportData = UInterchangeAssetImportData::GetFromObject(Asset);
    if (!ImportData)
    {
        UE_LOG(LogTemp, Warning, TEXT("GetAssetPipelines: Asset '%s' does not have InterchangeAssetImportData"), *Asset->GetName());
        return Pipelines;
    }

    // 直接调用GetPipelines方法
    Pipelines = ImportData->GetPipelines();
    UE_LOG(LogTemp, Log, TEXT("GetAssetPipelines: Found %d pipelines for asset '%s'"), Pipelines.Num(), *Asset->GetName());
    
    return Pipelines;
}

bool UInterchangePipelineCacheUtils::SetAssetPipelines(UObject* Asset, const TArray<UObject*>& Pipelines)
{
    if (!Asset)
    {
        UE_LOG(LogTemp, Warning, TEXT("SetAssetPipelines: Asset is null"));
        return false;
    }

    // 直接获取InterchangeAssetImportData
    UInterchangeAssetImportData* ImportData = UInterchangeAssetImportData::GetFromObject(Asset);
    if (!ImportData)
    {
        UE_LOG(LogTemp, Warning, TEXT("SetAssetPipelines: Asset '%s' does not have InterchangeAssetImportData"), *Asset->GetName());
        return false;
    }

    // 直接验证Pipeline类型
    for (UObject* Pipeline : Pipelines)
    {
        if (Pipeline && !Pipeline->IsA<UInterchangePipelineBase>())
        {
            UE_LOG(LogTemp, Warning, TEXT("SetAssetPipelines: Object '%s' is not a valid Pipeline"), *Pipeline->GetName());
            return false;
        }
    }

    // 直接调用SetPipelines方法
    ImportData->SetPipelines(Pipelines);
    Asset->MarkPackageDirty();

    UE_LOG(LogTemp, Log, TEXT("SetAssetPipelines: Successfully set %d pipelines for asset '%s'"), Pipelines.Num(), *Asset->GetName());
    return true;
}

bool UInterchangePipelineCacheUtils::HasInterchangeImportData(UObject* Asset)
{
    if (!Asset)
    {
        return false;
    }

    // 直接检查InterchangeAssetImportData
    UInterchangeAssetImportData* ImportData = UInterchangeAssetImportData::GetFromObject(Asset);
    return ImportData != nullptr;
}