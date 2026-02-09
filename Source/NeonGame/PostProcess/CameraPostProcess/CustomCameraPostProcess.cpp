#include "CustomCameraPostProcess.h"
#include "NeonCameraPostProcessMgrComponent.h"
#include "Input/AimAssistTargetComponent.h"

void UCustomCameraPostProcess::Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag)
{
	//TargetCamera = MakeWeakObjectPtr(TC);
	OwnerComp = MakeWeakObjectPtr(PostProcMgrComp);
	Tag = InGameplayTag;
}

int32 UCustomCameraPostProcess::StartCameraPostProcess(const TArray<FString>& StrArgs)
{
	return -1;
}

void UCustomCameraPostProcess::EndCameraPostProcess()
{
}

void UCustomCameraPostProcess::SetParameterByVector(FName ParameterName, FVector ParameterValue)
{
	
}

void UCustomCameraPostProcess::RemoveCameraPostProcessMaterial(TObjectPtr<UObject> PPM/*const FWeightedBlendable& PPWM*/)
{
    UNeonCameraPostProcessMgrComponent* CPPMC = OwnerComp.Get();
    if (!IsValid(CPPMC)) return;
    const bool bRemoved = CPPMC->RemoveRuntimeBlendable(PPM);
    if (!bRemoved) return;
    CPPMC->SubCameraPostProcessCount(Tag, 1);
}

bool UCustomCameraPostProcess::AddCameraPostProcessBlendable(TScriptInterface<IBlendableInterface> InBlendableObject, float InWeight)
{
    UNeonCameraPostProcessMgrComponent* CPPM = OwnerComp.Get();
    return CPPM->AddRuntimeBlendable(InBlendableObject, InWeight);
}
