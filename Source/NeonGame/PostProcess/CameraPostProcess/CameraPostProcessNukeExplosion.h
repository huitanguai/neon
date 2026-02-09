#pragma once
#include "CoreMinimal.h"
#include "CustomCameraPostProcess.h"
#include "Curves/CurveFloat.h"
#include "CameraPostProcessNukeExplosion.generated.h"

UCLASS()
class UCameraPostProcessNukeExplosion : public UCustomCameraPostProcess
{
	GENERATED_BODY()

public:
	virtual void Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag);

	virtual int32 StartCameraPostProcess(const TArray<FString>& StrArgs) override;

	virtual void EndCameraPostProcess() override;

	virtual void Tick(float DeltaTime) override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TObjectPtr<UMaterialInterface> PPMaterial;

	/** 后处理总时间 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	float PostProcessTime;

	/** 材质变量参数名 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Material")
	FName MaterialParamName;

	/** 材质变量随时间变化曲线, 横轴单位为s */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Material")
	FRuntimeFloatCurve MaterialCurve;

	/** 朝向角度与动态材质衰减曲线, 横轴取值范围[-1,1]=>[完全相反,完全一致], 纵轴取值[0,1] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Material")
	FRuntimeFloatCurve AngleDecayCurve;

	/** [白天模式] 自动曝光值随时间变化曲线, 横轴单位为s */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|DayTime")
	FRuntimeFloatCurve ExposureCurve;
	
	/** [白天模式] 曝光补偿曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|DayTime")
	TObjectPtr<UCurveFloat> ExposureCompensationCurve;

	/** [黑夜模式] 曝光值曲线, 横轴单位为s */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Night")
	FRuntimeFloatCurve NightExposureCurve;

	/** [黑夜模式] 曝光补偿曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Night")
	TObjectPtr<UCurveFloat> NightExposureCompensationCurve;

	/** Ultra_Dynamic_Sky 蓝图类 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TSubclassOf<AActor> UDSBPClass;

	/** 是否重载全局曝光参数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	bool bOverrideExposure = false;

	/** 调试信息开关 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bShowDebugInfo = false;

private:
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DynamicMaterialInst { nullptr };

	/** 累计时间 */
	float CumeTime;

	bool bEnable = false;

	FVector CacheGrenadeLocation;

	/** 缓存曲线指针*/
	FRichCurve* CacheMaterialCurve;
	FRichCurve* CacheExposureCurve;
	FRichCurve* CacheNightExposureCurve;
	FRichCurve* CacheAngleDecayCurve;
	
	// 缓存默认的UDS配置曲线
	UPROPERTY()
	TObjectPtr<UCurveFloat> CacheCurveFloat;

	/** 初始化曲线指针 */
	void InitRichCurve();

	float GetCurveValue(FRichCurve* InRichCurve, float CurrTime) const;

	/** 重载全局实时曝光值 */
	void SetOverrideExposure(bool bOverride, float InVal);

	/** 重载曝光补偿曲线 */
	void SetOverrideExposureCompensationCurve(bool bOverride);
	
	/** 
	 * 计算相机正前方向与核弹落点的夹角余弦值
	 * 取值范围: [-1,1] => [完全相反,完全一致]
	 */
	float CalcExplosionAngle();

	/** 判断当前为白天还是黑夜模式 */
	bool IsDayTime();

	void ChangeUDSExposureCurve(bool bOverride);
};