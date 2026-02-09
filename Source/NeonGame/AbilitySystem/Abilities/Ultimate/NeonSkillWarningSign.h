#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonBeaconData.h"
#include "NeonSkillWarningSign.generated.h"

class UWidgetComponent;

/** 战略大招通用预警标识基类 */
UCLASS()
class NEONGAME_API ANeonSkillWarningSign : public AActor
{
	GENERATED_BODY()

public:
	ANeonSkillWarningSign();

	/** 控件组件 */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<UWidgetComponent> WidgetComp;

	//~AActor interface
	virtual void Tick(float DeltaTime) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	//~End of AActor interface

	/** 初始化标识信息 */
	void InitSignInfo(const FBeaconConfig& InBeaconConfig, const FVector& LastDropPoint);

	/** 设置倒计时 */
	void SetCountDownDuration(float InDuration) { CountDownDuration = InDuration; }

	UFUNCTION(BlueprintImplementableEvent)
	void OnRep_BeaconConfig();

public:
	/** 标识位置, 目前可用于筛选Launch Event Message */
	UPROPERTY(BlueprintReadWrite)
	FVector SignPoint;

	UPROPERTY(ReplicatedUsing=OnRep_BeaconConfig, BlueprintReadWrite)
	FBeaconConfig BeaconConfig;

	/** 预警倒计时 */
	UPROPERTY(Replicated, BlueprintReadWrite)
	float CountDownDuration = 0.0f;
};
