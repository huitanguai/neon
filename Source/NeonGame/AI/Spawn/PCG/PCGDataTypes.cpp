// Fill out your copyright notice in the Description page of Project Settings.


#include "PCGDataTypes.h"


//#include "Runtime/Engine/Classes/Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Kismet/BlueprintFunctionLibrary.h"
//#include "Utilities/NeonEditorBlueprintLibrary.h"

//bool UScriptPCGPipelineData::Parse(FString Data, int32 Seed)
//{
//    const FString& ParsePathRoot = FString::Format(*PathRoot, { Data, FString::FromInt(Seed) }); ;
//
//    const FString& LocalHeightMapPath = ParsePathRoot + HeightMapPath;
//    const FString& LocalBlockingMaskMap = ParsePathRoot + BlockingMaskMap;
//    const FString& LocalBlockingZoneMap = ParsePathRoot + BlockingZoneMap;
//    const FString& LocalRuntimeMasterZoneMap = ParsePathRoot + RuntimeMasterZoneMap;
//    const FString& LocalPOILocationCSVPath = ParsePathRoot + POILocationCSVPath;
//
//    HeightMapTexture = FImageUtils::ImportFileAsTexture2D(LocalHeightMapPath);
//    BlockingMaskMapTexture = FImageUtils::ImportFileAsTexture2D(LocalBlockingMaskMap);
//    BlockingZoneMapTexture = FImageUtils::ImportFileAsTexture2D(LocalBlockingZoneMap);
//    RuntimeMasterZoneMapTexture = FImageUtils::ImportFileAsTexture2D(LocalRuntimeMasterZoneMap);
//    POILocationCSV = UNeonEditorBlueprintLibrary::ImportCSVToDataTable(LocalPOILocationCSVPath);
//
//    return false;
//}
