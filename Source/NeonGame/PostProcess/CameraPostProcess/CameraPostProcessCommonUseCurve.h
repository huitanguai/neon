#pragma once

#include "CoreMinimal.h"
#include "CustomCameraPostProcess.h"
#include "Curves/CurveFloat.h"
#include "CameraPostProcessCommonUseCurve.generated.h"


UCLASS(DisplayName = "CameraPostProcessCommonUseCurve")
class  UCameraPostProcessCommonUseCurve : public UCustomCameraPostProcess
{
	GENERATED_BODY()

public:
	// 初始化数据
	virtual void Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag);

	// 开始镜头后处理
	virtual int32 StartCameraPostProcess(const TArray<FString>& StrArgs) override;

	// 结束镜头后处理
	virtual void EndCameraPostProcess() override;

	virtual void SetParameterByVector(FName ParameterName, FVector ParameterValue) override;
	
	virtual void Tick(float DeltaTime) override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TObjectPtr<UMaterialInterface> PPMaterial;

	/** 材质变量随时间变化曲线, 横轴单位为s */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	FRuntimeFloatCurve MaterialCurve;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	FName MaterialParamName{ TEXT("ProgressValue") };

	// 后处理时间 (时间<0表示永久，淡出数据是负值到零的曲线值)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float PostProcessTime;
private:
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MID{ nullptr };

	/** 缓存曲线指针*/
	FRichCurve* CacheMaterialCurve;

	/** 初始化曲线指针 */
	void InitRichCurve();

	float GetCurveValue(FRichCurve* InRichCurve, float CurrTime) const;

	//累计时间
	float CumeTime{ 0.f };

	bool IsHas{ false };

	bool IsFadeOut{ false };
};