#include "NeonGameplayAbility_ShootWeapon_PickCard.h"

#include "NeonPickCardShootWeaponInstance.h"
#include "NeonWeaponStateComponent.h"
#include "TimerManager.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Net/UnrealNetwork.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

void UNeonGameplayAbility_ShootWeapon_PickCard::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo,
                                                              const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);
	InitializeCardWeights();
	CurCardID = PickFirstCard();
	if (GetAvatarActorFromActorInfo())
	{
		GetAvatarActorFromActorInfo()->ForceNetUpdate();
	}
}


void UNeonGameplayAbility_ShootWeapon_PickCard::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                                const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                                const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(CharacterBase))
		{
			CurCardID = PickFirstCard();
			SwitchCardInTimer();
			GetWorld()->GetTimerManager().SetTimer(
				PickCardTimerHandle,
				this,
				&UNeonGameplayAbility_ShootWeapon_PickCard::SwitchCardInTimer,
				SwitchInterval,
				true
			);
		}
	}

}

void UNeonGameplayAbility_ShootWeapon_PickCard::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	if (PickCardTimerHandle.IsValid())
	{
		if (GetWorld())
		{
			GetWorld()->GetTimerManager().ClearTimer(PickCardTimerHandle);
			if (GetNeonWeaponStateComponent())
			{
				GetNeonWeaponStateComponent()->ServerSetPickCardID(CurCardID);
			}
			if (UNeonPickCardShootWeaponInstance* PickCardShootWeaponInstance = Cast<UNeonPickCardShootWeaponInstance>(GetShootWeaponInstance()))
			{
				PickCardShootWeaponInstance->SetCurCardID(CurCardID);
			}
		}
	}
}

int32 UNeonGameplayAbility_ShootWeapon_PickCard::PickFirstCard()
{
	// 如果权重数组为空（比如首次调用），先初始化
	if (CardWeights.Num() == 0)
	{
		InitializeCardWeights();
	}

	// 1. 计算总权重
	int32 TotalWeight = 0;
	for (const int32 Weight : CardWeights)
	{
		TotalWeight += Weight;
	}
    
	if (TotalWeight <= 0)
	{
		// 异常情况处理：如果总权重为0，无法抽牌，返回一个默认值并重置权重
		UE_LOG(LogTemp, Error, TEXT("PickNextCard: TotalWeight is zero! Resetting weights."));
		InitializeCardWeights();
		return 0; // 返回默认牌ID 0 (蓝)
	}

	// 2. 生成一个 1 到 TotalWeight 之间的随机整数
	const int32 RandomRoll = FMath::RandRange(1, TotalWeight);

	// 3. 根据随机数确定抽中了哪个区间（哪个牌的ID）
	int32 CumulativeWeight = 0;
	int32 PickedCardID = -1; // 初始化为无效ID

	// 使用带索引的循环来遍历数组
	for (int32 i = 0; i < CardWeights.Num(); ++i)
	{
		CumulativeWeight += CardWeights[i];
		if (RandomRoll <= CumulativeWeight)
		{
			PickedCardID = i; // 我们找到了牌的ID，就是当前数组的索引
			break; // 找到了，跳出循环
		}
	}

	// 健壮性检查：如果因为某种原因没找到（比如浮点数精度问题，虽然这里是整数不会有），给一个默认值
	if (PickedCardID == -1)
	{
		UE_LOG(LogTemp, Warning, TEXT("PickNextCard: Failed to pick a card, defaulting to ID 0."));
		PickedCardID = 0;
	}
    
	// --- 4. 更新权重 ---
	for (int32 i = 0; i < CardWeights.Num(); ++i)
	{
		if (i == PickedCardID)
		{
			// a. 抽中的牌，权重重置为1
			CardWeights[i] = 1;
		}
		else
		{
			// b. 未抽中的牌，权重增加1
			CardWeights[i]++;
		}
	}
    
	// (可选) 打印日志用于调试
	NEON_UE_LOG(GetAvatarActorFromActorInfo(),LogNeonWeapon, Log, TEXT("Picked Card ID: %d. New Weights -> Blue: %d, Red: %d, Yellow: %d"), 
		PickedCardID, CardWeights[0], CardWeights[1], CardWeights[2]);

	// 5. 返回抽中的牌的ID
	return PickedCardID;
}

void UNeonGameplayAbility_ShootWeapon_PickCard::InitializeCardWeights()
{
	CardWeights.Empty(); // 清空旧数据
	CardWeights.Add(1);
	CardWeights.Add(1);
	CardWeights.Add(1);
}

void UNeonGameplayAbility_ShootWeapon_PickCard::SwitchCardInTimer_Implementation()
{
	NEON_UE_LOG(GetAvatarActorFromActorInfo(),LogNeonWeapon, Warning, TEXT("C++ SwitchCardInTimer "));
}
