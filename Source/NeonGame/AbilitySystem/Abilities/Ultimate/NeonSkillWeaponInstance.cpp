
#include "NeonSkillWeaponInstance.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/NeonAbilitySystemBlueprintLibrary.h"
#include "Base/Character/NeonCharacterBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Messages/NeonGameplayMessageStructType.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonSkillWeaponInstance)


UNeonSkillWeaponInstance::UNeonSkillWeaponInstance(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UNeonSkillWeaponInstance::OnEquipped()
{
	Super::OnEquipped();

	if (ANeonCharacterBase* NeonPawn = Cast<ANeonCharacterBase>(GetPawn()))
	{
		// 发送技能激活事件
		SendActivateMessage(NeonPawn, true);

		// 进入靶向瞄准状态
		if (bSwitchRotationMode)
		{
			// 统一到LyraCharacter::OnAbilityActivatedCallback中实现
			// 
			// UNeonAbilitySystemBlueprintLibrary::SetTargetedRotationMode(NeonPawn);
		}

		// 配置技能瞄准镜头, 才走如下逻辑
		if (SkillAimingTag.IsValid())
		{
			if (auto NeonMovementComponentBase = Cast<UNeonCharacterMovementComponentBase>(NeonPawn->GetMovementComponent()))
			{
				// 速度缩放
				NeonMovementComponentBase->SetSpeedScale(SpeedScale);
			}

			// 记录技能瞄准状态
			LastCharacterState = ENeonCharacterState::SkillADS;

			// 进入技能瞄准镜头
			if (UAbilitySystemComponent* ASC = NeonPawn->GetAbilitySystemComponent())
			{
				ASC->AddLooseGameplayTag(SkillAimingTag);
			}
		}
	}
}

void UNeonSkillWeaponInstance::OnUnequipped()
{
	if (ANeonCharacterBase* NeonPawn = Cast<ANeonCharacterBase>(GetPawn()))
	{
		// 发送技能注销事件
		SendActivateMessage(NeonPawn, false);

		// 进入轴向状态
		if (bSwitchRotationMode)
		{
			// 统一到LyraCharacter::OnAbilityEnded中实现
			// NeonPawn->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
		}

		if (auto NeonMovementComponentBase = Cast<UNeonCharacterMovementComponentBase>(NeonPawn->GetMovementComponent()))
		{
			NeonMovementComponentBase->SetSpeedScale(1.0f);
		}
		// 退出技能瞄准镜头
		if (UAbilitySystemComponent* ASC = NeonPawn->GetAbilitySystemComponent())
		{
			ASC->RemoveLooseGameplayTag(SkillAimingTag);
			ASC->RemoveLooseGameplayTag(DiveAimingTag);
		}
	}

	Super::OnUnequipped();
}

void UNeonSkillWeaponInstance::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (GetPawn()->IsLocallyControlled())
	{
		if (ANeonCharacterBase* NeonPawn = Cast<ANeonCharacterBase>(GetPawn()))
		{
			if (NeonPawn->GetNeonCharacterState().HasState(ENeonCharacterState::Dive) && LastCharacterState != ENeonCharacterState::Dive)
			{
				OnEnterDiveState();
				LastCharacterState = ENeonCharacterState::Dive;
			}
			else if (!NeonPawn->GetNeonCharacterState().HasState(ENeonCharacterState::Dive) && LastCharacterState == ENeonCharacterState::Dive)
			{
				OnExitDiveState();
				LastCharacterState = ENeonCharacterState::SkillADS;
			}
		}
	}
}

void UNeonSkillWeaponInstance::SendActivateMessage(APawn* NeonPawn, bool bEquipped)
{
	FNeonMessageWithBool NeonMessage;
	NeonMessage.bFlag = bEquipped;
	NeonMessage.Instigator = NeonPawn;

	if (GetPawn() && GetPawn()->IsLocallyControlled())
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		MessageSubsystem.BroadcastMessage(EquipEventTag, NeonMessage);
		UE_LOG(LogTemp, Log, TEXT("SendEuipMessage: %f"), GetWorld()->GetTimeSeconds());
	}
}

void UNeonSkillWeaponInstance::OnEnterDiveState()
{
	UE_LOG(LogTemp, Log, TEXT("Entered Dive State"));

	if (ANeonCharacterBase* NeonPawn = Cast<ANeonCharacterBase>(GetPawn()))
	{
		if (UAbilitySystemComponent* ASC = NeonPawn->GetAbilitySystemComponent())
		{
			if (ASC->HasMatchingGameplayTag(SkillAimingTag))
			{
				ASC->RemoveLooseGameplayTag(SkillAimingTag);
				ASC->AddLooseGameplayTag(DiveAimingTag);
			}
		}
	}
}

void UNeonSkillWeaponInstance::OnExitDiveState()
{
	UE_LOG(LogTemp, Log, TEXT("Exited Dive State"));

	if (ANeonCharacterBase* NeonPawn = Cast<ANeonCharacterBase>(GetPawn()))
	{
		if (UAbilitySystemComponent* ASC = NeonPawn->GetAbilitySystemComponent())
		{
			if (ASC->HasMatchingGameplayTag(DiveAimingTag))
			{
				ASC->RemoveLooseGameplayTag(DiveAimingTag);
				ASC->AddLooseGameplayTag(SkillAimingTag);
			}
		}
	}
}