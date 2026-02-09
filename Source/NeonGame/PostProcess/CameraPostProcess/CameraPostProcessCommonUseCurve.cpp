#include "CameraPostProcessCommonUseCurve.h"

#include "Materials/MaterialInstanceDynamic.h"

void UCameraPostProcessCommonUseCurve::Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag)
{
	Super::Init(CameraComp, PostProcMgrComp, InGameplayTag);
	InitRichCurve();
	// 动态材质预加载
	if (!MID)
	{
		MID = UMaterialInstanceDynamic::Create(PPMaterial, this);
	}
}

int32 UCameraPostProcessCommonUseCurve::StartCameraPostProcess(const TArray<FString>& StrArgs)
{
	if (!PPMaterial)
	{
		return 0;
	}

	// 设置动态材质值
	if (!MID)
	{
		MID = UMaterialInstanceDynamic::Create(PPMaterial, this);
	}
	MID->SetScalarParameterValue(MaterialParamName, 0);
	// 添加到镜头后处理
	if (AddCameraPostProcessBlendable(MID))
	{
		CumeTime = 0.0f;
		IsHas = true;
		return 1;
	}
	return 0;
}

void UCameraPostProcessCommonUseCurve::EndCameraPostProcess()
{
	if (!IsFadeOut && PostProcessTime < 0.f)
	{
		IsFadeOut = true;
		CumeTime = PostProcessTime;
		return;
	}
	IsHas = false;
	IsFadeOut = false;
	RemoveCameraPostProcessMaterial(MID);
	CumeTime = 0.0f;
}

void UCameraPostProcessCommonUseCurve::SetParameterByVector(FName ParameterName, FVector ParameterValue)
{
	if (MID)
	{
		MID->SetVectorParameterValue(MaterialParamName, ParameterValue);
	}
}

void UCameraPostProcessCommonUseCurve::Tick(float DeltaTime)
{
	if (!IsHas || !MID)
	{
		return;
	}

	if ((PostProcessTime >= 0 && CumeTime >= PostProcessTime) || (PostProcessTime < 0 && IsFadeOut && CumeTime >= 0))
	{
		EndCameraPostProcess();
		return;
	}

	// 更新材质参数
	float MaterialVal = GetCurveValue(CacheMaterialCurve, CumeTime);
	MID->SetScalarParameterValue(MaterialParamName, MaterialVal);

	// 累计时间
	CumeTime += DeltaTime;
}

void UCameraPostProcessCommonUseCurve::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveCameraPostProcessMaterial(MID);
	CumeTime = 0.0f;
	IsHas = false;
	MID = nullptr;
}

void UCameraPostProcessCommonUseCurve::InitRichCurve()
{
	CacheMaterialCurve = MaterialCurve.GetRichCurve();
}

float UCameraPostProcessCommonUseCurve::GetCurveValue(FRichCurve* InRichCurve, float CurrTime) const
{
	if (InRichCurve && !InRichCurve->Keys.IsEmpty())
	{
		return InRichCurve->Eval(CurrTime);
	}
	return 0.0f;
}