#include "CameraPostProcessMonsterBeHit.h"

#include "Materials/MaterialInstanceDynamic.h"
FMaterialParameterInfo UCameraPostProcessMonsterBeHit::MyParameterInfo = FMaterialParameterInfo(FName("ProgramRandomSeed"));

void UCameraPostProcessMonsterBeHit::Tick(float DeltaTime)
{
	if (CurStack < 1) return;
	TArray<int32> RemoveIndexs;
	for (int i = 0; i < MIDs.Num() && i < CurStack; i++)
	{
		
		
		UMaterialInstanceDynamic* temp = Cast<UMaterialInstanceDynamic>(MIDs[i]);
		if (!IsValid(temp)) continue;

		if (TotalTimes[i] <= PostProcessFadeInTime + UE_KINDA_SMALL_NUMBER)
		{
			float value = FMath::IsNearlyZero(PostProcessFadeInTime) ? 1.f : (TotalTimes[i] / PostProcessFadeInTime);
			temp->SetScalarParameterValue(ProgramValue, value);
		}
		else if (TotalTimes[i] >= PostProcessTime - PostProcessFadeOutTime)
		{
			float value = FMath::IsNearlyZero(PostProcessFadeOutTime) ? 1.f : ((PostProcessTime - TotalTimes[i]) / PostProcessFadeOutTime);
			temp->SetScalarParameterValue(ProgramValue, value);
		}
		
		if (TotalTimes[i] > PostProcessTime)
		{
			temp->SetScalarParameterValue(ProgramValue, 0.f);
			RemoveIndexs.Add(i);
		}

		TotalTimes[i] += DeltaTime;
	}

	if (RemoveIndexs.Num() < 1) return;

	for (int32 i = RemoveIndexs.Num() - 1; i >= 0; --i)
	{
		RemoveCameraPP(RemoveIndexs[i]);
	}
}



void UCameraPostProcessMonsterBeHit::Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag)
{
	Super::Init(CameraComp, PostProcMgrComp, InGameplayTag);

	CurStack = 0;
	RandList = { 1.f, 2.f, 3.f, 4.f, };
}

int32 UCameraPostProcessMonsterBeHit::StartCameraPostProcess(const TArray<FString>& StrArgs)
{

	//ULyraCameraComponent* TargetCameraPtr = TargetCamera.Get();
	if (/*!IsValid(TargetCameraPtr) || */!PPMaterial) return CurStack;

	if (CurStack >= StackMax)
	{
		RemoveCameraPP(0);
	}
	if (MIDs.Num() < StackMax)
	{
		UMaterialInstanceDynamic* DPPMaterial = UMaterialInstanceDynamic::Create(PPMaterial, this);
		if (!DPPMaterial) return CurStack;
		//FWeightedBlendable Temp(1.f, DPPMaterial);
		MIDs.Add(DPPMaterial);
		TotalTimes.Add(0.f);
	}
	float rr = 0.f;
	if (RandList.Num() > 0)
	{
		int ri = FMath::RandRange(0, RandList.Num()-1);
		rr = RandList[ri];
		RandList.RemoveAt(ri);
	}
	else
	{
		rr = FMath::RandRange(0, 4);
	}
	UMaterialInstanceDynamic* Free = MIDs[CurStack]/*Cast<UMaterialInstanceDynamic>(WMBs[CurStack].Object)*/;
	if (!IsValid(Free)) return CurStack;
	Free->SetScalarParameterValue(ProgramRandomSeed, rr);
	if (AddCameraPostProcessBlendable(Free))
	{
		CurStack += 1;
	}
;	//TargetCameraPtr->AddOrUpdateBlendable(Free);
	//TargetCameraPtr->PostProcessSettings.WeightedBlendables.Array.Add(WMBs[CurStack]);
	
	
	return CurStack;
}

void UCameraPostProcessMonsterBeHit::EndCameraPostProcess()
{
	
}

void UCameraPostProcessMonsterBeHit::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (int32 i = 0; i < MIDs.Num(); i++)
	{
		RemoveCameraPostProcessMaterial(MIDs[i]);
	}
	CurStack = 0;
	MIDs.Empty();
	TotalTimes.Empty();
}

void UCameraPostProcessMonsterBeHit::RemoveCameraPP(int32 index)
{
	if (MIDs.Num() < index + 1) return;

	RemoveCameraPostProcessMaterial(MIDs[index]);
	//FWeightedBlendable Temp = WMBs[index];
	UMaterialInstanceDynamic* Free = MIDs[index]/*Cast<UMaterialInstanceDynamic>(Temp.Object)*/;
	if (IsValid(Free))
	{
		Free->SetScalarParameterValue(ProgramValue, 0.f);
		float result;
		Free->GetScalarParameterValue(MyParameterInfo, result);
		RandList.Add(result);
	}

	MIDs.RemoveAt(index);
	MIDs.Add(Free);
	TotalTimes.RemoveAt(index);
	TotalTimes.Add(0.f);
	CurStack -= 1;
}