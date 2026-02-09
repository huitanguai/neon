
#include "NeonElecBuff.h"
#include "AI/Character/NeonAICharacter.h"
#include "LyraLogChannels.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Tools/NeonLogSetting.h"

void UNeonElecBuff::ProcessBuffTick(float DeltaTime)
{
	Super::ProcessBuffTick(DeltaTime);
}

void UNeonElecBuff::OnBuffApplied(FBuffContext* Context)
{
	Super::OnBuffApplied(Context);
	
	SetCMCSpeedRatio(SpeedRatio);
}

void UNeonElecBuff::OnBuffRemoved(FBuffContext* Context)
{
	Super::OnBuffRemoved(Context);
	
	SetCMCSpeedRatio(InitialSpeedRatio);
}

void UNeonElecBuff::SetCMCSpeedRatio(float InSpeedRatio) const
{
	AActor* Target = Owner.Get();
	// if (!IsValid(Target) || !Target->IsA(ANeonAICharacter::StaticClass()))
	// {
	// 	return;
	// }

	if (!IsValid(Target))
	{
		return;
	}
	if (bIsOnlyApplyToAI && !Target->IsA(ANeonAICharacter::StaticClass()))
	{
		return;
	}

	
	
	if (UNeonCharacterMovementComponentBase* CMC = Target->FindComponentByClass<UNeonCharacterMovementComponentBase>())
	{
		CMC->SetSpeedScale(InSpeedRatio);
	}

	if (bEnableDebug)
	{
		FString InstigatorName = Instigator.Get() ? Instigator.Get()->GetName() : FString("");
		NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("%hs Owner: %s Instigator: %s InSpeedRatio=%.2f"), __FUNCTION__, *Target->GetName(), *InstigatorName, InSpeedRatio);
	}
}

void UNeonElecBuff::BeginDestroy()
{
	Super::BeginDestroy();
}