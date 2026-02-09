#include "CameraPostProcessPlayerHPReduce.h"

#include "NeonCameraPostProcessMgrComponent.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/LyraPlayerController.h"
#include "UI/Subsystem/LyraUIManagerSubsystem.h"
#include "UMGExtCore/GameMainWndMgr.h"

void UCameraPostProcessPlayerHPReduce::Init(ULyraCameraComponent* CameraComp, UNeonCameraPostProcessMgrComponent* PostProcMgrComp, const FGameplayTag& InGameplayTag)
{
	Super::Init(CameraComp, PostProcMgrComp, InGameplayTag);

	UNeonCameraPostProcessMgrComponent* CPPMC = OwnerComp.Get();
	if (!IsValid(CPPMC)) return;
	ALyraPlayerController* LPC = CPPMC->GetGetOwnerController();
	if (!IsValid(LPC)) return;
	ENetMode CNetMode = CPPMC->GetNetMode();
	ENetRole CNetRole = CPPMC->GetOwnerRole();
	LPC->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::OnPossessedPawnChangedEvent);
	ALyraCharacter* LC = CPPMC->GetGetOwnerCharacter();
	if (!IsValid(LC)) return;
	ULyraHealthComponent* HC = LC->GetHealthComponent();
	check(HC);
	HC->OnDeathStarted.AddUniqueDynamic(this, &ThisClass::HandleDeathStarted);
	HC->OnHealthChanged.AddUniqueDynamic(this, &ThisClass::HandleHealthChanged);
}

int32 UCameraPostProcessPlayerHPReduce::StartCameraPostProcess(const TArray<FString>& StrArgs)
{
	APlayerCameraManager* PlayerCameraManager = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0);

	if (IsValid(PlayerCameraManager))
	{
		CameraModifierLowHPInstance = PlayerCameraManager->AddNewCameraModifier(CameraModifierLowHP);
	}

	TotalTime = 0.f;
	PostProcessTime = -1.f;
	IsHas = true;
	return 1;
}

void UCameraPostProcessPlayerHPReduce::EndCameraPostProcess()
{
	APlayerCameraManager* PlayerCameraManager = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0);

	if (IsValid(PlayerCameraManager))
	{
		PlayerCameraManager->RemoveCameraModifier(CameraModifierLowHPInstance);
		CameraModifierLowHPInstance = nullptr;
	}
	//if(MID) MID->SetScalarParameterValue(ProgressValue, 0.f);
	PostProcessTime = -1.f;
	IsHas = false;
	TotalTime = 0.f;
}

void UCameraPostProcessPlayerHPReduce::Tick(float DeltaTime)
{
	if (!IsHas/* || !MID*/)
	{
		return;
	}

	if (TotalTime <= PostProcessFadeInTime + UE_KINDA_SMALL_NUMBER)
	{
		float value = FMath::IsNearlyZero(PostProcessFadeInTime) ? 1.f : (TotalTime / PostProcessFadeInTime);
		//MID->SetScalarParameterValue(ProgressValue, value);
	}
	else if (PostProcessTime > 0 && TotalTime >= PostProcessTime - PostProcessFadeOutTime)
	{
		float value = FMath::IsNearlyZero(PostProcessFadeOutTime) ? 1.f : ((PostProcessTime - TotalTime) / PostProcessFadeOutTime);
		//MID->SetScalarParameterValue(ProgressValue, value);
	}

	if (PostProcessTime > 0 && TotalTime > PostProcessTime)
	{
		IsHas = false;
		EndCameraPostProcess();
	}

	TotalTime += DeltaTime;
}

void UCameraPostProcessPlayerHPReduce::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EndCameraPostProcess();
	//MID = nullptr;
}

void UCameraPostProcessPlayerHPReduce::OnPossessedPawnChangedEvent(APawn* OldPawn, APawn* NewPawn)
{
	ALyraCharacter* OldCharacter = Cast<ALyraCharacter>(OldPawn);
	if (IsValid(OldCharacter)) {
		if (IsValid(OldCharacter) && OldCharacter->GetHealthComponent())
		{

			OldCharacter->GetHealthComponent()->OnDeathStarted.RemoveDynamic(this, &ThisClass::HandleDeathStarted);
			OldCharacter->GetHealthComponent()->OnHealthChanged.RemoveDynamic(this, &ThisClass::HandleHealthChanged);
		}
	}
	ALyraCharacter* NewCharacter = Cast<ALyraCharacter>(NewPawn);
	if (IsValid(NewCharacter)) {
		if (IsValid(NewCharacter) && NewCharacter->GetHealthComponent())
		{
			NewCharacter->GetHealthComponent()->OnDeathStarted.AddUniqueDynamic(this, &ThisClass::HandleDeathStarted);
			NewCharacter->GetHealthComponent()->OnHealthChanged.AddUniqueDynamic(this, &ThisClass::HandleHealthChanged);
		}
	}
}

void UCameraPostProcessPlayerHPReduce::HandleHealthChanged(ULyraHealthComponent* HealthComponent, float OldValue, float NewValue, AActor* Instigator)
{
	float MaxHP = HealthComponent->GetMaxHealth();
	float newPerc = NewValue / MaxHP;
	if (IsHas && NewValue <= UE_KINDA_SMALL_NUMBER)
	{
		EndCameraPostProcess();
	}
	else if (!IsHas && NewValue > UE_KINDA_SMALL_NUMBER && newPerc <= TriggerHPRatio)
	{
		UNeonCameraPostProcessMgrComponent* CPPMC = OwnerComp.Get();
		if (!IsValid(CPPMC)) return;
		CPPMC->StartCameraPostProcessByTag(Tag);
	}
	else if (IsHas && newPerc > TriggerHPRatio)
	{
		TotalTime = PostProcessFadeInTime + UE_KINDA_SMALL_NUMBER;
		PostProcessTime = PostProcessFadeInTime + PostProcessFadeOutTime;
	}
}
void UCameraPostProcessPlayerHPReduce::HandleDeathStarted(AActor* OwningActor)
{
	EndCameraPostProcess();
}
