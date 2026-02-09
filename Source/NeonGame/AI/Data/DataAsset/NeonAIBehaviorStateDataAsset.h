#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "StateTreeReference.h"
#include "AI/NeonAIConfigAsset.h"
#include "BehaviorTree/BehaviorTree.h"
#include "NeonAIBehaviorStateDataAsset.generated.h"

USTRUCT(BlueprintType)
struct FNeonAIBehaviorStateMovementPatternInfo
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(GetOptions = "/Script/NeonGame.NeonAIAnimSettings.GetAllStanceGaitCombinations"))
	FName MovementPattern;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta =(ClampMin=0.f, UIMin=0.f))
	float Weight = 1.f;
};

USTRUCT(BlueprintType)
struct FNeonAIBehaviorStateLODConfig
{
	GENERATED_BODY()

	// 对应LOD
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 LOD;
	// 对应LOD使用的行为树子树
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSoftObjectPtr<UBehaviorTree> BehaviorSubTree;
};

USTRUCT(BlueprintType)
struct FNeonAIBehaviorStateBasicInfo
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category=State, meta=(Categories="AI.Behavior"))
	FGameplayTag Behavior;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category=State, meta=(ShowOnlyInnerProperties, TitleProperty=MovementPattern), DisplayName="Movement Pattern Preset")
	TArray<FNeonAIBehaviorStateMovementPatternInfo> MovementPatterns;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSoftObjectPtr<UBehaviorTree> BehaviorSubTree;

	// 启用LOD的配置
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bEnableLODConfig;
	// LOD配置
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(EditCondition="bEnableLODConfig"))
	TArray<FNeonAIBehaviorStateLODConfig> LODConfigs;
};

UCLASS(BlueprintType)
class UNeonAIBehaviorStateData : public UNeonAIPrimaryDataAsset
{
	GENERATED_BODY()

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	virtual void PostInitProperties() override;

	virtual void ApplyConfig(AActor* InActor) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category="Derived Config Data Asset")
	TObjectPtr<const UNeonAIBehaviorStateData> Parent = nullptr;
	
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTag DefaultStateTag = FGameplayTag::RequestGameplayTag(TEXT("AI.Behavior.Idle"), false);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "State Manage")
	FStateTreeReference BehaviorStateTreeReference;
};
