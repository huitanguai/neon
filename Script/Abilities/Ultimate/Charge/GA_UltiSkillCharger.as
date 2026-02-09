
// 战略大招充能器
class UGA_UltiSkillCharger_AS: UNeonGameplayAbility
{
// #region REGION Blueprint Config
	// 充能器配置
	UPROPERTY(EditAnywhere, Category="Config")
	UUltiSkillChargerConfig ChargerConfig;

	UPROPERTY(EditAnywhere, Category="Monitor|Config")
	FGameplayTag MonitorEventTag;
	UPROPERTY(EditAnywhere, Category="Monitor|Config")
	TSubclassOf<UUserWidget> UseItemWidgetClass;

// #endregion Blueprint Config

	// 充能器持续时间, 与品质相关
	float DurationTime = 3.0f;

	// 启动充能时间戳
	float StartTimestamp = 0.0;

	// 是否已使用充能器
	bool bUsedCharger = false;

	EItemQuality ItemQuality;

	// 循环播放Task
	UPROPERTY()
	UAbilityTask_PlayMontageAndWait StartAndLoopTask;


    UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		InitOnActivate();

		// 播放充能蒙太奇动画, 自动同步到3P. 主控端与权威端均要执行
		PlayStartAndLoopAnimMontage();
		

		//OpenMonitorWidget
		UGameplayMessageSubsystem GameplayMessageSubsystem = UGameplayMessageSubsystem::Get();
		if(IsValid(GameplayMessageSubsystem))
		{
			//Open MonitorWidget
			FNeonStatusMonitorChangeMessageData EventData;
			EventData.CloseByContentTrigger = false;
			EventData.IsOpen = true;
			EventData.ContentWidgetClass = UseItemWidgetClass;
			
			EventData.Title = GetItemDescribeText();
			GameplayMessageSubsystem.BroadcastMessage(MonitorEventTag,EventData);
		}

		// 仅在主控客户端发送事件
		SendChargerUsingEvent(EUltiChargerUsingState::Start);
		Log(f"UltiSkillCharger ActivateAbility: Start");
    }

	void InitOnActivate()
	{
		bUsedCharger = false;

		// 读取充能器持续时间
		if (IsValid(ChargerConfig))
		{
			ItemQuality = GetQuantityFromItemID(GetCurrItemID());
			DurationTime = ChargerConfig.GetChargeTime(ItemQuality);
		}
		
		// 记录技能激活的时间戳
		StartTimestamp = GetWorld().GetTimeSeconds();
	}

	UFUNCTION(BlueprintOverride)
	void OnEndAbility(bool bWasCancelled)
	{
		//Close MonitorWidget
		UGameplayMessageSubsystem GameplayMessageSubsystem =UGameplayMessageSubsystem::Get();
		if(IsValid(GameplayMessageSubsystem))
		{
			FNeonStatusMonitorChangeMessageData EventData;
			EventData.CloseByContentTrigger = false;
			EventData.IsOpen = false;
			EventData.ContentWidgetClass = UseItemWidgetClass;
			GameplayMessageSubsystem.BroadcastMessage(MonitorEventTag,EventData);
		}

		if (bWasCancelled)
		{
			// 充能中断
			Log(f"UltiSkillCharger EndAbility: Cancel");
			SendChargerUsingEvent(EUltiChargerUsingState::Pause);
		}
		else
		{
			// 充能持续时间满足条件, 扣除道具
			CommitAbilityCost();
			Log(f"UltiSkillCharger EndAbility: CommitCost");
			SendChargerUsingEvent(EUltiChargerUsingState::End);
		}
    }

	// 当CheckCost检查通过时, 方可执行到此处
    UFUNCTION(BlueprintOverride)
	bool CanActivateAbility(FGameplayAbilityActorInfo ActorInfo, const FGameplayAbilitySpecHandle Handle, FGameplayTagContainer& RelevantTags) const
	{
		APlayerController OwnerController = Cast<APlayerController>(GetControllerFromActorInfo());
		if (!IsValid(OwnerController) || !IsValid(ChargerConfig))
		{
			return false;
		}

		UNeonSkillBarComponent SkillBarComp = UNeonSkillBarComponent::FindSkillBarComp(OwnerController);
		if (!IsValid(SkillBarComp))
		{
			return false;
		}

		// 判断战略大招是否正在充能
		bool bUltInCharging = SkillBarComp.IsUltInCharging();
		if (!bUltInCharging)
		{
			// 未处于CD状态则不允许激活GA
			return false;
		}

		// 读取充能器的品级
		EItemQuality _ItemQuality = GetQuantityFromItemID(GetCurrItemID());
		// 获取当前装备的战略大招ID
		int32 SkillID = Neon::GetHeroSkillIDFromPC(OwnerController, ENeonHeroSkillType::HST_Ultimate);
		// 获取当前战略大招数量
		int UltCount = SkillBarComp.GetTotalUltChargesRemaining();
		// 根据品级、大招ID、大招数量获取充能器规则
		TArray<ENeonUltiChargeAction> ChargeActions = ChargerConfig.GetChargeActions(_ItemQuality, SkillID, UltCount);
		
		// 当充能规则为空时, 不允许激活GA
		if (ChargeActions.IsEmpty())
		{
			return false;
		}

		return true;
    }

	UFUNCTION(BlueprintOverride)
    void OnTick(float DeltaTime)
	{
		// 计算充能进度
		float HoldTime = GetWorld().GetTimeSeconds()-StartTimestamp;
		float Progress = HoldTime/DurationTime;

		// 当充能进度达100%时, 无需等待按键松开
		if (Progress>=1.0f && !bUsedCharger)
		{
			bUsedCharger = true;
			OnSkillChargeComplete();
		}
	}

	// 充能器读条完毕
	UFUNCTION()
	void OnSkillChargeComplete()
	{
		if (HasAuthority())
		{
			//  充能器使用逻辑仅在权威端调用
			bool bChargeSucc = OnUsingUltiCharger();
			// 战略大招CD补偿逻辑
			if (bChargeSucc)
			{	
				PlayEndAnimMontage();
			}
			else
			{
				CancelAbility();
			}
		}
		else
		{
			PlayEndAnimMontageWithoutCallback();
		}
	}

	// 使用大招充能器, 在权威端执行
	bool OnUsingUltiCharger()
	{		
		APlayerController OwnerController = Cast<APlayerController>(GetControllerFromActorInfo());
		if (!IsValid(OwnerController) || !IsValid(ChargerConfig))
		{
			return false;
		}

		UNeonSkillBarComponent SkillBarComp = UNeonSkillBarComponent::FindSkillBarComp(OwnerController);
		if (!IsValid(SkillBarComp))
		{
			return false;
		}

		// 判断战略大招是否正在充能
		bool bUltInCharging = SkillBarComp.IsUltInCharging();
		if (!bUltInCharging)
		{
			return false;
		}

		// 获取当前装备的战略大招ID
		int32 SkillID = Neon::GetHeroSkillIDFromPC(OwnerController, ENeonHeroSkillType::HST_Ultimate);

		// 获取当前战略大招数量
		int UltCount = SkillBarComp.GetTotalUltChargesRemaining();

		// 根据品级、大招ID、大招数量获取充能器规则
		TArray<ENeonUltiChargeAction> ChargeActions = ChargerConfig.GetChargeActions(ItemQuality, SkillID, UltCount);
		
		// 执行大招CD充能逻辑
		// 遍历充能行为
		FString ChargeActionStr;
		for (auto ChargeAction : ChargeActions)
		{
			switch (ChargeAction)
			{
				case ENeonUltiChargeAction::ProgIncreHalf:
					ChargeActionStr += "Progress Increase Half";
					SkillBarComp.ReduceUltiSkillCooldown(0.5f, EGameplayCooldownReductionType::PercentOfTotal);
					break;
				case ENeonUltiChargeAction::ProgIncreFull:
					ChargeActionStr += "Progress Increase Full";
					SkillBarComp.ReduceUltiSkillCooldown(1.0f, EGameplayCooldownReductionType::PercentOfRemaining);
					break;
				case ENeonUltiChargeAction::ChargesAddOne:
					ChargeActionStr += "Ultimate Skill Charges Add One";
					SkillBarComp.AddUltiSkillCharges(1);
					break;
				case ENeonUltiChargeAction::ChargesAddTwo:
					ChargeActionStr += "Ultimate Skill Charges Add Two";
					SkillBarComp.AddUltiSkillCharges(2);
					break;
				case ENeonUltiChargeAction::ChargesAddThree:
					ChargeActionStr += "Ultimate Skill Charges Add Three";
					SkillBarComp.AddUltiSkillCharges(3);
					break;
				default:
					return false;
			}
		}

		Log(f"ItemQuality:{ItemQuality}, SkillID:{SkillID}, UltCount:{UltCount}, ChargeAction:{ChargeActionStr}");
		return true;
	}

	// 根据ItemID获取充能器的品级
	EItemQuality GetQuantityFromItemID(int32 InItemID) const
	{
		int32 Quality = Neon::GetDigitFromItemID(InItemID, 5);
		switch (Quality)
		{
			case 3:
				return EItemQuality::Blue;
			case 4:
				return EItemQuality::Purple;
			case 5:
				return EItemQuality::Gold;
			default:
				return EItemQuality::None;
		}
	}

	int32 GetCurrItemID() const
	{
		ALyraCharacter LyraCharacter = GetLyraCharacterFromActorInfo();
		if (!IsValid(LyraCharacter))
		{
			return 0;
		}

		UNeonBackpackComponent BackpackComponent = LyraCharacter.GetBackpackComponent();
		if (!IsValid(BackpackComponent))
		{
			return 0;
		}

		int32 SelectedItemID = BackpackComponent.GetWheelSelectCureItemID();

		return SelectedItemID;
	}

	// 播放开始与循环动画
	void PlayStartAndLoopAnimMontage()
	{
		if (IsValid(ChargerConfig) )
		{
			auto Montage = GetMontageFromCHT(true);
			if (IsValid(Montage))
			{
				// 使用充能器蒙太奇
				StartAndLoopTask = AngelscriptAbilityTask::PlayMontageAndWait(this,n"Task_PlayMontageAndWait_UltiChargeStartAndLoop", Montage);
				StartAndLoopTask.ReadyForActivation();
			}
		}
	}

	void PlayEndAnimMontageWithoutCallback()
	{
		// 终止前序动画
		if (IsValid(StartAndLoopTask))
		{
			StartAndLoopTask.EndTask();
			StartAndLoopTask = nullptr;
		}

		if (IsValid(ChargerConfig) )
		{
			auto Montage = GetMontageFromCHT(false);
			if (IsValid(Montage))
			{
				// 使用充能器蒙太奇
				UAbilityTask_PlayMontageAndWait EndTask = AngelscriptAbilityTask::PlayMontageAndWait(this,n"Task_PlayMontageAndWait_UltiChargeEnd1", Montage);
				EndTask.ReadyForActivation();
			}
		}
	}

	// 播放结束动画
	void PlayEndAnimMontage()
	{
		// 终止前序动画
		if (IsValid(StartAndLoopTask))
		{
			StartAndLoopTask.EndTask();
			StartAndLoopTask = nullptr;
		}

		if (IsValid(ChargerConfig) )
		{
			auto Montage = GetMontageFromCHT(false);
			if (IsValid(Montage))
			{
				// 使用充能器蒙太奇
				UAbilityTask_PlayMontageAndWait EndTask = AngelscriptAbilityTask::PlayMontageAndWait(this,n"Task_PlayMontageAndWait_UltiChargeEnd2", Montage);
				EndTask.OnCompleted.AddUFunction(this, n"ChargeTaskOnCompleted");
				EndTask.ReadyForActivation();
			}
		}
	}

	// 动画播放完毕回调函数
	UFUNCTION()
	void ChargeTaskOnCompleted()
	{
		// 结束技能
		EndAbility();
	}

	// 发送充能器使用事件
	void SendChargerUsingEvent(EUltiChargerUsingState UsingState)
	{
		// 仅在主控客户端发送
		if (!IsLocallyControlled())
		{
			return;
		}

		UGameplayMessageSubsystem GameplayMessageSubsystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GameplayMessageSubsystem))
        {
			FUltiChargerUsingEvent UsingEvent;
			UsingEvent.Quality = ItemQuality;
			UsingEvent.UsingState = UsingState;
			UsingEvent.DurationTime = DurationTime;
			// 抛出事件
            GameplayMessageSubsystem.BroadcastMessage(ChargerConfig.UsingEventTag, UsingEvent);
        }
	}

	// 根据性别选择合适的动画蒙太奇
	UAnimMontage GetMontageFromCHT(bool bEquiped)
	{
		if (IsValid(ChargerConfig.CHT_UltiChargerMontage.Get()))
		{
			FNeonSwitchWeaponMontageInFilter InFilter;
			InFilter.bIsEquip = bEquiped;
			// 读取玩家性别信息
			auto LyraPawn = GetLyraCharacterFromActorInfo();
			if (IsValid(LyraPawn))
			{
				auto LyraPlayerState = LyraPawn.GetLyraPlayerState();
				if (IsValid(LyraPlayerState))
				{
					InFilter.bIsMale = LyraPlayerState.GetSexIsMale();
				}
			}

			FNeonWeaponMontageOutFilter OutFilter;
			// 调用蓝图库函数
			auto HitAnimMontage = Neon::EvalAnimFromSwitchWeaponMontageFilter(
											ChargerConfig.CHT_UltiChargerMontage.Get(), 
											InFilter, 
											OutFilter);
			return HitAnimMontage;
		}
		return nullptr;
	}

	UFUNCTION()
	FText GetItemDescribeText()
	{
		FTableCfg_Item FindData;
		Neon::GetFItemConfigByItemID( GetCurrItemID(),FindData);
		FText FinalText = FindData.Name;
		return FText::Format(NeonL10N::GetCodeText("Skill_type_UltimateChargeItem"),FinalText);
	}
}