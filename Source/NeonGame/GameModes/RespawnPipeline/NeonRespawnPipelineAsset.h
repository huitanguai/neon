#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "GameModes/RespawnPipeline/NeonRespawnPipeline.h"

#include "NeonRespawnPipelineAsset.generated.h"

USTRUCT(BlueprintType)
struct FNeonRespawnPipelineTypeConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Respawn")
	FName DebugName;

	/** Debug draw: color used for failed candidate points in this pipeline */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug")
	FLinearColor DebugFailureColor = FLinearColor(1.f, 0.2f, 0.2f, 1.f);

	/** Debug draw: color used for successful candidate points in this pipeline */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug")
	FLinearColor DebugSuccessColor = FLinearColor::Green;

	// 1) 类型判断：匹配则进入该类型管线，不匹配则尝试下一类型
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Respawn")
	TObjectPtr<UNeonRespawnTypeCondition> TypeCondition;

	// 2) 找点：遍历所有找点类生成候选点列表
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Respawn")
	TArray<TObjectPtr<UNeonRespawnPointFinder>> Finders;

	// 3) 点位验证：按顺序执行，全部通过才视为可用
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Respawn")
	TArray<TObjectPtr<UNeonRespawnPointValidator>> Validators;
};

UCLASS(BlueprintType)
class NEONGAME_API UNeonRespawnPipelineAsset : public UDataAsset
{
	GENERATED_BODY()
public:
	/** Debug draw master switch (still requires console variable enabled) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bEnableDebugDraw = false;

	/** Debug draw duration (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", meta=(ClampMin="0.0"))
	float DebugDrawDuration = 8.0f;

	/** Debug draw sphere radius (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", meta=(ClampMin="0.0"))
	float DebugDrawSphereRadius = 45.0f;

	/** Debug draw sphere segments */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", meta=(ClampMin="4"))
	int32 DebugDrawSphereSegments = 12;

	/** Debug draw line thickness */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", meta=(ClampMin="0.0"))
	float DebugDrawLineThickness = 1.5f;



	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Respawn")
	TArray<FNeonRespawnPipelineTypeConfig> TypePipelines;
};