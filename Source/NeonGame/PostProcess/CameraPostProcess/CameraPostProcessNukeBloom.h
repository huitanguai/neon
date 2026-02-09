#pragma once

#include "CoreMinimal.h"
#include "CustomCameraPostProcess.h"
#include "Curves/CurveFloat.h"
#include "CameraPostProcessNukeBloom.generated.h"
UCLASS()
class UCameraPostProcessNukeBloom : public UCustomCameraPostProcess
{
	GENERATED_BODY()


public:
	virtual void Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag);

	virtual int32 StartCameraPostProcess(const TArray<FString>& StrArgs) override;

	virtual void EndCameraPostProcess() override;

	virtual void Tick(float DeltaTime) override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** 初始化曲线指针 */
	void InitRichCurve();
	
public:
	/** Bloom值随时间变化曲线, 横轴单位为s */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Bloom")
	FRuntimeFloatCurve BloomCurve;

	/** 后处理持续时间 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Bloom")
	float PostProcessTime;

	/** 天气Actor指针 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Config|Bloom")
	TObjectPtr<AActor> DynamicSkyActor;

private:
	/** 缓存曲线指针 */
	FRichCurve* CacheBloomCurve;

	UPROPERTY()
	TObjectPtr<UPostProcessComponent> CachePostProcessComponent;

	/** 累计时间 */
	float CumulativeTime;

	/** 缓存初始BloomIntensity值 */
	float InitialBloomIntensity;

	bool bEnable = false;
};
