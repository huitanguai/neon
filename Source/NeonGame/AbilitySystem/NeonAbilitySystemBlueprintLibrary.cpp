// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "DataRegistrySubsystem.h"
#include "EnhancedInputSubsystems.h"
#include "LyraAbilitySystemComponent.h"
#include "LyraGameplayTags.h"
#include "Abilities/Hero/Hero1003/NeonGameplayAbility_Replaceable_GhostTrigger.h"
#include "Abilities/Hero/Hero1003/NeonGameplayAbility_Shin_TacticalAbility.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_WaitDelayWithParam.h"
#include "Character/LyraCharacter.h"
#include "Engine/LocalPlayer.h"
#include "AbilitySystem/Abilities/Ultimate/NeonBeaconData.h"
#include "Interaction/LyraInteractionDurationMessage.h"
#include "Kismet/GameplayStatics.h"
#include "Player/LyraPlayerController.h"
#include "TargetData/GameplayAbilityTargetData_Preplace.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Physics/LyraCollisionChannels.h"
#include "Player/LyraPlayerState.h"
#include "TargetData/NeonGameplayAbilityTargetData_InstancedStruct.h"


FRotator UNeonAbilitySystemBlueprintLibrary::GetPreplaceDataFormTargetData(const FGameplayAbilityTargetDataHandle& TargetData,int32 Index,FHitResult& HitResult)
{
	if (TargetData.Data.IsValidIndex(Index))
	{
		FGameplayAbilityTargetData_Preplace* Data = static_cast<FGameplayAbilityTargetData_Preplace*>(TargetData.Data[Index].Get());
		if (Data)
		{
			const FHitResult* HitResultPtr = Data->GetHitResult();
			if (HitResultPtr)
			{
				HitResult = *HitResultPtr;
				return Data->Rotation;
			}
		}
	}
	return FRotator();
}

FGameplayAbilityTargetDataHandle UNeonAbilitySystemBlueprintLibrary::MakeInstancedStructFormTargetData(const FInstancedStruct& InstancedStruct)
{
	return FNeonGameplayAbilityTargetData_InstancedStruct::MakeTargetDataHandle(InstancedStruct);
}

FInstancedStruct UNeonAbilitySystemBlueprintLibrary::GetInstancedStructFormTargetData(const FGameplayAbilityTargetDataHandle& TargetData, int32 Index)
{
	if (TargetData.Data.IsValidIndex(Index))
	{
		if (FNeonGameplayAbilityTargetData_InstancedStruct* Data = static_cast<FNeonGameplayAbilityTargetData_InstancedStruct*>(TargetData.Data[Index].Get()))
		{
			return Data->InstancedStruct;
		}
	}
	
	return FInstancedStruct();
}

void UNeonAbilitySystemBlueprintLibrary::ClearAbilitiesEffectsAttributesFromASC(UAbilitySystemComponent* LyraASC)
{
	if (!LyraASC || !LyraASC->IsOwnerActorAuthoritative())
	{
		return;
	}

	ClearAbilitiesEffectsFromASC(LyraASC);

	// AS谨慎删除!!!
	LyraASC->RemoveAllSpawnedAttributes();
}

void UNeonAbilitySystemBlueprintLibrary::ClearAbilitiesEffectsFromASC(UAbilitySystemComponent* LyraASC)
{
	// 删除所有GA, GE
	TArray<FGameplayAbilitySpecHandle> AbilityHandlesToRemove;
	for (const FGameplayAbilitySpec& AbilitySpec : LyraASC->GetActivatableAbilities())
	{
		AbilityHandlesToRemove.Add(AbilitySpec.Handle);
	}

	for (const FGameplayAbilitySpecHandle& Handle : AbilityHandlesToRemove)
	{
		if (Handle.IsValid())
		{
			LyraASC->ClearAbility(Handle);
		}
	}

	
	// 传入空容器会直接删除ASC上全部Effect
	// 创建一个空的 Query
	FGameplayEffectQuery Query;
	Query.EffectSource = nullptr; // 不限定来源
	Query.EffectDefinition = nullptr; // 不限定具体GE类型

	// 获取全部GameplayEffects数组
	TArray<FActiveGameplayEffectHandle> ActiveEffectHandles = LyraASC->GetActiveEffects(Query);

	// 遍历并明确移除
	for (const FActiveGameplayEffectHandle& EffectHandle : ActiveEffectHandles)
	{
		if (EffectHandle.IsValid())
		{
			LyraASC->RemoveActiveGameplayEffect(EffectHandle);
		}
	}
}

void UNeonAbilitySystemBlueprintLibrary::RemoveInputMappingForController(const APlayerController* PlayerController, UInputMappingContext* InputMapping)
{
	if (!PlayerController || !InputMapping)
		return;
	
	if (const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			InputSystem->RemoveMappingContext(InputMapping);
		}
	}
}

bool UNeonAbilitySystemBlueprintLibrary::HasAbility(UAbilitySystemComponent* LyraASC, TSubclassOf<UGameplayAbility> AbilityClass)
{
	if(LyraASC && AbilityClass)
	{
		return LyraASC->FindAbilitySpecFromClass(AbilityClass) != nullptr;
	}
	return false;
}

bool UNeonAbilitySystemBlueprintLibrary::IsAbilityActiveByTags(UAbilitySystemComponent* LyraASC, const FGameplayTagContainer& InAbilityTags)
{
	for (const FGameplayAbilitySpec& Spec : LyraASC->GetActivatableAbilities())
	{
		if (Spec.IsActive() && Spec.Ability)
		{
			const FGameplayTagContainer& AbilityTags = Spec.Ability->GetAssetTags();
			if (AbilityTags.HasAny(InAbilityTags))
			{
				return true; 
			}
		}
	}
	return false;
}

bool UNeonAbilitySystemBlueprintLibrary::IsAbilityActiveByClass(UAbilitySystemComponent* LyraASC, TSubclassOf<UNeonGameplayAbility> AbilityClass)
{
	FGameplayAbilitySpec* AbilitySpec = LyraASC->FindAbilitySpecFromClass(AbilityClass);
	bool bIsAbilityActive = false;
	if (AbilitySpec)
	{
		for (UGameplayAbility* InstancedAbility : AbilitySpec->GetAbilityInstances())
		{
			if (InstancedAbility)
			{
				// Ability 是否处于激活状态
				if (InstancedAbility->IsActive())
				{
					bIsAbilityActive = true;
					break;  // 找到激活即可终止循环
				}
			}
		}
	}
	return bIsAbilityActive;
}

bool UNeonAbilitySystemBlueprintLibrary::HasDetonationReachedMinTime(UAbilitySystemComponent* LyraASC, TSubclassOf<UNeonGameplayAbility_Shin_TacticalAbility> AbilityClass, float DetonationTime)
{
	FGameplayAbilitySpec* AbilitySpec = LyraASC->FindAbilitySpecFromClass(AbilityClass);
	if (AbilitySpec)
	{
		for (UGameplayAbility* InstancedAbility : AbilitySpec->GetAbilityInstances())
		{
			if (InstancedAbility)
			{
				// Ability 是否处于激活状态
				if (InstancedAbility->IsActive())
				{
					const UNeonGameplayAbility_Shin_TacticalAbility* BaitAbility = Cast<UNeonGameplayAbility_Shin_TacticalAbility>(InstancedAbility);
					return (DetonationTime - BaitAbility->ActivatedTime) >= BaitAbility->MinDetonationTime;
				}
			}
		}
	}
	return true;
}

ANeonAIBotCharacterBase* UNeonAbilitySystemBlueprintLibrary::GetBaitFromAbilityInstance(UAbilitySystemComponent* LyraASC, TSubclassOf<UNeonGameplayAbility_Shin_TacticalAbility> AbilityClass)
{
	FGameplayAbilitySpec* AbilitySpec = LyraASC->FindAbilitySpecFromClass(AbilityClass);
	if (AbilitySpec)
	{
		for (UGameplayAbility* InstancedAbility : AbilitySpec->GetAbilityInstances())
		{
			if (InstancedAbility)
			{
				// Ability 是否处于激活状态
				if (InstancedAbility->IsActive())
				{
					const UNeonGameplayAbility_Shin_TacticalAbility* BaitAbility = Cast<UNeonGameplayAbility_Shin_TacticalAbility>(InstancedAbility);
					return BaitAbility->GetBaitCharacter();
				}
			}
		}
	}

	return nullptr;
}

bool UNeonAbilitySystemBlueprintLibrary::GetCameraPositionAndDirection(class ALyraCharacter* Character, FVector& Pos, FVector& Dir)
{
	if (Character)
	{
		const ALyraPlayerController* PlayerController = Character->GetLyraPlayerController();
		if (PlayerController && IsValid(PlayerController->PlayerCameraManager))
		{
			Pos = PlayerController->PlayerCameraManager->GetCameraLocation();
			Dir = PlayerController->PlayerCameraManager->GetCameraRotation().Vector();
			return true;
		}
	}
	return false;
}

bool UNeonAbilitySystemBlueprintLibrary::FindReticleTarget(ALyraCharacter* Character, FDataRegistryId RegistryId, FHitResult& HitResult)
{
	if (!Character)
	{
		return false;
	}

	const FBeaconConfig* BeaconConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FBeaconConfig>(RegistryId);
	if (!BeaconConfig)
	{
		return false;
	}

	FVector CameraPos = FVector::ZeroVector;
	FVector	CameraDir = FVector::ZeroVector;
	if (!GetCameraPositionAndDirection(Character, CameraPos, CameraDir))
	{
		return false;
	}

	TArray<AActor*> IgnoreList;
	IgnoreList.Add(Character);

	FNeonSkillTraceConfig TraceConfig = FBeaconConfig::ConvertBeaconConfig(*BeaconConfig);

	bool bValid = PerformTrace(
	 HitResult,
	 TraceConfig,
	 Character->GetWorld(),
	 CameraPos,
	 CameraDir,
	 IgnoreList,
	 ECC_Visibility
	 );

	return bValid;	
}

bool UNeonAbilitySystemBlueprintLibrary::PerformTrace(FHitResult& OutHit, const FNeonSkillTraceConfig& TraceConfig, const UWorld* World,
                                                      const FVector& TraceStart, const FVector& TraceDir, const TArray<AActor*>& IgnoreActor,
                                                      const ECollisionChannel TraceChannel)
{
	FVector TraceEnd = TraceStart + TraceDir * TraceConfig.MaxRange;
	FCollisionQueryParams CollisionQueryParams;
	CollisionQueryParams.bReturnPhysicalMaterial = false;
	CollisionQueryParams.bTraceComplex = false;   
	CollisionQueryParams.AddIgnoredActors(IgnoreActor);

	// ===== 1. 正常射线检测 =====
	if (World->LineTraceSingleByChannel(OutHit, TraceStart, TraceEnd, TraceChannel, CollisionQueryParams))
	{
		// 1. Pawn过滤
		if (TraceConfig.bFilterPawn)
		{
			if (OutHit.GetActor() && OutHit.GetActor()->IsA(APawn::StaticClass()))
				return false;
		}

		// 2. 地面检查
		if (TraceConfig.bGroundCheck)
		{
			// 计算倾斜度的 cos 值限制
			float MaxSlopeCos = FMath::Cos(FMath::DegreesToRadians(TraceConfig.GroundInclination));

			// 如果法线与世界 UpVector 的夹角过大（cos值过小），则不合法
			float CosTheta = FVector::DotProduct(OutHit.ImpactNormal, FVector::UpVector);
			if (CosTheta < MaxSlopeCos)
				return false;

			// 从地面向高空打射线, 避免在室内释放时电柱落到房子上方
			FHitResult BuildingCheck;
			FVector GroundStartPoint = OutHit.ImpactPoint + FVector(0, 0, 100.0f);
			FVector SkyEndPoint = OutHit.ImpactPoint + FVector(0, 0, 10000.0f);
			if (World->LineTraceSingleByChannel(BuildingCheck, GroundStartPoint, SkyEndPoint, TraceChannel, CollisionQueryParams))
				return false;
		}
		return true; // 主射线命中合法
	}
	
	// ========= 备用逻辑开关检查 =========
	if (!TraceConfig.bEnableFallbackTrace)
		return false;

	// ===== 2. 备用逻辑：水平射线 =====
	FVector HorizontalDir = FVector(TraceDir.X, TraceDir.Y, 0.0f).GetSafeNormal();
	FVector HorizontalEnd = TraceStart + HorizontalDir * TraceConfig.MaxRange;
	FHitResult HorizontalHit;

	if (World->LineTraceSingleByChannel(HorizontalHit, TraceStart, HorizontalEnd, TraceChannel, CollisionQueryParams))
	{
		OutHit = HorizontalHit;
		return true;
	}

	// ===== 3. 没有水平碰撞，往下射线 =====
	FHitResult DownHit;
	FVector DownStart = HorizontalEnd + FVector(0,0,TraceConfig.FallbackVerticalOffset); // 稍微向上，避免卡在地面
	FVector DownEnd = HorizontalEnd - FVector(0,0,TraceConfig.FallbackVerticalRange);
	if (World->LineTraceSingleByChannel(DownHit, DownStart, DownEnd, TraceChannel, CollisionQueryParams))
	{
		OutHit = DownHit;
		return true;
	}
	/*else
	{
		// 没有地面，直接使用水平终点作为落点
		OutHit.ImpactPoint = HorizontalEnd;
		OutHit.Location = HorizontalEnd;
		OutHit.Normal = FVector::UpVector;
		OutHit.bBlockingHit = false;
		return true;
	}*/
	
	return false;
}

bool UNeonAbilitySystemBlueprintLibrary::GetAimHitLocation(AActor* Owner, FVector& OutLocation, float MaxRange)
{
	APawn* Pawn = Cast<APawn>(Owner);
	if (!Pawn) return false;  

	FVector CameraLoc;
	FRotator CameraRot;

	if (APlayerController* PC = Cast<APlayerController>(Pawn->Controller))
	{
		PC->GetPlayerViewPoint(CameraLoc, CameraRot);
	}
	else
	{
		CameraLoc = Pawn->GetActorLocation();
		CameraRot = Pawn->GetActorRotation();
	}

	FNeonSkillTraceConfig TraceConfig;
	TraceConfig.MaxRange = MaxRange;
	TraceConfig.bEnableFallbackTrace = true;
	FHitResult HitResult;

	bool bValid = PerformTrace(
	 HitResult,
	 TraceConfig,
	 Owner->GetWorld(),
	 CameraLoc,
	 CameraRot.Vector(),
	 TArray<AActor*>{},
	 ECC_Camera
	 );
	
	OutLocation = HitResult.ImpactPoint;
	return bValid;
}

bool UNeonAbilitySystemBlueprintLibrary::GetAimHitResult(AActor* Owner, FHitResult& OutHit, float MaxRange)
{
	ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(Owner);
	if (!Character) return false;
	
	FRotator CameraRot = Character->GetLookingRotation();
	FVector CameraLoc;
	if (Character->GetLocalRole() == ROLE_SimulatedProxy)
	{
		CameraLoc = Character->GetActorLocation();
	}
	else
	{
		if (APlayerController* PC = Cast<APlayerController>(Character->Controller))
		{
			PC->GetPlayerViewPoint(CameraLoc, CameraRot);
		}
	}
	
	const FVector TraceEnd = CameraLoc + CameraRot.Vector() * MaxRange;
	FCollisionQueryParams CollisionQueryParams;
	CollisionQueryParams.bReturnPhysicalMaterial = false;
	CollisionQueryParams.bTraceComplex = false;   
	CollisionQueryParams.AddIgnoredActor(Character);

	return Owner->GetWorld()->LineTraceSingleByChannel(OutHit, CameraLoc, TraceEnd, ECC_Camera, CollisionQueryParams);
}

bool UNeonAbilitySystemBlueprintLibrary::CheckReticleTarget(ALyraCharacter* Character, FDataRegistryId RegistryId, FVector& ImpartPoint, bool& bHitLegal, bool& bHitPawn)
{
	ImpartPoint = FVector::ZeroVector;
	bHitPawn = false;

	if (!Character)
	{
		return false;
	}

	const FBeaconConfig* BeaconConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FBeaconConfig>(RegistryId);
	if (!BeaconConfig)
	{
		return false;
	}

	FVector CameraPos = FVector::ZeroVector;
	FVector	CameraDir = FVector::ZeroVector;
	if (!GetCameraPositionAndDirection(Character, CameraPos, CameraDir))
	{
		return false;
	}

	// 射线检测的起点与终点
	FVector TraceStart = CameraPos;
	FVector TraceEnd = TraceStart+ CameraDir*BeaconConfig->MaxRange*2.0f;

	// 碰撞参数
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillTargetTrace), true, Character);
	Params.bReturnPhysicalMaterial = false;
	Params.AddIgnoredActor(Character);

	// 多重射线检测
	TArray<FHitResult> OutHitResults;
	EDrawDebugTrace::Type DrawType = EDrawDebugTrace::None;
	TArray<AActor*> InActorsToIgnore{ Character };
	UKismetSystemLibrary::LineTraceMulti(
		Character->GetWorld(),
		TraceStart,
		TraceEnd,
		UEngineTypes::ConvertToTraceType(Lyra_TraceChannel_Weapon_Multi),
		true,
		InActorsToIgnore,
		DrawType,
		OutHitResults,
		true
	);

	// 处理检测结果
	if (!OutHitResults.IsEmpty())
	{ 
		for (FHitResult HitResult : OutHitResults)
		{
			// 命中点Pawn类型检测
			if (BeaconConfig->bFilterPawn && HitResult.GetActor() && HitResult.GetActor()->IsA(APawn::StaticClass()))
			{
				// 射线路径经过Pawn
				bHitPawn = true;
				continue;
			}
			else
			{
				ImpartPoint = HitResult.ImpactPoint;

				// 命中点地形检测
				if (BeaconConfig->bGroundCheck)
				{
					// 地面倾角检查
					float Angle = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(HitResult.ImpactNormal, FVector::UpVector)));
					if (Angle >= BeaconConfig->GroundInclination)
					{
						continue;
					}

					
					// 从地面向高空打射线, 避免在室内释放时电柱落到房子上方
					FHitResult BuildingCheck;

					FVector GroundStartPoint = HitResult.ImpactPoint + FVector(0.0f, 0.0f, 100.0f);
					FVector SkyEndPoint = HitResult.ImpactPoint + FVector(0.0f, 0.0f, 10000.0f);
					if (Character->GetWorld()->LineTraceSingleByChannel(BuildingCheck, GroundStartPoint, SkyEndPoint, ECC_Camera, Params))
					{
						continue;
					}
				}

				// 最大半径检测
				float Dist = FVector::Dist(TraceStart, HitResult.ImpactPoint);
				if (Dist >= BeaconConfig->MaxRange)
				{
					continue;
				}

				// 满足要求的命中点
				bHitLegal = true;
			}
		}
		return true;
	}
	else
	{
		// 准星位置无碰撞, 需隐藏特效
		return false;
	}
}

EObjectTypeQuery UNeonAbilitySystemBlueprintLibrary::ConvertToObjectType(ECollisionChannel CollisionChannel)
{
	return UCollisionProfile::Get()->ConvertToObjectType(CollisionChannel);
}

ETraceTypeQuery UNeonAbilitySystemBlueprintLibrary::ConvertToTraceType(ECollisionChannel CollisionChannel)
{
	return UCollisionProfile::Get()->ConvertToTraceType(CollisionChannel);
}

bool UNeonAbilitySystemBlueprintLibrary::IsInfiniteCooldownAndChargesEnabled(const ULyraAbilitySystemComponent* LyraASC)
{
	bool bEnableInfiniteCD = false;
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (IsValid(GlobalSettings) && LyraASC)
	{
		bEnableInfiniteCD = LyraASC->HasMatchingGameplayTag(GlobalSettings->Ability_NoCooldown);
	}
	return bEnableInfiniteCD;
}

void UNeonAbilitySystemBlueprintLibrary::SetInvincible(ULyraAbilitySystemComponent* LyraASC, bool bInvincible)
{
	if (!LyraASC)
		return;
		
	const FGameplayTag Tag = LyraGameplayTags::Cheat_GodMode;
	if (bInvincible)
	{
		LyraASC->AddDynamicTagGameplayEffect(Tag);
	}
	else
	{
		LyraASC->RemoveDynamicTagGameplayEffect(Tag);
	}
}

void UNeonAbilitySystemBlueprintLibrary::ReduceCooldownWithMatchingTag(ALyraPlayerController* PlayerController, const FGameplayTag AbilityTag, const FGameplayTag CooldownTag, const float ReductionValue, EGameplayCooldownReductionType ReductionType)
{
	if (!PlayerController)
		return;

	const ALyraCharacter* Character = Cast<ALyraCharacter>(PlayerController->GetPawn());
	if (Character)
	{
		ULyraAbilitySystemComponent* LyraASC = Character->GetLyraAbilitySystemComponent();
		if (!LyraASC)
			return;

		LyraASC->ReduceCooldownWithMatchingTag(AbilityTag, CooldownTag, ReductionValue, ReductionType);
	}
	else
	{
		// 玩家死亡, 从PlayerState获取数据
		ALyraPlayerState* PlayerState = Cast<ALyraPlayerState>(PlayerController->GetLyraPlayerState());
		if (!PlayerState)
			return;

		TArray<FNeonHeroSkillCooldownAndChargeData>& AllSkillDatas = PlayerState->GetHeroSkillCooldownAndChargeData();
		if (AllSkillDatas.IsEmpty()) return;

		for (FNeonHeroSkillCooldownAndChargeData& SkillData : AllSkillDatas)
		{
			if (SkillData.AbilityTag == AbilityTag)
			{
				const float Duration = SkillData.CooldownDuration;
				const float CurrentTimeSeconds = PlayerController->GetWorld()->GetTimeSeconds();
				const float FinishTimeStamp = SkillData.StartServerWorldTimeStamp + Duration;
				// 使用 FMath::Max 确保剩余时间不会是负数 (防止在冷却刚好结束那一帧计算出现边界问题)
				const float RemainingDuration = FMath::Max(0.f, FinishTimeStamp - CurrentTimeSeconds);
				// 计算要减少的时间
				float ReductionSeconds = 0.f;
				switch (ReductionType)
				{
				case EGameplayCooldownReductionType::AbsoluteSeconds:
					ReductionSeconds = FMath::Min(ReductionValue, Duration); 
					break;
				case EGameplayCooldownReductionType::PercentOfTotal:
					ReductionSeconds = Duration * FMath::Clamp(ReductionValue, 0.f, 1.f);
					break;
				case EGameplayCooldownReductionType::PercentOfRemaining:
					ReductionSeconds = RemainingDuration * FMath::Clamp(ReductionValue, 0.f, 1.f);
					break;
				default:
					break;
				}
				// 为了让冷却提前结束，我们需要将开始时间点向“过去”移动。
				// 也就是减去我们要减少的秒数。
				if (ReductionSeconds > 0.f)
				{
					SkillData.StartServerWorldTimeStamp -= ReductionSeconds;
				}
			}
		}
	}
}

void UNeonAbilitySystemBlueprintLibrary::SetTargetedRotationMode(AActor* AvatarActor)
{
	if (auto Character = Cast<ALyraCharacter>(AvatarActor))
	{
		// 请收敛到ALyraCharacter::OnAbilityActivatedCallback和OnAbilityEnded中实现
		// Character->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk(), false);
		// Character->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());
	}
}

void UNeonAbilitySystemBlueprintLibrary::SetPivotalRotationMode(AActor* AvatarActor)
{
	auto LyraAbilitySystemComponent = UE::NeonAI::GetLyraAbilitySystemComponent(AvatarActor);

	if (!LyraAbilitySystemComponent) return;
	
	/* 请收敛到ALyraCharacter::OnAbilityActivatedCallback和OnAbilityEnded中实现
	if (auto LyraCharacter = Cast<ALyraCharacter>(AvatarActor))
	{
		FGameplayAbilitySpec* GameplayAbilitySpec = LyraAbilitySystemComponent->GetAbilitySpecByInputTag(UNeonGameplayGlobalGameSetting::GetInputTagSprint());
		
		if (nullptr != GameplayAbilitySpec && (GameplayAbilitySpec->InputHold || (!LyraCharacter->bHoldSprint && LyraCharacter->bInputPressSprint)))
		{
			FGameplayEventData EventData;
			LyraAbilitySystemComponent->HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagSprint(), &EventData);
		}
		else
		{
			LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun(), false);
		}
		//
		LyraCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
	}
	*/
}

float UNeonAbilitySystemBlueprintLibrary::GetTimerRemaining(UObject* WorldContextObject, FTimerHandle Handle)
{
	if (WorldContextObject && WorldContextObject->GetWorld())
	{
		return WorldContextObject->GetWorld()->GetTimerManager().GetTimerRemaining(Handle);
	}
	return -1.f;
	
}

void UNeonAbilitySystemBlueprintLibrary::GetGhostTriggerConfig(const UAbilitySystemComponent* ASC, float& AlertSuppressionDistance, float& ThreatImmunityDistance)
{
	FGameplayAbilitySpec* AbilitySpec = nullptr;
	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		if (Spec.Ability == nullptr)
		{
			continue;
		}

		if (Spec.Ability->GetClass()->IsChildOf(UNeonGameplayAbility_Replaceable_GhostTrigger::StaticClass()))
		{
			AbilitySpec = const_cast<FGameplayAbilitySpec*>(&Spec);
		}
	}
	
	if (AbilitySpec)
	{
		for (UGameplayAbility* InstancedAbility : AbilitySpec->GetAbilityInstances())
		{
			if (InstancedAbility)
			{
				// Ability 是否处于激活状态
				if (InstancedAbility->IsActive())
				{
					UNeonGameplayAbility_Replaceable_GhostTrigger* GhostTriggerAbility = Cast<UNeonGameplayAbility_Replaceable_GhostTrigger>(InstancedAbility);
					GhostTriggerAbility->GetGhostTriggerConfig(AlertSuppressionDistance, ThreatImmunityDistance);
				}
			}
		}
	}
}

FVector UNeonAbilitySystemBlueprintLibrary::GetRemoteAimingLocation(FVector Direction, FVector Location,
                                                                    AActor* OwnerActor, float Distance)
{
	FVector End = Location + (Direction * Distance);

	FHitResult Hit;
	FCollisionQueryParams Params;
	if (OwnerActor)
	{
		Params.AddIgnoredActor(OwnerActor);
		const ECollisionChannel TraceChannel = UNeonBlueprintFunctionLibrary::DetermineBulletCollisionChannel(Params, false);
		if (OwnerActor->GetWorld() && OwnerActor->GetWorld()->LineTraceSingleByChannel(Hit, Location, End, TraceChannel, Params))
		{
			return Hit.Location;
		}
		return End;
	}
	return FVector::ZeroVector;
}

bool UNeonAbilitySystemBlueprintLibrary::HasMatchingTags(AActor* Actor, FGameplayTag Tag)
{
	if (auto ASC = UE::NeonAI::GetLyraAbilitySystemComponent(Actor))
	{
		return ASC->HasMatchingGameplayTag(Tag);
	}
	return false;
}

FGenericTeamId UNeonAbilitySystemBlueprintLibrary::GetTeamIDFromActor(AActor* Actor)
{
	if (ILyraTeamAgentInterface* TeamAgentInterface = Cast<ILyraTeamAgentInterface>(Actor))
	{
		return TeamAgentInterface->GetGenericTeamId();
	}
	return FGenericTeamId();
}

bool UNeonAbilitySystemBlueprintLibrary::IsTeamIdEqual(FGenericTeamId TeamId1, FGenericTeamId TeamId2)
{
	return TeamId1 == TeamId2;
}

UNeonAbilityTask_WaitDelayWithParam* UNeonAbilitySystemBlueprintLibrary::AngelScriptCreateWaitDelay(
	UGameplayAbility* OwningAbility, float Time, FInstancedStruct Params)
{
	UNeonAbilityTask_WaitDelayWithParam* WaitDelayWithParam = UNeonAbilityTask_WaitDelayWithParam::CreateWaitDelay(OwningAbility,Time,Params);
	if (WaitDelayWithParam)
	{
		return WaitDelayWithParam;
	}
	return nullptr;
}

FBeaconConfig UNeonAbilitySystemBlueprintLibrary::GetBeaconConfigByRegistryId(FDataRegistryId RegistryId)
{
	const FBeaconConfig* BeaconConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FBeaconConfig>(RegistryId);
	return *BeaconConfig;
}