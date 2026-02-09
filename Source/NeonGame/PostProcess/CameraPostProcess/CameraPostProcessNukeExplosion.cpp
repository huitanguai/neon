#include "CameraPostProcessNukeExplosion.h"

#include "Engine/Engine.h"
#include "NeonCameraPostProcessMgrComponent.h"
#include "Components/PostProcessComponent.h"
#include "Input/AimAssistTargetComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/LyraPlayerController.h"
#include "Teams/LyraTeamCreationComponent.h"

void UCameraPostProcessNukeExplosion::Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag)
{
	Super::Init(CameraComp, PostProcMgrComp, InGameplayTag);

	InitRichCurve();
	// 动态材质预加载
	if (!DynamicMaterialInst)
	{
		DynamicMaterialInst = UMaterialInstanceDynamic::Create(PPMaterial, this);
	}

}

int32 UCameraPostProcessNukeExplosion::StartCameraPostProcess(const TArray<FString>& StrArgs)
{
	if (!PPMaterial)
	{
		return 0;
	}
	// 解析爆炸物位置
	if (!StrArgs.IsEmpty())
	{
		CacheGrenadeLocation.InitFromString(StrArgs[0]);
	}
	
	if (bOverrideExposure)
	{
		// 重载曝光参数
		SetOverrideExposure(true, 1.0);
	}

	// 重载曝光曲线
	SetOverrideExposureCompensationCurve(true);
	ChangeUDSExposureCurve(true);

	// 设置动态材质值
	if (!DynamicMaterialInst)
	{
		DynamicMaterialInst = UMaterialInstanceDynamic::Create(PPMaterial, this);
	}
	DynamicMaterialInst->SetScalarParameterValue(MaterialParamName, 0);

	// 添加到镜头后处理
	if (AddCameraPostProcessBlendable(DynamicMaterialInst))
	{
		CumeTime = 0.0f;
		bEnable = true;
		return 1.0f;
	}
	return 0.0f;
}

void UCameraPostProcessNukeExplosion::EndCameraPostProcess()
{
	RemoveCameraPostProcessMaterial(DynamicMaterialInst);
	CumeTime = 0.0f;
	bEnable = false;

	if (bOverrideExposure)
	{
		// 关闭曝光参数重载
		SetOverrideExposure(false, 1.0f);
	}

	// 关闭曝光曲线重载
	SetOverrideExposureCompensationCurve(false);
	ChangeUDSExposureCurve(false);
}

void UCameraPostProcessNukeExplosion::Tick(float DeltaTime)
{
	if(!bEnable || !DynamicMaterialInst)
	{	
		return;
	}

	// 累计时间
	CumeTime += DeltaTime;
	if (CumeTime >= PostProcessTime)
	{
		EndCameraPostProcess();
		return;
	}

	float ExposureVal = 0.0f;
	if (bOverrideExposure)
	{
		// 根据天气模式选择曲线
		if (IsDayTime())
		{
			ExposureVal = GetCurveValue(CacheExposureCurve, CumeTime);
		}
		else
		{
			ExposureVal = GetCurveValue(CacheNightExposureCurve, CumeTime);
		}
		// 更新曝光参数
		SetOverrideExposure(true, ExposureVal);
	}

	// 相机朝向与爆炸物夹角
	float AngleFactor = GetCurveValue(CacheAngleDecayCurve, CalcExplosionAngle());
	// 更新材质参数
	float MaterialVal = GetCurveValue(CacheMaterialCurve, CumeTime);
	DynamicMaterialInst->SetScalarParameterValue(MaterialParamName, MaterialVal*AngleFactor);

#if WITH_EDITOR
	if (GEngine && bShowDebugInfo)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green,
			FString::Printf(TEXT("ExposureVal: %f, MaterialVal: %f, AngleFactor: %f"), ExposureVal, MaterialVal, AngleFactor));
	}
#endif
}

void UCameraPostProcessNukeExplosion::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EndCameraPostProcess();
	Super::EndPlay(EndPlayReason);
}

float UCameraPostProcessNukeExplosion::GetCurveValue(FRichCurve* InRichCurve, float CurrTime) const
{
	if (InRichCurve && !InRichCurve->Keys.IsEmpty())
	{
		return InRichCurve->Eval(CurrTime);
	}
	return 0.0f;
}

void UCameraPostProcessNukeExplosion::SetOverrideExposure(bool bOverride, float InVal)
{
	UNeonCameraPostProcessMgrComponent* PostProcMgrComp = OwnerComp.Get();
	if (PostProcMgrComp)
	{
		PostProcMgrComp->bExposureOverride = bOverride;
		PostProcMgrComp->ExposureValue = InVal;
	}
}

void UCameraPostProcessNukeExplosion::SetOverrideExposureCompensationCurve(bool bOverride)
{
	if (UNeonCameraPostProcessMgrComponent* PostProcMgrComp = OwnerComp.Get())
	{
		PostProcMgrComp->bExposureBiasCurveOverride = bOverride;

		if (bOverride)
		{
			PostProcMgrComp->AutoExposureBiasCurve = IsDayTime() ? ExposureCompensationCurve : NightExposureCompensationCurve;
		}
		else
		{
			PostProcMgrComp->AutoExposureBiasCurve = nullptr;
		}
	}
}

void UCameraPostProcessNukeExplosion::InitRichCurve()
{
	CacheMaterialCurve = MaterialCurve.GetRichCurve();
	CacheExposureCurve = ExposureCurve.GetRichCurve();
	CacheNightExposureCurve = NightExposureCurve.GetRichCurve();
	CacheAngleDecayCurve = AngleDecayCurve.GetRichCurve();
}

float UCameraPostProcessNukeExplosion::CalcExplosionAngle()
{
	UNeonCameraPostProcessMgrComponent* PostProcMgrComp = OwnerComp.Get();
	if (!PostProcMgrComp)
	{
		return 1.0f;
	}
	ALyraPlayerController* LPC = OwnerComp->GetGetOwnerController();
	if (!LPC)
	{
		return 1.0f;
	}
	auto Camera = LPC->PlayerCameraManager;
	if (!CacheGrenadeLocation.IsNearlyZero() && Camera)
	{
		// 相机正前方向向量
		FVector CameraForward = Camera->GetCameraRotation().Vector();

		// 相机位置
		FVector CameraLocation = Camera->GetCameraLocation();
		// 由相机指向爆炸物的方向向量
		FVector Direction = CacheGrenadeLocation - CameraLocation;
		Direction.Normalize();
		// 向量点乘
		float DotProduct = FVector::DotProduct(CameraForward, Direction);
		DotProduct = FMath::Clamp(DotProduct, -1.0f, 1.0f);
		return DotProduct;
	}
	return 1.0f;
}

bool UCameraPostProcessNukeExplosion::IsDayTime()
{
	if (AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		// 白天黑夜读取接口临时放置于ULyraTeamCreationComponent
		if (ULyraTeamCreationComponent* TeamComp = GameState->FindComponentByClass<ULyraTeamCreationComponent>())
		{
			return TeamComp->IsDayTime();
		}
	}
	return true;
}

void UCameraPostProcessNukeExplosion::ChangeUDSExposureCurve(bool bOverride)
{
	if (UDSBPClass)
	{
		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), UDSBPClass, FoundActors);
		if (!FoundActors.IsEmpty() && FoundActors[0])
		{
			UPostProcessComponent* PostProcessComp =  FoundActors[0]->FindComponentByClass<UPostProcessComponent>();
			if (PostProcessComp)
			{
				if (bOverride)
				{
					CacheCurveFloat = PostProcessComp->Settings.AutoExposureBiasCurve;
					PostProcessComp->Settings.AutoExposureBiasCurve = IsDayTime() ? ExposureCompensationCurve : NightExposureCompensationCurve;
				}
				else
				{
					// 恢复默认参数
					PostProcessComp->Settings.AutoExposureBiasCurve = CacheCurveFloat;
				}
			}
		}
	}
}