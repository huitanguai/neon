// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EditorUtilityWidgetComponents.h"
#include "MaterialDomain.h"
#include "Engine/DataTable.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstance.h"
#include "PostProcessMaterialsManager.generated.h"

// 后处理材质信息
USTRUCT(BlueprintType)
struct FPostProcessMaterialData : public FTableRowBase
{
	GENERATED_USTRUCT_BODY()
public:
	/** 后处理材质 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UMaterialInstance> MaterialInstance = nullptr;
	/** 材质名 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Name;
	/** 目录 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Path;
	/** 说明 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DevDesc;
	/** 母材质 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UMaterial> MasterMaterial = nullptr;
	/** 阶段 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TEnumAsByte<EBlendableLocation> Location;
	/** 优先级 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Priority;
	
	FPostProcessMaterialData() {Location = BL_MAX; Priority = 0;}
	void NewPostProcessMaterialData();
	void NewPostProcessMaterialData(TSoftObjectPtr<UMaterialInstance> Instance);
	void LoadMaterialProperties();
	bool SaveMaterialProperties();
};