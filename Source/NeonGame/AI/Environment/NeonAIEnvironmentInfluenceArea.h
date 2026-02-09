#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "AI/NeonAICommon.h"
#include "GameFramework/Actor.h"
#include "NeonAIEnvironmentInfluenceArea.generated.h"

class UBoxComponent;

USTRUCT(BlueprintType)
struct FNeonAIEnvironmentAreaOverride
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, meta = (Categories = "AI.Environment"))
	FGameplayTag EnvironmentTag;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0", ToolTip = "区域内默认概率，0=不生效，1=必定覆盖。"))
	float DefaultProbability = 0.f;

	UPROPERTY(EditAnywhere, meta = (ToolTip = "按生成类型覆盖概率。未设置时使用默认概率。"))
	TMap<ENeonAISpawnType, float> SpawnTypeOverrides;

	UPROPERTY(EditAnywhere, meta = (ToolTip = "为真时强制应用覆盖（忽略规则概率）。用于活动区域等必定生效的场景。"))
	bool bForceOverride = false;
};

UCLASS(Blueprintable, ClassGroup = AI)
class NEONGAME_API ANeonAIEnvironmentInfluenceArea : public AActor
{
	GENERATED_BODY()

public:
	ANeonAIEnvironmentInfluenceArea();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	bool GetProbabilityOverride(const FGameplayTag& EnvironmentTag, ENeonAISpawnType SpawnType, float& OutProbability, bool& bOutForceOverride) const;
	bool ContainsLocation2D(const FVector& Location) const;
	FBox GetWorldBounds() const;
	int32 GetPriority() const { return Priority; }
	bool IsEnabled() const { return bEnabled; }

private:
	void RegisterToSubsystem();
	void UnregisterFromSubsystem();
	void NotifyBoundsChanged();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> BoundsComponent;

	UPROPERTY(EditAnywhere, Category = "Environment Config", meta = (ToolTip = "是否启用该区域。关闭后不会注册到环境系统。"))
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, Category = "Environment Config", meta = (ToolTip = "优先级，数值高的区域优先生效；同优先级下按距离最近选取。"))
	int32 Priority = 0;

	UPROPERTY(EditAnywhere, Category = "Environment Config", meta = (ToolTip = "区域内针对不同环境 Tag 的概率覆盖配置。"))
	TArray<FNeonAIEnvironmentAreaOverride> EnvironmentOverrides;
};
