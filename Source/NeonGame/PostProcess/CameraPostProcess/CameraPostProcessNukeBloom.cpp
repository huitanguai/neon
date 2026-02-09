#include "CameraPostProcessNukeBloom.h"

#include "NeonCameraPostProcessMgrComponent.h"
#include "Components/PostProcessComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"

void UCameraPostProcessNukeBloom::Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag)
{
	Super::Init(CameraComp, PostProcMgrComp, InGameplayTag);
	InitRichCurve();
	
	const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
	if (nullptr != NeonGameplayGlobalGameSetting)
	{
		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsWithTag(PostProcMgrComp, NeonGameplayGlobalGameSetting->UltraDynamicSky.GetTagName(), FoundActors);
		if (!FoundActors.IsEmpty() && FoundActors[0]->IsValidLowLevel())
		{
			DynamicSkyActor = FoundActors[0];
		}
	}
}

int32 UCameraPostProcessNukeBloom::StartCameraPostProcess(const TArray<FString>& StrArgs)
{
	if (!DynamicSkyActor)
		return 0;
	
	CachePostProcessComponent = DynamicSkyActor->GetComponentByClass<UPostProcessComponent>();
	if (!CachePostProcessComponent)
		return 0;

	// InitialBloomIntensity = CachePostProcessComponent->Settings.BloomIntensity;
	InitialBloomIntensity = UNeonBlueprintFunctionLibrary::GetBlueprintFunction_Float(DynamicSkyActor,"GetBloomIntensity");
	NEON_UE_LOG(this, LogNeonCamera, Log, TEXT("UCameraPostProcessNukeBloom::StartCameraPostProcess InitialBloomIntensity %.2f "), InitialBloomIntensity);
	bEnable = true;
	
	return 1;
}

void UCameraPostProcessNukeBloom::EndCameraPostProcess()
{
	CumulativeTime = 0.f;
	bEnable = false;
	if (CachePostProcessComponent)
	{
		UNeonBlueprintFunctionLibrary::CallBlueprintFunction_Float(DynamicSkyActor,"SetBloomIntensity",InitialBloomIntensity);
		// CachePostProcessComponent->Settings.BloomIntensity = InitialBloomIntensity;
	}
}

void UCameraPostProcessNukeBloom::Tick(float DeltaTime)
{
	if (!DynamicSkyActor || !CachePostProcessComponent || !bEnable)
		return;

	CumulativeTime += DeltaTime;
	if (CumulativeTime >= PostProcessTime)
	{
		EndCameraPostProcess();
		return;
	}

	const float BloomIntensityValue = CacheBloomCurve->Eval(CumulativeTime);
	float RealValue = UNeonBlueprintFunctionLibrary::CallBlueprintFunction_Float(DynamicSkyActor,"SetBloomIntensity",BloomIntensityValue);
	NEON_UE_LOG(this, LogNeonCamera, Log, TEXT("UCameraPostProcessNukeBloom::Tick CumulativeTime %.2f BloomIntensityValue %.2f  RealValue %.2f"), CumulativeTime, BloomIntensityValue, RealValue);
	// CachePostProcessComponent->Settings.BloomIntensity = BloomIntensityValue;
}

void UCameraPostProcessNukeBloom::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EndCameraPostProcess();
	Super::EndPlay(EndPlayReason);
}

void UCameraPostProcessNukeBloom::InitRichCurve()
{
	CacheBloomCurve = BloomCurve.GetRichCurve();
}
