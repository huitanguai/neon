#include "CameraPostProcessCommon.h"

#include "NeonCameraPostProcessMgrComponent.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/LyraPlayerController.h"

void UCameraPostProcessCommon::Tick(float DeltaTime)
{
	if (!IsHas) return;

	if (TotalTime <= PostProcessFadeInTime + UE_KINDA_SMALL_NUMBER)
	{
		float value = FMath::IsNearlyZero(PostProcessFadeInTime) ? 1.f : (TotalTime / PostProcessFadeInTime);
		SetProgramValue(value);
	}
	else if(TotalTime >= PostProcessTime - PostProcessFadeOutTime)
	{
		float value = FMath::IsNearlyZero(PostProcessFadeOutTime) ? 1.f : ((PostProcessTime - TotalTime) / PostProcessFadeOutTime);
		SetProgramValue(value);
	}

	if (TotalTime > PostProcessTime)
	{
		IsHas = false;
		RemovePostProcess();
		SetProgramValue(0.f);
	}

	TotalTime += DeltaTime;
}

void UCameraPostProcessCommon::Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag)
{
	Super::Init(CameraComp, PostProcMgrComp, InGameplayTag);

	UNeonCameraPostProcessMgrComponent* CPPMC = OwnerComp.Get();
	if (!IsValid(CPPMC)) return;
	ALyraPlayerController* LPC = CPPMC->GetGetOwnerController();
	if (!IsValid(LPC)) return;
	LPC->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::OnPossessedPawnChangedEvent);
	ALyraCharacter* LC = CPPMC->GetGetOwnerCharacter();
	if (!IsValid(LC)) return;
	ULyraHealthComponent* HC = LC->GetHealthComponent();
	check(HC);
	HC->OnDeathStarted.AddUniqueDynamic(this, &ThisClass::HandleDeathStarted);
}

int32 UCameraPostProcessCommon::StartCameraPostProcess(const TArray<FString>& StrArgs)
{
	if (!MaterialParameter && !MID)
	{
		MID = UMaterialInstanceDynamic::Create(PPMaterial, this);
	}
	if (AddPostProcess())
	{
		TotalTime = 0.f;
		IsHas = true;
		return 1;
	}
	SetProgramValue(0.f);
	return 0;
}

void UCameraPostProcessCommon::EndCameraPostProcess()
{
	if (TotalTime + PostProcessFadeOutTime  < PostProcessTime && !bStopImmediate)
	{
		TotalTime = PostProcessTime - PostProcessFadeOutTime;
		return;
	}
	RemovePostProcess();
	SetProgramValue(0.f);
	IsHas = false;
	TotalTime = 0.f;
}

void UCameraPostProcessCommon::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemovePostProcess();
	IsHas = false;
	TotalTime = 0.f;
}

void UCameraPostProcessCommon::HandleDeathStarted(AActor* OwningActor)
{
	EndCameraPostProcess();
}

void UCameraPostProcessCommon::OnPossessedPawnChangedEvent(APawn* OldPawn, APawn* NewPawn)
{
	ALyraCharacter* OldCharacter = Cast<ALyraCharacter>(OldPawn);
	if (IsValid(OldCharacter) && OldCharacter->GetHealthComponent())
	{
		OldCharacter->GetHealthComponent()->OnDeathStarted.RemoveDynamic(this, &ThisClass::HandleDeathStarted);
	}
	ALyraCharacter* NewCharacter = Cast<ALyraCharacter>(NewPawn);
	if (IsValid(NewCharacter) && NewCharacter->GetHealthComponent())
	{
		NewCharacter->GetHealthComponent()->OnDeathStarted.AddUniqueDynamic(this, &ThisClass::HandleDeathStarted);
	}
}

bool UCameraPostProcessCommon::AddPostProcess()
{
	if (MaterialParameter)
	{
		return AddCameraPostProcessBlendable(PPMaterial);
	}
	else if (MID)
	{
		return AddCameraPostProcessBlendable(MID);
	}
	return false;
}

void UCameraPostProcessCommon::SetProgramValue(float value)
{
	if (MaterialParameter)
	{
		UKismetMaterialLibrary::SetScalarParameterValue(this, MaterialParameter, ProgramValue, value);
	}
	else
	{
		if (MID) MID->SetScalarParameterValue(ProgramValue, value);
	}
}

void UCameraPostProcessCommon::RemovePostProcess()
{
	if (MaterialParameter)
	{
		RemoveCameraPostProcessMaterial(PPMaterial);
	}
	else
	{
		if (MID) RemoveCameraPostProcessMaterial(MID);
	}
}