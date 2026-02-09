// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once 

#include "GameplayTagContainer.h"
#include "MassVisualizationTrait.h"
#include "NeonMassAIVisualizationTrait.generated.h"

USTRUCT()
struct FNeonMassDistanceLODMaxCountParams : public FMassConstSharedFragment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	int32 LODMaxCount[EMassLOD::Max] = {50, 50, 0, 0};
};

USTRUCT()
struct FNeonMassDistanceLODSharedFragment : public FMassSharedFragment
{
	GENERATED_BODY()

	TMassLODCalculator<FMassRepresentationLODLogic> LODCalculator;
	bool bHasAdjustedDistancesFromCount = false;

	UPROPERTY(Transient)
    TObjectPtr<const UScriptStruct> FilterTag = nullptr;
};

USTRUCT()
struct FNeonMassCollectDistanceLODViewerInfoTag : public FMassTag
{
	GENERATED_BODY()
};

USTRUCT()
struct FNeonMassDistanceLODProcessorTag : public FMassTag
{
	GENERATED_BODY()
};

/**
 * 可视化Trait
 */
UCLASS(BlueprintType, EditInlineNew, CollapseCategories, meta=(DisplayName="NeonMassAI Visualization"))
class NEONGAME_API UNeonMassAIVisualizationTrait : public UMassEntityTraitBase
{
	GENERATED_BODY()
	
public:
	UNeonMassAIVisualizationTrait();

	virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override;

	virtual bool ValidateTemplate(const FMassEntityTemplateBuildContext& BuildContext, const UWorld& World, FAdditionalTraitRequirements& OutTraitRequirements) const override;

	virtual void Serialize(FArchive& Ar) override;

#if WITH_EDITOR

	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
	
	virtual bool ValidateParams() const;
	
#endif

	UPROPERTY(EditAnywhere)
	TSubclassOf<UMassRepresentationSubsystem> RepresentationSubsystemClass;

	// 服务器可视化表示参数
	UPROPERTY(EditAnywhere, Category = "Server", DisplayName = "Server Representation Params")
	FMassRepresentationParameters Params;

	// 是否启用服务器可视化LOD
	UPROPERTY(EditAnywhere, Category = "Server")
	bool bEnableServerVisualizationLOD = true;

	// 服务器可视化LOD参数
	UPROPERTY(EditAnywhere, Category = "Server", DisplayName = "Server Visualization LOD Params", meta = (EditCondition = "bEnableServerVisualizationLOD", EditConditionHides))
	FMassVisualizationLODParameters LODParams;

	// 服务器距离LOD参数
	UPROPERTY(EditAnywhere, Category = "Server", meta = (EditCondition = "!bEnableServerVisualizationLOD", EditConditionHides))
	FMassDistanceLODParameters ServerDistanceLODParams;

	// 服务器距离LOD最大实体数量
	UPROPERTY(EditAnywhere, Category = "Server", meta = (EditCondition = "!bEnableServerVisualizationLOD", EditConditionHides))
	FNeonMassDistanceLODMaxCountParams ServerDistanceLODMaxCount;

	// 客户端可视化LOD参数
	UPROPERTY(EditAnywhere, Category = "Client")
	FMassVisualizationLODParameters ClientLODParams;

	// 客户端可视化LOD表示类型
	UPROPERTY(VisibleAnywhere, Category = "Client")
	EMassRepresentationType ClientLODRepresentation[EMassLOD::Max];

	UPROPERTY(EditAnywhere, Category = "Client")
	FMassRepresentationExternalActorLimitParams ClientExternalActorLimitParams;
};

UCLASS()
class UNeonMassAIRepresentationActorManagement : public UMassRepresentationActorManagement
{
	GENERATED_BODY()

public:
	virtual EMassActorSpawnRequestAction OnPostActorSpawn(const FMassActorSpawnRequestHandle& SpawnRequestHandle, FConstStructView SpawnRequest, TSharedRef<FMassEntityManager> EntityManager) const override;

	virtual void SetActorEnabled(const EMassActorEnabledType EnabledType, AActor& Actor, const int32 EntityIdx, FMassCommandBuffer& CommandBuffer) const override;

	virtual void TeleportActor(const FTransform& Transform, AActor& Actor, FMassCommandBuffer& CommandBuffer) const override;
};
