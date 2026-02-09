// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonBurnBuff.h"
#include "NeonElecBuff.generated.h"

class UGameplayEffect;

/**
 * Elec BUFF
 */
UCLASS(Blueprintable, BlueprintType, ClassGroup = (NeonBuff))
class  UNeonElecBuff : public UNeonBurnBuff
{
	GENERATED_BODY()

public:
	virtual void ProcessBuffTick(float DeltaTime) override;
	virtual void OnBuffApplied(FBuffContext* Context) override;
	virtual void OnBuffRemoved(FBuffContext* Context) override;
	virtual void BeginDestroy() override;
	
protected:
	void SetCMCSpeedRatio(float InSpeedRatio) const;

	/** 移动速度缩放比例 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Config")
	float SpeedRatio = 1.0;

	//是否只作用于AI敌人
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Config")
	bool bIsOnlyApplyToAI = true;

	/** 调试开关 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Config")
	bool bEnableDebug = false;

	float InitialSpeedRatio = 1.0;
};
