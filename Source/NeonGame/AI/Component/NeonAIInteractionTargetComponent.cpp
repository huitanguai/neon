#include "NeonAIInteractionTargetComponent.h"

#include "BlueprintNodeHelpers.h"
#include "GameplayTagContainer.h"
#include "NeonAIPerceptionComponent.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AI/NeonAICommon.h"
#include "AI/NeonAILog.h"
#include "AI/Character/NeonAIController.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Character/LyraCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Player/NeonPlayerController.h"
#include "Algo/Reverse.h"
#include "GameplayTagsManager.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/NeonAbilitySystemBlueprintLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"

namespace UE::NeonAI
{
	bool bEnableInteractionTargetComponent = true;
	FAutoConsoleVariableRef CVarbEnableInteractionTargetComponent(TEXT("Neon.AI.Interaction.Enable"), bEnableInteractionTargetComponent, TEXT("enable interaction target component"), ECVF_Cheat);

	bool bEnableInteractionIfTokenTagNotFound = true;
	FAutoConsoleVariableRef CVarbEnableInteractionIfTokenTagNotFound(TEXT("Neon.AI.Interaction.EnableTokenTagNotFound"), bEnableInteractionIfTokenTagNotFound, TEXT("enable interaction target skill request if tag not found"), ECVF_Cheat);

	bool bUseOnlyFirstConfiguredTagInLineage = false;
	FAutoConsoleVariableRef CVarbUseOnlyFirstConfiguredTagInLineage(TEXT("Neon.AI.Interaction.UseOnlyFirstConfiguredTagInLineage"), bUseOnlyFirstConfiguredTagInLineage, TEXT("if true, only use first configured tag in lineage; if false, use all configured tags in lineage"), ECVF_Cheat);

	bool bEnableInteractionMemoryDump = false;
	FAutoConsoleVariableRef CVarbEnableInteractionMemoryDump(TEXT("Neon.AI.Interaction.MemoryDumpEnable"), bEnableInteractionMemoryDump, TEXT("enable interaction memory dump logging"), ECVF_Cheat);

	float InteractionMemoryDumpInterval = 5.f;
	FAutoConsoleVariableRef CVarInteractionMemoryDumpInterval(TEXT("Neon.AI.Interaction.MemoryDumpInterval"), InteractionMemoryDumpInterval, TEXT("memory dump interval (seconds); <=0 disables"), ECVF_Cheat);

	float InteractionMemoryDumpOffset = 0.f;
	FAutoConsoleVariableRef CVarInteractionMemoryDumpOffset(TEXT("Neon.AI.Interaction.MemoryDumpOffset"), InteractionMemoryDumpOffset, TEXT("memory dump initial offset (seconds)"), ECVF_Cheat);
}

namespace
{
	void PruneAndRefreshMemoryInfos(TArray<FNeonAIInteractionActorMemoryInfo>& Infos, float Now)
	{
		for (int32 Index = Infos.Num() - 1; Index >= 0; --Index)
		{
			FNeonAIInteractionActorMemoryInfo& MemoryInfo = Infos[Index];
			if (!MemoryInfo.ActorWeakPtr.IsValid())
			{
				Infos.RemoveAtSwap(Index, 1, EAllowShrinking::No);
				continue;
			}

			const float RemainingTime = MemoryInfo.ExpireTime - Now;
			if (RemainingTime <= 0.f)
			{
				Infos.RemoveAtSwap(Index, 1, EAllowShrinking::No);
				continue;
			}

			MemoryInfo.ValidTime = RemainingTime;
		}
	}

	void AddOrRefreshMemoryInfo(TArray<FNeonAIInteractionActorMemoryInfo>& Infos, int32 Capacity, AActor* Actor, float Now, float MemoryTime)
	{
		if (!IsValid(Actor) || Capacity <= 0 || MemoryTime <= 0.f)
		{
			return;
		}

		if (!Infos.IsEmpty())
		{
			PruneAndRefreshMemoryInfos(Infos, Now);
		}

		const float ExpireTime = Now + MemoryTime;
		for (FNeonAIInteractionActorMemoryInfo& MemoryInfo : Infos)
		{
			if (MemoryInfo.ActorWeakPtr.Get() == Actor)
			{
				MemoryInfo.ExpireTime = ExpireTime;
				MemoryInfo.ValidTime = MemoryTime;
				if (ANeonAICharacter* NeonAI = Cast<ANeonAICharacter>(Actor))
				{
					MemoryInfo.ActorNetGUID = NeonAI->GetNetworkGUID();
				}
				return;
			}
		}

		if (Infos.Num() >= Capacity)
		{
			int32 OldestIndex = 0;
			float OldestExpireTime = Infos[0].ExpireTime;
			for (int32 Index = 1; Index < Infos.Num(); ++Index)
			{
				if (Infos[Index].ExpireTime < OldestExpireTime)
				{
					OldestExpireTime = Infos[Index].ExpireTime;
					OldestIndex = Index;
				}
			}
			Infos.RemoveAtSwap(OldestIndex, 1, EAllowShrinking::No);
		}

		Infos.Emplace(Actor, ExpireTime, MemoryTime);
	}
}

FString UNeonAIInteractionTargetComponent::DumpMemorySection(const TCHAR* Label, const FNeonAIInteractionMemoryInfo& MemoryInfo, TOptional<float> NowOverride) const
{
	const AActor* Owner = GetOwner();
	const FString OwnerName = GetNameSafe(Owner);
	const float Now = NowOverride.IsSet() ? NowOverride.GetValue() : (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f);
	FString Result = FString::Printf(TEXT("%s (Owner: %s):\n"), Label, *OwnerName);

	Result += FString::Printf(TEXT("  Count=%d, Capacity=%d, BaseTime=%.2f\n"),
		MemoryInfo.ActorMemoryInfos.Num(), MemoryInfo.MemoryCapacity, MemoryInfo.BaseMemoryTime);

	for (const auto& Info : MemoryInfo.ActorMemoryInfos)
	{
		const FString ActorName = Info.ActorWeakPtr.IsValid() ? Info.ActorWeakPtr->GetName() : TEXT("Invalid");
		const float RemainingTime = Info.ExpireTime > 0.f ? FMath::Max(0.f, Info.ExpireTime - Now) : FMath::Max(0.f, Info.ValidTime);
		Result += FString::Printf(TEXT("  Actor: %s, NetGUID: %s, Remaining: %.2f\n"),
			*ActorName, *Info.ActorNetGUID.ToString(), RemainingTime);
	}

	return Result;
}

UNeonAIInteractionTargetComponent::UNeonAIInteractionTargetComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
	bRecordAIDetectedInfoDetails = true;
	bRecordAIPerceivedInfoDetails = true;
	bRecordAIIdentifiedInfoDetails = true;

	const UClass* StopedClass = UNeonAIInteractionTargetComponent::StaticClass();
	{
		static FName FuncName = FName(TEXT("K2_CanBeConsideredAsDamageStimulusTarget"));
		bHasCanBeConsideredAsDamageStimulusTargetImplementation = BlueprintNodeHelpers::HasBlueprintFunction(FuncName, *this, *StopedClass);
	}
}

void UNeonAIInteractionTargetComponent::BeginPlay()
{
	Super::BeginPlay();
	RuntimeSkillInfoMap.Empty();
	// 检查配置 DataAsset 是否有效
	if (!ConfigDataAsset)
	{
		NEON_UE_LOG(this, LogNeonAIInteraction, Warning, TEXT("AIInteractionComponent on %s is missing ConfigDataAsset! Skill checks might not work correctly."), *GetOwner()->GetName());
	}
	if (OwnerNeonCharacter)
	{
		if (UHitReactionComponent* HitReactionComponent = OwnerNeonCharacter->GetHitReactionComponent())
		{
			HitReactionComponent->OnDamageEventReceived.AddUniqueDynamic(this, &UNeonAIInteractionTargetComponent::OnOwnerDamageReceived);
		}
	}
}

void UNeonAIInteractionTargetComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	if (OwnerNeonCharacter)
	{
		if (UHitReactionComponent* HitReactionComponent = OwnerNeonCharacter->GetHitReactionComponent())
		{
			HitReactionComponent->OnDamageEventReceived.RemoveDynamic(this, &UNeonAIInteractionTargetComponent::OnOwnerDamageReceived);
		}
	}
	OwnerNeonCharacter = nullptr;
	ClearConfigCache();
}

void UNeonAIInteractionTargetComponent::OnRegister()
{
	Super::OnRegister();
	OwnerNeonCharacter = Cast<ANeonCharacterBase>(GetOwner());
	if (ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetOwner()))
	{
		if (LyraCharacter && LyraCharacter->GetAIInteractionTargetComponent() == nullptr)
		{
			LyraCharacter->SetAIInteractionTargetComponent(this);
		}
	}
}

void UNeonAIInteractionTargetComponent::OnUnregister()
{
	Super::OnUnregister();

	if (ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetOwner()))
	{
		if (LyraCharacter && LyraCharacter->GetAIInteractionTargetComponent() == this)
		{
			LyraCharacter->SetAIInteractionTargetComponent(nullptr);
		}
	}
}

void UNeonAIInteractionTargetComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
                                                      FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (GetNetMode() != NM_Client)
	{
		TickTokenCoolDown(DeltaTime);
	}
	UpdateMemoryInfo(DeltaTime);

	if (GetNetMode() != NM_Client && UE::NeonAI::bEnableInteractionMemoryDump && UE::NeonAI::InteractionMemoryDumpInterval > 0.f)
	{
		const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
		if (NextMemoryDumpTime < 0.0)
		{
			const uint32 OwnerHash = GetTypeHash(GetOwner());
			const float JitterAlpha = static_cast<float>(OwnerHash % 1000) / 1000.0f;
			const float Jitter = UE::NeonAI::InteractionMemoryDumpInterval * JitterAlpha;
			NextMemoryDumpTime = Now + UE::NeonAI::InteractionMemoryDumpInterval + UE::NeonAI::InteractionMemoryDumpOffset + Jitter;
		}

		if (Now >= NextMemoryDumpTime)
		{
			const FString DumpText = DumpMemory();
			if (!DumpText.IsEmpty())
			{
				NEON_UE_LOG(this, LogNeonAIInteraction, Log, TEXT("%s"), *DumpText);
			}
			NextMemoryDumpTime = Now + UE::NeonAI::InteractionMemoryDumpInterval;
		}
	}
	else if (NextMemoryDumpTime >= 0.0)
	{
		NextMemoryDumpTime = -1.0;
	}
}

#pragma region Token

void UNeonAIInteractionTargetComponent::TickTokenCoolDown(const float DeltaTime)
{
	for (auto& [TokenTag, RuntimeSkillInfo] : RuntimeSkillInfoMap)
	{
		if (!RuntimeSkillInfo.TokensCoolDowns.IsEmpty())
		{
			for (int i = RuntimeSkillInfo.TokensCoolDowns.Num() - 1; i >= 0; i--)
			{
				RuntimeSkillInfo.TokensCoolDowns[i] -= DeltaTime;
				if (RuntimeSkillInfo.TokensCoolDowns[i] <= 0)
				{
					RuntimeSkillInfo.CurrentTargetCount--;
					if (!ensureAlways(RuntimeSkillInfo.CurrentTargetCount >= 0))
					{
						RuntimeSkillInfo.CurrentTargetCount = 0;
					}
					
					RuntimeSkillInfo.TokensCoolDowns.RemoveAtSwap(i, EAllowShrinking::No);
					NEON_UE_LOG(this, LogNeonAIInteraction, Log, TEXT("%hs, %s TokenCoolDownEnd, CurrentTargetCount: %d"), __FUNCTION__, *TokenTag.ToString(), RuntimeSkillInfo.CurrentTargetCount);
				}
			}
		}
	}
}

bool UNeonAIInteractionTargetComponent::CanUseToken(const FGameplayTag& TokenTag) const
{
	if (!UE::NeonAI::bEnableInteractionTargetComponent)
	{
		return true;
	}
	
	if (UE::NeonAI::bUseOnlyFirstConfiguredTagInLineage)
	{
		// 只检查第一个配置的Tag
		FNeonAIInteractionTagCachedConfigInfo CheckedTagInfo;
		if (!GetFirstConfiguredTagAlongLineage(TokenTag, CheckedTagInfo))
		{
			// 没有任何父链在配置中，按原有开关决定
			return UE::NeonAI::bEnableInteractionIfTokenTagNotFound;
		}
		
		if (!CheckedTagInfo.bIsValid || CheckedTagInfo.Threshold <= 0)
		{
			NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("CanUseSkill check failed for %s(parent of %s) on %s: invalid threshold."), *CheckedTagInfo.Tag.ToString(), *TokenTag.ToString(), *GetOwner()->GetName());
			return false;
		}

		const auto* CurrentInfoPtr = RuntimeSkillInfoMap.Find(CheckedTagInfo.Tag);
		const int32 CurrentCount = CurrentInfoPtr ? CurrentInfoPtr->CurrentTargetCount : 0;
		if (CurrentCount >= CheckedTagInfo.Threshold)
		{
			NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("CanUseSkill check failed for %s(parent of %s) on %s: Current(%d) >= Threshold(%d)."), *CheckedTagInfo.Tag.ToString(), *TokenTag.ToString(), *GetOwner()->GetName(), CurrentCount, CheckedTagInfo.Threshold);
			return false;
		}

		NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("CanUseSkill check succeeded for %s via %s on %s."), *TokenTag.ToString(), *CheckedTagInfo.Tag.ToString(), *GetOwner()->GetName());
		return true;
	}
	else
	{
		// 检查所有配置的Tag
		TArray<FNeonAIInteractionTagCachedConfigInfo> ConfiguredLineage;
		GetConfiguredTagLineage(TokenTag, ConfiguredLineage);
		if (ConfiguredLineage.Num() == 0)
		{
			// 没有任何父链在配置中，按原有开关决定
			return UE::NeonAI::bEnableInteractionIfTokenTagNotFound;
		}

		for (const FNeonAIInteractionTagCachedConfigInfo& CheckedTagInfo : ConfiguredLineage)
		{
			if (!CheckedTagInfo.bIsValid || CheckedTagInfo.Threshold <= 0)
			{
				NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("CanUseSkill check failed for %s(parent of %s) on %s: invalid threshold."), *CheckedTagInfo.Tag.ToString(), *TokenTag.ToString(), *GetOwner()->GetName());
				return false;
			}

			const auto* CurrentInfoPtr = RuntimeSkillInfoMap.Find(CheckedTagInfo.Tag);
			const int32 CurrentCount = CurrentInfoPtr ? CurrentInfoPtr->CurrentTargetCount : 0;
			if (CurrentCount >= CheckedTagInfo.Threshold)
			{
				NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("CanUseSkill check failed for %s(parent of %s) on %s: Current(%d) >= Threshold(%d)."), *CheckedTagInfo.Tag.ToString(), *TokenTag.ToString(), *GetOwner()->GetName(), CurrentCount, CheckedTagInfo.Threshold);
				return false;
			}
		}

		NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("CanUseSkill check succeeded for %s and all its configured parents on %s."), *TokenTag.ToString(), *GetOwner()->GetName());
		return true;
	}
}

bool UNeonAIInteractionTargetComponent::CanUseTokens(const FGameplayTagContainer& Tags) const
{
	if (!UE::NeonAI::bEnableInteractionTargetComponent)
	{
		return true;
	}
	for (const FGameplayTag& Tag : Tags)
	{
		if (!CanUseToken(Tag))
		{
			return false;
		}
	}
	return true;
}

bool UNeonAIInteractionTargetComponent::CanUseAbility(const ULyraGameplayAbility* Ability) const
{
	if (Ability)
	{
		const FGameplayTagContainer& AbilityTags = Ability->GetAssetTags();
		for (const auto& AbilityTag : AbilityTags)
		{
			if (!CanUseToken(AbilityTag))
			{
				return false;
			}
		}
		return true;
	}
	return false;
}

bool UNeonAIInteractionTargetComponent::NotifyTokenUsed(const FGameplayTag& TokenTag)
{
	if (!UE::NeonAI::bEnableInteractionTargetComponent)
	{
		return false;
	}
	
	if (UE::NeonAI::bUseOnlyFirstConfiguredTagInLineage)
	{
		// 仅占用沿父链找到的第一个在配置中存在的Tag
		FNeonAIInteractionTagCachedConfigInfo UseTagInfo;
		if (!GetFirstConfiguredTagAlongLineage(TokenTag, UseTagInfo))
		{
			return false;
		}
		
		if (!UseTagInfo.bIsValid)
		{
			return false;
		}
		
		FNeonAIInteractionTokenRuntimeData& SkillRuntimeData = RuntimeSkillInfoMap.FindOrAdd(UseTagInfo.Tag);
		ensureAlways(SkillRuntimeData.CurrentTargetCount >= 0);
		
		// 校验：检查增加后是否会超过阈值
		if (SkillRuntimeData.CurrentTargetCount >= UseTagInfo.Threshold)
		{
			NEON_UE_LOG(this, LogNeonAIInteraction, Error, TEXT("NotifyTokenUsed: Attempting to increase token count beyond threshold! Tag: %s, Current: %d, Threshold: %d, Owner: %s"), 
				*UseTagInfo.Tag.ToString(), SkillRuntimeData.CurrentTargetCount, UseTagInfo.Threshold, *GetOwner()->GetName());
			ensureAlways(false);
			return false;
		}
		
		SkillRuntimeData.CurrentTargetCount++;
		NEON_UE_LOG(this, LogNeonAIInteraction, Log, TEXT("token %s used via %s on %s. New count: %d"), *TokenTag.ToString(), *UseTagInfo.Tag.ToString(), *GetOwner()->GetName(), SkillRuntimeData.CurrentTargetCount);
		return true;
	}
	else
	{
		// 占用所有配置的Tag
		TArray<FNeonAIInteractionTagCachedConfigInfo> ConfiguredLineage;
		GetConfiguredTagLineage(TokenTag, ConfiguredLineage);
		if (ConfiguredLineage.Num() == 0)
		{
			return false;
		}

		for (const FNeonAIInteractionTagCachedConfigInfo& UseTagInfo : ConfiguredLineage)
		{
			if (!UseTagInfo.bIsValid)
			{
				return false;
			}
			
			FNeonAIInteractionTokenRuntimeData& SkillRuntimeData = RuntimeSkillInfoMap.FindOrAdd(UseTagInfo.Tag);
			ensureAlways(SkillRuntimeData.CurrentTargetCount >= 0);
			
			// 校验：检查增加后是否会超过阈值
			if (SkillRuntimeData.CurrentTargetCount >= UseTagInfo.Threshold)
			{
				NEON_UE_LOG(this, LogNeonAIInteraction, Error, TEXT("NotifyTokenUsed: Attempting to increase token count beyond threshold! Tag: %s, Current: %d, Threshold: %d, Owner: %s"), 
					*UseTagInfo.Tag.ToString(), SkillRuntimeData.CurrentTargetCount, UseTagInfo.Threshold, *GetOwner()->GetName());
				//ensureAlways(false);
				return false;
			}
			
			SkillRuntimeData.CurrentTargetCount++;
			NEON_UE_LOG(this, LogNeonAIInteraction, Log, TEXT("token %s used via %s on %s. New count: %d"), *TokenTag.ToString(), *UseTagInfo.Tag.ToString(), *GetOwner()->GetName(), SkillRuntimeData.CurrentTargetCount);
		}
		return true;
	}
}

void UNeonAIInteractionTargetComponent::NotifyTokensUsed(const FGameplayTagContainer& TokenTags, FGameplayTagContainer& UsedTags)
{
	for (const FGameplayTag& TokenTag : TokenTags)
	{
		if (NotifyTokenUsed(TokenTag))
		{
			UsedTags.AddTag(TokenTag);
		}
	}
}

void UNeonAIInteractionTargetComponent::NotifyAbilityUsed(const ULyraGameplayAbility* Ability)
{
	if (Ability)
	{
		const FGameplayTagContainer& AbilityTags = Ability->GetAssetTags();
		for (const auto& AbilityTag : AbilityTags)
		{
			NotifyTokenUsed(AbilityTag);
		}
	}
}

bool UNeonAIInteractionTargetComponent::NotifyTokenFinished(const FGameplayTag& TokenTag, bool bIgnoreCooldown)
{
	if (!UE::NeonAI::bEnableInteractionTargetComponent)
	{
		return false;
	}
	
	if (UE::NeonAI::bUseOnlyFirstConfiguredTagInLineage)
	{
		// 仅释放沿父链找到的第一个在配置中存在的Tag
		FNeonAIInteractionTagCachedConfigInfo FinishTagInfo;
		if (!GetFirstConfiguredTagAlongLineage(TokenTag, FinishTagInfo))
		{
			return false;
		}
		
		if (!FinishTagInfo.bIsValid)
		{
			return false;
		}
		
		if (auto* SkillRuntimeDataInfoPtr = RuntimeSkillInfoMap.Find(FinishTagInfo.Tag))
		{
			// 校验：检查减少前是否已经为0或负数
			if (SkillRuntimeDataInfoPtr->CurrentTargetCount <= 0)
			{
				NEON_UE_LOG(this, LogNeonAIInteraction, Error, TEXT("NotifyTokenFinished: Attempting to decrease token count below zero! Tag: %s, Current: %d, Owner: %s"), 
					*FinishTagInfo.Tag.ToString(), SkillRuntimeDataInfoPtr->CurrentTargetCount, *GetOwner()->GetName());
				ensureAlways(false);
				return false;
			}
			
			if (bIgnoreCooldown || FinishTagInfo.CoolDown <= 0.f)
			{
				SkillRuntimeDataInfoPtr->CurrentTargetCount--;
			}
			else
			{
				SkillRuntimeDataInfoPtr->TokensCoolDowns.Add(FinishTagInfo.CoolDown);
			}

			NEON_UE_LOG(this, LogNeonAIInteraction, Log, TEXT("Skill %s finished via %s on %s. New count: %d"), *TokenTag.ToString(), *FinishTagInfo.Tag.ToString(), *GetOwner()->GetName(), SkillRuntimeDataInfoPtr->CurrentTargetCount);

			ensureAlways(SkillRuntimeDataInfoPtr->CurrentTargetCount >= 0);
			if (SkillRuntimeDataInfoPtr->CurrentTargetCount <= 0)
			{
				RuntimeSkillInfoMap.Remove(FinishTagInfo.Tag);
				NEON_UE_LOG(this, LogNeonAIInteraction, Log, TEXT("Skill tag %s removed from active counts on %s as count reached zero."), *FinishTagInfo.Tag.ToString(), *GetOwner()->GetName());
			}
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAIInteraction, Warning, TEXT("NotifySkillFinished called for tag %s(via %s) on %s, but the tag was not found in ActiveSkillCounts!"), *TokenTag.ToString(), *FinishTagInfo.Tag.ToString(), *GetOwner()->GetName());
		}
		return true;
	}
	else
	{
		// 释放所有配置的Tag（逆序保证先子后父的可读日志）
		TArray<FNeonAIInteractionTagCachedConfigInfo> ConfiguredLineage;
		GetConfiguredTagLineage(TokenTag, ConfiguredLineage);
		if (ConfiguredLineage.Num() == 0)
		{
			return false;
		}

		for (int32 Index = ConfiguredLineage.Num() - 1; Index >= 0; --Index)
		{
			const FNeonAIInteractionTagCachedConfigInfo& FinishTagInfo = ConfiguredLineage[Index];
			if (!FinishTagInfo.bIsValid)
			{
				continue;
			}
			
			if (auto* SkillRuntimeDataInfoPtr = RuntimeSkillInfoMap.Find(FinishTagInfo.Tag))
			{
				// 校验：检查减少前是否已经为0或负数
				if (SkillRuntimeDataInfoPtr->CurrentTargetCount <= 0)
				{
					NEON_UE_LOG(this, LogNeonAIInteraction, Error, TEXT("NotifyTokenFinished: Attempting to decrease token count below zero! Tag: %s, Current: %d, Owner: %s"), 
						*FinishTagInfo.Tag.ToString(), SkillRuntimeDataInfoPtr->CurrentTargetCount, *GetOwner()->GetName());
					ensureAlways(false);
					continue; // 跳过这个Tag的处理，继续处理其他Tag
				}
				
				if (bIgnoreCooldown || FinishTagInfo.CoolDown <= 0.f)
				{
					SkillRuntimeDataInfoPtr->CurrentTargetCount--;
				}
				else
				{
					SkillRuntimeDataInfoPtr->TokensCoolDowns.Add(FinishTagInfo.CoolDown);
				}

				NEON_UE_LOG(this, LogNeonAIInteraction, Log, TEXT("Skill %s finished via %s on %s. New count: %d"), *TokenTag.ToString(), *FinishTagInfo.Tag.ToString(), *GetOwner()->GetName(), SkillRuntimeDataInfoPtr->CurrentTargetCount);

				ensureAlways(SkillRuntimeDataInfoPtr->CurrentTargetCount >= 0);
				if (SkillRuntimeDataInfoPtr->CurrentTargetCount <= 0)
				{
					RuntimeSkillInfoMap.Remove(FinishTagInfo.Tag);
					NEON_UE_LOG(this, LogNeonAIInteraction, Log, TEXT("Skill tag %s removed from active counts on %s as count reached zero."), *FinishTagInfo.Tag.ToString(), *GetOwner()->GetName());
				}
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIInteraction, Warning, TEXT("NotifySkillFinished called for tag %s(via %s) on %s, but the tag was not found in ActiveSkillCounts!"), *TokenTag.ToString(), *FinishTagInfo.Tag.ToString(), *GetOwner()->GetName());
			}
		}
		return true;
	}
}

void UNeonAIInteractionTargetComponent::NotifyTokensFinished(const FGameplayTagContainer& TokenTags)
{
	for (const FGameplayTag& TokenTag : TokenTags)
	{
		NotifyTokenFinished(TokenTag, false);
	}
}

void UNeonAIInteractionTargetComponent::NotifyAbilityFinished(const ULyraGameplayAbility* Ability, bool bIgnoreCooldown)
{
	if (Ability)
	{
		const FGameplayTagContainer& AbilityTags = Ability->GetAssetTags();
		for (const auto& AbilityTag : AbilityTags)
		{
			NotifyTokenFinished(AbilityTag, bIgnoreCooldown);
		}
	}
}

FString UNeonAIInteractionTargetComponent::DisplayTokenDebugInfo()
{
	FString DebugInfo = TEXT("TokenDebugInfo:\n");
	for (const auto& [TokenTag, SkillRuntimeData] : RuntimeSkillInfoMap)
	{
		int32 TokenTotalNum = 0;
		GetTokenThreshold(TokenTag, TokenTotalNum);
		DebugInfo += FString::Printf(TEXT("%s: CurrentUseNum: %d, TotalNum: %d\n"), *TokenTag.ToString(), SkillRuntimeData.CurrentTargetCount, TokenTotalNum);
		FString CoolDowns;
		for (const float CoolDown : SkillRuntimeData.TokensCoolDowns)
		{
			CoolDowns += FString::Printf(TEXT("%.2f, "), CoolDown);
		}
		DebugInfo += FString::Printf(TEXT("CoolDowns: %s\n"), *CoolDowns);
	}
	return DebugInfo;
}

bool UNeonAIInteractionTargetComponent::GetTokenThreshold(const FGameplayTag& TokenTag, int32& OutThreshold) const
{
	if (!ConfigDataAsset)
	{
		// 如果没有配置，可以选择默认拒绝或允许，这里选择拒绝
		// NEON_UE_LOG(this, LogNeonAIInteraction, Warning, TEXT("Attempted to get skill threshold for tag %s, but ConfigDataAsset is missing on %s."), *TokenTag.ToString(), *GetOwner()->GetName());
		OutThreshold = 0;
		return false;
	}

	EGameDifficultyLevel DifficultyLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());
	if (const auto* SkillConfigDta = ConfigDataAsset->GetTokenConfigData(DifficultyLevel, TokenTag))
	{
		OutThreshold = SkillConfigDta->MaxConcurrentTargets;
		// 确保阈值至少为1，或者根据你的设计决定（0表示不允许？）
		if (OutThreshold < 0) OutThreshold = 0; // 防止负数阈值
		return true;
	}
	else
	{
		// 如果 DataAsset 中没有配置这个 Tag，可以选择默认值或拒绝
		// 这里选择拒绝，表示未配置的技能默认不允许通过此检查
		// NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("Skill tag %s not found in ConfigDataAsset %s. Assuming threshold check fails."), *TokenTag.ToString(), *ConfigDataAsset->GetName());
		return false;
	}
}

const FNeonAIInteractionTokenConfigData* UNeonAIInteractionTargetComponent::TryGetConfigForTag(const FGameplayTag& TokenTag) const
{
	if (!ConfigDataAsset || !TokenTag.IsValid())
	{
		return nullptr;
	}
	EGameDifficultyLevel DifficultyLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());
	return ConfigDataAsset->GetTokenConfigData(DifficultyLevel, TokenTag);
}

void UNeonAIInteractionTargetComponent::GetConfiguredTagLineage(const FGameplayTag& TokenTag, TArray<FNeonAIInteractionTagCachedConfigInfo>& OutConfiguredTagInfos) const
{
	OutConfiguredTagInfos.Reset();
	if (!TokenTag.IsValid())
	{
		return;
	}

	// 先检查缓存
	if (CachedTagLineageMap.Contains(TokenTag))
	{
		OutConfiguredTagInfos = CachedTagLineageMap[TokenTag].CachedConfigInfos;
		return;
	}

	TArray<FGameplayTag> FullLineage;
	UGameplayTagsManager::Get().ExtractParentTags(TokenTag, FullLineage);
	Algo::Reverse(FullLineage);
	FullLineage.Add(TokenTag);

	for (const FGameplayTag& Candidate : FullLineage)
	{
		FNeonAIInteractionTagCachedConfigInfo ConfigInfo;
		if (CachedTagConfigMap.Contains(Candidate))
		{
			ConfigInfo = CachedTagConfigMap[Candidate];
		}
		else
		{
			// 查询配置并缓存
			if (ConfigDataAsset)
			{
				EGameDifficultyLevel DifficultyLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());
				ConfigInfo = ConfigDataAsset->GetTagConfigInfo(DifficultyLevel, Candidate);
			}
			CachedTagConfigMap.Add(Candidate, ConfigInfo);
		}

		if (ConfigInfo.bIsValid)
		{
			OutConfiguredTagInfos.Add(ConfigInfo);
		}
	}

	FNeonAIInteractionTagCachedConfigInfoArray TagCachedConfigInfos;
	TagCachedConfigInfos.CachedConfigInfos = OutConfiguredTagInfos;
	// 缓存结果
	CachedTagLineageMap.Add(TokenTag, TagCachedConfigInfos);
}

bool UNeonAIInteractionTargetComponent::GetFirstConfiguredTagAlongLineage(const FGameplayTag& TokenTag, FNeonAIInteractionTagCachedConfigInfo& OutFirstConfiguredTagInfo) const
{
	OutFirstConfiguredTagInfo = FNeonAIInteractionTagCachedConfigInfo();
	if (!TokenTag.IsValid())
	{
		return false;
	}

	TArray<FGameplayTag> FullLineage;
	UGameplayTagsManager::Get().ExtractParentTags(TokenTag, FullLineage);
	Algo::Reverse(FullLineage);
	FullLineage.Add(TokenTag);

	for (const FGameplayTag& Candidate : FullLineage)
	{
		FNeonAIInteractionTagCachedConfigInfo ConfigInfo;
		if (CachedTagConfigMap.Contains(Candidate))
		{
			ConfigInfo = CachedTagConfigMap[Candidate];
		}
		else
		{
			// 查询配置并缓存
			if (ConfigDataAsset)
			{
				EGameDifficultyLevel DifficultyLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());
				ConfigInfo = ConfigDataAsset->GetTagConfigInfo(DifficultyLevel, Candidate);
			}
			CachedTagConfigMap.Add(Candidate, ConfigInfo);
		}

		if (ConfigInfo.bIsValid)
		{
			OutFirstConfiguredTagInfo = ConfigInfo;
			return true;
		}
	}
	return false;
}

void UNeonAIInteractionTargetComponent::ClearConfigCache() const
{
	CachedTagLineageMap.Empty();
	CachedTagConfigMap.Empty();
}

void UNeonAIInteractionTargetComponent::ClearRuntimeCache(bool bBroadcastStateChange)
{
	RuntimeSkillInfoMap.Empty();
	NextMemoryDumpTime = -1.0;

	BeDamagedMemoryInfo.ActorMemoryInfos.Reset();
	CauseDamageMemoryInfo.ActorMemoryInfos.Reset();

	CachedAIPerceptionData.DetectedInfo.Count = 0;
	CachedAIPerceptionData.DetectedInfo.AIHatredInfoMap.Empty();
	CachedAIPerceptionData.PerceivedInfo.Count = 0;
	CachedAIPerceptionData.PerceivedInfo.AIHatredInfoMap.Empty();
	CachedAIPerceptionData.IdentifiedInfo.Count = 0;
	CachedAIPerceptionData.IdentifiedInfo.AIHatredInfoMap.Empty();

	HatredInfoMap.Empty();

	const bool bIsAuthority = GetOwnerRole() == ROLE_Authority;

	if (HatredCount != 0)
	{
		HatredCount = 0;
		if (bIsAuthority)
		{
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, HatredCount, this);
		}
		if (bBroadcastStateChange && OnHatredCountChanged.IsBound())
		{
			OnHatredCountChanged.Broadcast(GetOwner(), HatredCount);
		}
	}

	if (bDetectedState)
	{
		bDetectedState = false;
		if (bIsAuthority)
		{
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bDetectedState, this);
		}
		if (bBroadcastStateChange && OnPerceptionStateChanged.IsBound())
		{
			OnPerceptionStateChanged.Broadcast(GetOwner(), ENeonAIEnemyDetectionMode::Detected, bDetectedState);
		}
	}

	if (bPerceivedState)
	{
		bPerceivedState = false;
		if (bIsAuthority)
		{
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bPerceivedState, this);
		}
		if (bBroadcastStateChange && OnPerceptionStateChanged.IsBound())
		{
			OnPerceptionStateChanged.Broadcast(GetOwner(), ENeonAIEnemyDetectionMode::Perceived, bPerceivedState);
		}
	}

	if (bIdentifiedState)
	{
		bIdentifiedState = false;
		if (bIsAuthority)
		{
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIdentifiedState, this);
		}
		if (bBroadcastStateChange && OnPerceptionStateChanged.IsBound())
		{
			OnPerceptionStateChanged.Broadcast(GetOwner(), ENeonAIEnemyDetectionMode::Recognized, bIdentifiedState);
		}
	}

	EnterCombatStateTimeStamp = -1.f;
}

#pragma endregion

#pragma region Stimulus

bool UNeonAIInteractionTargetComponent::CanBeConsideredAsDamageStimulusTarget(const FNeonAIDamageStimulusContext& Context) const
{
	if (!ensure(Context.Instigator == GetOwner()))
	{
		NEON_UE_LOG(this, LogNeonAIInteraction, Error, TEXT("Instigator %s is not the owner of the component %s"), *GetNameSafe(Context.Instigator.Get()), *GetNameSafe(GetOwner()));
		return false;
	}

	if (bHasCanBeConsideredAsDamageStimulusTargetImplementation)
	{
		if (!K2_CanBeConsideredAsDamageStimulusTarget(Context))
		{
			return false;
		}
	}

	AActor* Instigator = GetOwner();
	AActor* Target = Context.StimulatedAvatar.Get();

	if (!Instigator || !Target) return false;

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Instigator);
	if (!LyraCharacter) return true; // 非 Lyra 角色默认允许

	ULyraAbilitySystemComponent* LyraASC = LyraCharacter->GetLyraAbilitySystemComponent();
	if (!LyraASC) return true; // 没有 ASC 也默认允许

	const bool bIsPlayer = UNeonBlueprintFunctionLibrary::IsPlayer(Instigator);
	const bool bIsMonster = UNeonBlueprintFunctionLibrary::IsMonster(Target);

	if (!bIsPlayer || !bIsMonster) return true; // 非玩家对非怪物默认允许

	const UNeonGameplayGlobalGameSetting* GlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (!GlobalGameSetting) return true; // 没有全局游戏设置也默认允许

#pragma region 消音技能检测
	// 检查玩家是否激活消音技能
	if (!LyraASC->HasMatchingGameplayTag(GlobalGameSetting->StatusTag_Active_GhostTrigger)) return true; // 玩家没有激活消音技能也默认允许
	
	// 计算玩家与怪物的距离
	float Distance = FVector::Dist(Instigator->GetActorLocation(), Target->GetActorLocation());
	float AlertSuppressionDistance, ThreatImmunityDistance;
	UNeonAbilitySystemBlueprintLibrary::GetGhostTriggerConfig(LyraASC, AlertSuppressionDistance,
															  ThreatImmunityDistance);
	if (Distance > ThreatImmunityDistance)
	{
		return false; // 距离大于威胁免疫距离，不允许
	}
	else if (Distance > AlertSuppressionDistance)
	{
		// 先不处理
	}
#pragma endregion
	
	return true;
}

#pragma endregion

#pragma region Perception

void UNeonAIInteractionTargetComponent::NotifyPerceptionDetected(AActor* Source, bool bDetected, const FGameplayTag& HatredTag)
{
	if (IsValid(Source) && GetNetMode() != NM_Client && HatredTag.IsValid())
	{
		ensureMsgf(CachedAIPerceptionData.DetectedInfo.Count >= 0, TEXT("DetectedInfo.Count should be >= 0"));
		
		const bool bShouldBroadcast = bDetected ? CachedAIPerceptionData.DetectedInfo.Count == 0 : CachedAIPerceptionData.DetectedInfo.Count == 1;
		if (bRecordAIDetectedInfoDetails)
		{
			auto& PerceptionData = CachedAIPerceptionData.DetectedInfo.AIHatredInfoMap.FindOrAdd(Source);
			const bool bPerceptionDataHasHatredTag = PerceptionData.HasTagExact(HatredTag);
			if (bDetected != bPerceptionDataHasHatredTag)
			{
				if (bDetected)
				{
					PerceptionData.AddTag(HatredTag);
				}
				else
				{
					PerceptionData.RemoveTag(HatredTag);
				}
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIInteraction, Error, TEXT("NotifyPerceptionDetected HatredTag Match Failed %s, bDetected: %d, bPerceptionDataHasHatredTag: %d, HatredTag: %s"), *GetNameSafe(Source), bDetected, bPerceptionDataHasHatredTag, *HatredTag.ToString());
				return;
			}
		}
		
		CachedAIPerceptionData.DetectedInfo.Count += bDetected ? 1 : -1;
		if (bShouldBroadcast)
		{
			OnPerceptionStateChanged.Broadcast(GetOwner(), ENeonAIEnemyDetectionMode::Detected, bDetected);
			bDetectedState = bDetected;
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bDetectedState, this);
			// OnCombatStateChanged(false);
			// 感知信息全部消失
			if (!bDetected)
			{
				CachedAIPerceptionData.DetectedInfo.AIHatredInfoMap.Remove(Source);
			}
		}
		NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("%hs, %s, source: %s, bDetected: %d, %s, count: %d"), __FUNCTION__, *GetNameSafe(GetOwner()), *GetNameSafe(Source), bDetected, *HatredTag.ToString(), CachedAIPerceptionData.DetectedInfo.Count);
	}
}

void UNeonAIInteractionTargetComponent::NotifyPerceptionPerceived(AActor* Source, bool bPerceived, const FGameplayTag& HatredTag)
{
	if (IsValid(Source) && GetNetMode() != NM_Client && HatredTag.IsValid())
	{
		ensureMsgf(CachedAIPerceptionData.PerceivedInfo.Count >= 0, TEXT("PerceivedInfo.Count should be >= 0"));
		
		const bool bShouldBroadcast = bPerceived ? CachedAIPerceptionData.PerceivedInfo.Count == 0 : CachedAIPerceptionData.PerceivedInfo.Count == 1;
		if (bRecordAIPerceivedInfoDetails)
		{
			auto& PerceptionData = CachedAIPerceptionData.PerceivedInfo.AIHatredInfoMap.FindOrAdd(Source);
			const bool bPerceptionDataHasHatredTag = PerceptionData.HasTagExact(HatredTag);
			if (bPerceived != bPerceptionDataHasHatredTag)
			{
				if (bPerceived)
				{
					PerceptionData.AddTag(HatredTag);
				}
				else
				{
					PerceptionData.RemoveTag(HatredTag);
				}
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIInteraction, Error, TEXT("NotifyPerceptionPerceived HatredTag Match Failed %s, bPerceived: %d, bPerceptionDataHasHatredTag: %d, HatredTag: %s"), *GetNameSafe(Source), bPerceived, bPerceptionDataHasHatredTag, *HatredTag.ToString());
				return;
			}
		}
		
		CachedAIPerceptionData.PerceivedInfo.Count += bPerceived ? 1 : -1;
		if (bShouldBroadcast)
		{
			OnPerceptionStateChanged.Broadcast(GetOwner(), ENeonAIEnemyDetectionMode::Perceived, bPerceived);
			bPerceivedState = bPerceived;
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bPerceivedState, this);
			// OnCombatStateChanged(false);
			// 感知信息全部消失
			if (!bPerceived)
			{
				CachedAIPerceptionData.PerceivedInfo.AIHatredInfoMap.Remove(Source);
			}
		}
		NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("%hs, %s, source: %s, bPerceived: %d, %s, count: %d"), __FUNCTION__, *GetNameSafe(GetOwner()), *GetNameSafe(Source), bPerceived, *HatredTag.ToString(), CachedAIPerceptionData.PerceivedInfo.Count);
	}
}

void UNeonAIInteractionTargetComponent::NotifyPerceptionIdentified(AActor* Source, bool bIdentified, const FGameplayTag& HatredTag)
{
	if (IsValid(Source) && GetNetMode() != NM_Client && HatredTag.IsValid())
	{
		ensureMsgf(CachedAIPerceptionData.IdentifiedInfo.Count >= 0, TEXT("IdentifiedInfo.Count should be >= 0"));
		
		const bool bShouldBroadcast = bIdentified ? CachedAIPerceptionData.IdentifiedInfo.Count == 0 : CachedAIPerceptionData.IdentifiedInfo.Count == 1;
		if (bRecordAIIdentifiedInfoDetails)
		{
			auto& PerceptionData = CachedAIPerceptionData.IdentifiedInfo.AIHatredInfoMap.FindOrAdd(Source);
			const bool bPerceptionDataHasHatredTag = PerceptionData.HasTagExact(HatredTag);
			if (bIdentified != bPerceptionDataHasHatredTag)
			{
				if (bIdentified)
				{
					PerceptionData.AddTag(HatredTag);
				}
				else
				{
					PerceptionData.RemoveTag(HatredTag);
				}
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIInteraction, Error, TEXT("NotifyPerceptionIdentified HatredTag Match Failed %s, bIdentified: %d, bPerceptionDataHasHatredTag: %d, HatredTag: %s"), *GetNameSafe(Source), bIdentified, bPerceptionDataHasHatredTag, *HatredTag.ToString());
				return;
			}
		}
		
		CachedAIPerceptionData.IdentifiedInfo.Count += bIdentified ? 1 : -1;
		if (bShouldBroadcast)
		{
			OnPerceptionStateChanged.Broadcast(GetOwner(), ENeonAIEnemyDetectionMode::Recognized, bIdentified);
			bIdentifiedState = bIdentified;
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIdentifiedState, this);
			
			if (bIdentified)
			{
				EnterCombatStateTimeStamp = GetWorld()->GetTimeSeconds();
				// OnCombatStateChanged(true);
			}
			else
			{
				// OnCombatStateChanged(false);
				EnterCombatStateTimeStamp = -1.f;
			}
			// 感知信息全部消失
			if (!bIdentified)
			{
				CachedAIPerceptionData.IdentifiedInfo.AIHatredInfoMap.Remove(Source);
			}
		}
		NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("%hs, %s, source: %s, bIdentified: %d, %s, count: %d"), __FUNCTION__, *GetNameSafe(GetOwner()), *GetNameSafe(Source), bIdentified, *HatredTag.ToString(), CachedAIPerceptionData.IdentifiedInfo.Count);
	}
}

void UNeonAIInteractionTargetComponent::NotifyPerceptionFinished(AActor* Source)
{
	if (IsValid(Source) && GetNetMode() != NM_Client)
	{
		if (CachedAIPerceptionData.DetectedInfo.AIHatredInfoMap.Contains(Source))
		{
			CachedAIPerceptionData.DetectedInfo.Count -= CachedAIPerceptionData.DetectedInfo.AIHatredInfoMap[Source].Num();
			CachedAIPerceptionData.DetectedInfo.AIHatredInfoMap.Remove(Source);
			NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("%s, new detected count: %d"), *GetNameSafe(GetOwner()), CachedAIPerceptionData.DetectedInfo.Count);
		}

		if (CachedAIPerceptionData.PerceivedInfo.AIHatredInfoMap.Contains(Source))
		{
			CachedAIPerceptionData.PerceivedInfo.Count -= CachedAIPerceptionData.PerceivedInfo.AIHatredInfoMap[Source].Num();
			CachedAIPerceptionData.PerceivedInfo.AIHatredInfoMap.Remove(Source);
			NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("%s, new perceived count: %d"), *GetNameSafe(GetOwner()), CachedAIPerceptionData.PerceivedInfo.Count);
		}

		if (CachedAIPerceptionData.IdentifiedInfo.AIHatredInfoMap.Contains(Source))
		{
			CachedAIPerceptionData.IdentifiedInfo.Count -= CachedAIPerceptionData.IdentifiedInfo.AIHatredInfoMap[Source].Num();
			CachedAIPerceptionData.IdentifiedInfo.AIHatredInfoMap.Remove(Source);
			NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("%s, new identified count: %d"), *GetNameSafe(GetOwner()), CachedAIPerceptionData.IdentifiedInfo.Count);
		}
	}
}

void UNeonAIInteractionTargetComponent::NotifyAIRefreshCachedPerceptionInfo(const TSet<FAISenseID>& SenseIDs) const
{
	if (!SenseIDs.IsEmpty() && GetNetMode() != NM_Client)
	{
		//TArray<TObjectKey<AActor>> InValidKeys;
		for (auto It = CachedAIPerceptionData.DetectedInfo.AIHatredInfoMap.CreateConstIterator(); It; ++It)
		{
			AActor* Source = CastChecked<AActor>(It.Key().ResolveObjectPtr(), ECastCheckedType::NullAllowed);
			if (IsValid(Source))
			{
				if (auto* PerceptionComponent = UE::NeonAI::GetPerceptionComponent(Source))
				{
					PerceptionComponent->OnCachedPerceptionBeAffected(Cast<AActor>(GetOwner()), SenseIDs);
				}
				else
				{
					if (ANeonAIController* NeonAIController = UE::NeonAI::GetNeonAIController(Source))
					{
						ensureMsgf(false, TEXT("PerceptionComponent is invalid for %s"), *Source->GetName());
					}
					else
					{
						NEON_UE_LOG(this, LogNeonAIInteraction, Display, TEXT("Maybe Controller being destroyed, PerceptionComponent is invalid for %s"), *Source->GetName());
					}
				}
			}
			else
			{
				//InValidKeys.Add(It.Key());
			}
		}
		// for (const auto& InValidKey : InValidKeys)
		// {
		// 	CachedAIPerceptionData.(InValidKey);
		// }
	}
}

int32 UNeonAIInteractionTargetComponent::GetBeIdentifiedTargetCount() const
{
	return CachedAIPerceptionData.IdentifiedInfo.Count;
}

TArray<AActor*> UNeonAIInteractionTargetComponent::GetBeIdentifiedTargets() const
{
	TArray<AActor*> OutTargets;
	for (const auto& [ActorKey, Tags] : CachedAIPerceptionData.IdentifiedInfo.AIHatredInfoMap)
	{
		if (AActor* Actor = ActorKey.ResolveObjectPtr())
		{
			OutTargets.Add(Actor);
		}
	}
	return OutTargets;
}

bool UNeonAIInteractionTargetComponent::WasIdentifiedInPastPeriod(const float Period) const
{
	if (EnterCombatStateTimeStamp < 0.f || !GetWorld()) return false;
	return GetWorld()->GetTimeSeconds() - EnterCombatStateTimeStamp >= Period;
}

void UNeonAIInteractionTargetComponent::NotifyHatred(AActor* Source, bool bHatred)
{
	if (IsValid(Source) && GetOwnerRole() == ROLE_Authority)
	{
		bool bAlreadyStored = HatredInfoMap.Contains(Source);
		if (bAlreadyStored == bHatred)
		{
			NEON_UE_LOG(this, LogNeonAIInteraction, Error, TEXT("%s, HatredInfoMap stored info mismatch new in info, source: %s, bHatred: %d"), *GetNameSafe(GetOwner()), *GetNameSafe(Source), bHatred);
			return;
		}

		if (bHatred)
		{
			HatredInfoMap.FindOrAdd(Source).ActorWeakPtr = Source;
		}
		else
		{
			HatredInfoMap.Remove(Source);
		}
		HatredCount = HatredInfoMap.Num();
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, HatredCount, this);
		NEON_UE_LOG(this, LogNeonAIInteraction, Log, TEXT("%s, source: %s, bHatred: %d, HatredCount: %u"), *GetNameSafe(GetOwner()), *GetNameSafe(Source), bHatred, HatredCount);
		
		if (OnHatredCountChanged.IsBound())
		{
			OnHatredCountChanged.Broadcast(GetOwner(), HatredCount);
		}
	}
}

#pragma endregion

#pragma region [Memory]

void UNeonAIInteractionTargetComponent::AddBeDamagedMemoryInfo(AActor* DamagedActor, const FRepDamageInfo& DamageInfo)
{
	AActor* InstigatorActor = DamageInfo.GetDamageInstigator();
	if (!IsValid(InstigatorActor))
	{
		return;
	}

	const float MemoryTime = BeDamagedMemoryInfo.BaseMemoryTime;
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	AddOrRefreshMemoryInfo(BeDamagedMemoryInfo.ActorMemoryInfos, BeDamagedMemoryInfo.MemoryCapacity, InstigatorActor, Now, MemoryTime);
}

void UNeonAIInteractionTargetComponent::AddCauseDamageMemoryInfo(AActor* BeDamagedActor,
	const FRepDamageInfo& DamageInfo)
{
	if (!IsValid(BeDamagedActor))
	{
		return;
	}

	const float MemoryTime = CauseDamageMemoryInfo.BaseMemoryTime;
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	AddOrRefreshMemoryInfo(CauseDamageMemoryInfo.ActorMemoryInfos, CauseDamageMemoryInfo.MemoryCapacity, BeDamagedActor, Now, MemoryTime);
}

FString UNeonAIInteractionTargetComponent::DisplayBeDamagedMemoryInfo() const
{
	return DumpMemorySection(TEXT("BeDamaged Memory Info"), BeDamagedMemoryInfo);
}

FString UNeonAIInteractionTargetComponent::DisplayCauseDamageMemoryInfo() const
{
	return DumpMemorySection(TEXT("CauseDamage Memory Info"), CauseDamageMemoryInfo);
}

FString UNeonAIInteractionTargetComponent::DumpMemory() const
{
	if (BeDamagedMemoryInfo.ActorMemoryInfos.IsEmpty() && CauseDamageMemoryInfo.ActorMemoryInfos.IsEmpty())
	{
		return FString();
	}

	const AActor* Owner = GetOwner();
	const FString OwnerName = GetNameSafe(Owner);
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const FString OwnerLocation = Owner ? Owner->GetActorLocation().ToCompactString() : TEXT("Invalid");
	FString Result = FString::Printf(TEXT("AIInteractionMemory[Owner: %s] Time: %.2f Location: %s\n"), *OwnerName, Now, *OwnerLocation);

	Result += DumpMemorySection(TEXT("BeDamaged"), BeDamagedMemoryInfo, Now);
	Result += DumpMemorySection(TEXT("CauseDamage"), CauseDamageMemoryInfo, Now);

	return Result;
}

void UNeonAIInteractionTargetComponent::UpdateMemoryInfo(const float DeltaTime)
{
	if (GetNetMode() == NM_Client)
	{
		return;
	}

	if (BeDamagedMemoryInfo.ActorMemoryInfos.IsEmpty() && CauseDamageMemoryInfo.ActorMemoryInfos.IsEmpty())
	{
		return;
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	PruneAndRefreshMemoryInfos(BeDamagedMemoryInfo.ActorMemoryInfos, Now);
	PruneAndRefreshMemoryInfos(CauseDamageMemoryInfo.ActorMemoryInfos, Now);
}

void UNeonAIInteractionTargetComponent::OnOwnerDamageReceived(const FRepDamageInfo& DamageInfo)
{
	AddBeDamagedMemoryInfo(DamageInfo.GetDamageCauser(), DamageInfo);
}

#pragma endregion


void UNeonAIInteractionTargetComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	constexpr bool bUsePushModel = true;
	FDoRepLifetimeParams ReplicatedParams{COND_OwnerOnly, REPNOTIFY_OnChanged, bUsePushModel};
	DOREPLIFETIME_WITH_PARAMS_FAST(UNeonAIInteractionTargetComponent, bDetectedState, ReplicatedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(UNeonAIInteractionTargetComponent, bPerceivedState, ReplicatedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(UNeonAIInteractionTargetComponent, bIdentifiedState, ReplicatedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(UNeonAIInteractionTargetComponent, HatredCount, ReplicatedParams);
}

void UNeonAIInteractionTargetComponent::OnRep_DetectedState(bool LastState)
{
	if (OnPerceptionStateChanged.IsBound())
	{
		OnPerceptionStateChanged.Broadcast(GetOwner(), ENeonAIEnemyDetectionMode::Detected, bDetectedState);
	}
}

void UNeonAIInteractionTargetComponent::OnRep_PerceivedState(bool LastState)
{
	if (OnPerceptionStateChanged.IsBound())
	{
		OnPerceptionStateChanged.Broadcast(GetOwner(), ENeonAIEnemyDetectionMode::Perceived, bPerceivedState);
	}
}

void UNeonAIInteractionTargetComponent::OnRep_IdentifiedState(bool LastState)
{
	if (OnPerceptionStateChanged.IsBound())
	{
		OnPerceptionStateChanged.Broadcast(GetOwner(), ENeonAIEnemyDetectionMode::Recognized, bIdentifiedState);
	}
}

void UNeonAIInteractionTargetComponent::OnRep_HatredCount(uint32 LastHatredCount)
{
	NEON_UE_LOG(this, LogNeonAIInteraction, Verbose, TEXT("%s, hatred count change, old: %u, new: %u"), *GetNameSafe(GetOwner()), LastHatredCount, HatredCount);
	if (OnHatredCountChanged.IsBound())
	{
		OnHatredCountChanged.Broadcast(GetOwner(), HatredCount);
	}
}

#pragma region CharacterCompHookInterface

void UNeonAIInteractionTargetComponent::OnCharacterDeathStart()
{
	
}

void UNeonAIInteractionTargetComponent::OnCharacterDeathFinished()
{
	ClearRuntimeCache(true);
}

void UNeonAIInteractionTargetComponent::OnCharacterRespawn()
{
	ClearRuntimeCache(true);
}


#pragma endregion
