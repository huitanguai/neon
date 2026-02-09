namespace ScriptAbilityLogicHelperControllerComponent
{
	UFUNCTION(BlueprintCallable)
	UNeonScriptAbilityLogicHelperControllerComponent FindScriptAbilityLogicHelperControllerComponent(AActor Actor)
	{
		if (Actor.IsValid_())
		{
			ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(Actor);
			if (LyraCharacter.IsValid_())
			{
				ALyraPlayerController LyraPlayerController = LyraCharacter.GetLyraPlayerController();
				return IsValid(LyraPlayerController) ? LyraPlayerController.GetComponentByClass(UNeonScriptAbilityLogicHelperControllerComponent) : nullptr;
			}
		}
		return nullptr;
	}
}

struct FCandidateTarget
{
	AActor Actor;
	float Priority;

	int opCmp(const FCandidateTarget& Other) const
	{
		if (Priority < Other.Priority)
			return -1;
		else if (Priority > Other.Priority)
			return 1;
		else
			return 0;
	}
};

class UNeonScriptAbilityLogicHelperControllerComponent : UNeonAbilityLogicHelperControllerComponent
{
// #region REGION Base
	access Internal = private;

	UPROPERTY(BlueprintReadOnly)
	ALyraCharacter OwningCharacter;

	UPROPERTY(BlueprintReadOnly)
	ALyraPlayerController OwningPlayerController;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	UNeonScriptAbilityLogicConfig LogicConfig;

	access:Internal
	FGameplayMessageListenerHandle PawnReadyHandle;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (OwningPlayerController.IsValid_())
		{
			InitializeSubsystems();
		}
		else
		{
			PawnReadyHandle = UGameplayMessageSubsystem::Get().RegisterListener(
				GameplayTags::MessageTag_Ability_PawnReady,
				this,
				n"HandlePawnReady",
				FNeonMessageWithController()
			);
		}
	}

	// 初始化子系统
	access:Internal
	void InitializeSubsystems()
	{
		if (ensure(LogicConfig != nullptr))
		{
			LaserBeginPlay();
			ElecFenceBeginPlay();
			AutoHomingBeginPlay();
			HellFireBeginPlay();
		}
	}

	// Pawn已经准备就绪
	access:Internal
	UFUNCTION()
	void HandlePawnReady(FGameplayTag ActualTag, FNeonMessageWithController EventData)
	{
		if (EventData.PlayerController == OwningPlayerController)
		{
			InitializeSubsystems();
			UGameplayMessageSubsystem::Get().UnregisterListener(PawnReadyHandle);
		}
	}

	// OnPossessedPawnChanged才会获取到OwningCharacter, 所有的BeginPlay最好在这调用否则无法拿到OwningCharacter
	UFUNCTION(BlueprintOverride)
	void OnPossessedPawnChanged(APawn OldPawn, APawn NewPawn)
	{
		if (NewPawn.IsValid_())
		{
			OwningCharacter = Cast<ALyraCharacter>(NewPawn);
			OwningPlayerController = Cast<ALyraPlayerController>(GetOwner());

			FNeonMessageWithController EventData;
			EventData.Channel = GameplayTags::MessageTag_Ability_PawnReady;
			EventData.PlayerController = OwningPlayerController;
			UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::MessageTag_Ability_PawnReady, EventData);
		}
	}

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		LaserEndPlay(EndPlayReason);
		ElecFenceEndPlay(EndPlayReason);
		AutoHomingEndPlay(EndPlayReason);
		HellFireEndPlay(EndPlayReason);
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		//LaserTick(DeltaSeconds);
		//ElecFenceTick(DeltaSeconds);
		//AutoHomingTick(DeltaSeconds);
		//HellFireTick(DeltaSeconds);
		BombardCommandCenterTick(DeltaSeconds);
	}

	// 控件组件
	UPROPERTY()
	UWidgetComponent SkillWidgetComp;

	// 创建控件组件
	private void CreateWidgetComponent(TSubclassOf<UUserWidget> WidgetClass, FVector2D RenderScale, FVector2D RenderTranslation)
	{
		// 创建控件组件
		SkillWidgetComp = OwningCharacter.GetOrCreateComponent(UWidgetComponent);
		if (IsValid(SkillWidgetComp))
		{
			// 设置参数
			SkillWidgetComp.SetWidgetSpace(EWidgetSpace::Screen);

			// 创建3D Widget
			auto UserWidget = WidgetBlueprint::CreateWidget(WidgetClass, OwningCharacter.GetLyraPlayerController());
			UserWidget.SetRenderScale(RenderScale);
			UserWidget.SetRenderTranslation(RenderTranslation);

			// 挂载到Mesh
			SkillWidgetComp.SetWidget(UserWidget);
			SkillWidgetComp.AttachToComponent(OwningCharacter.Mesh, n"hand_rSocket");
		}
	}

	// 移除控件组件
	UFUNCTION(BlueprintCallable)
	void RemoveWidgetComponent()
	{
		if (IsValid(SkillWidgetComp))
		{
			SkillWidgetComp.DestroyComponent();
			SkillWidgetComp = nullptr;
		}
	}
// #endregion Base

// #region REGION Laser
	UFUNCTION(BlueprintEvent, DisplayName = "LaserBeginPlay")
	void LaserReceiveBeginPlay()
	{
	}

	private void LaserBeginPlay()
	{
		LaserReceiveBeginPlay();
	}

	UFUNCTION(BlueprintEvent, DisplayName = "LaserEndPlay")
	void LaserReceiveEndPlay(EEndPlayReason EndPlayReason)
	{
	}

	private void LaserEndPlay(EEndPlayReason EndPlayReason)
	{
		LaserReceiveEndPlay(EndPlayReason);
		RemoveWidgetComponent();
	}

	UFUNCTION(BlueprintEvent, DisplayName = "LaserTick")
	void LaserReceiveTick(float DeltaSeconds)
	{
	}

	private void LaserTick(float DeltaSeconds)
	{
		LaserReceiveTick(DeltaSeconds);
	}

	FGameplayMessageListenerHandle LaserEquipHandle;
	bool bIsLaserEquip = false;

	// 监听激光相关事件
	void ListenLaserMessage()
	{
		LaserEquipHandle = UGameplayMessageSubsystem::Get().RegisterListener(
			LogicConfig.LaserEquipTag,
			this,
			n"HandleLaserEquipEvent",
			FNeonMessageWithBool()
		);
	}

	// 处理激光技能装载逻辑
	UFUNCTION()
	void HandleLaserEquipEvent(FGameplayTag ActualTag, FNeonMessageWithBool EventData)
	{
		//
		if (IsValid(EventData.Instigator) && EventData.Instigator == OwningCharacter)
		{
			if (EventData.bFlag && !bIsLaserEquip)
			{
				// 装备逻辑
				bIsLaserEquip = true;
			}
			else if (!EventData.bFlag && bIsLaserEquip)
			{
				// 卸载逻辑
				bIsLaserEquip = false;
			}
		}
	}

	// 激光大招3DUI
	UFUNCTION(BlueprintCallable)
	void RegisterLaserWidgetComp()
	{
		CreateWidgetComponent(LogicConfig.LaserWidgetClass, LogicConfig.LaserWidgetRenderScale, LogicConfig.LaserWidgetRenderTranslation);
	}

// #endregion Laser

// #region REGION ElecFence
	// 是否已装备电网技能
	bool bEquippedElecFence = false;

	// 是否已完成技能释放
	bool bHasCompleted = false;

	// 标点最大半径
	float MaxMarkRadius = 5000.0f;

	// 预瞄特效
	UPROPERTY()
	UNiagaraComponent PreAimingNC;

	// 电塔预览特效
	UPROPERTY()
	TArray<UNiagaraComponent> ElecTowersNC;

	UFUNCTION(BlueprintEvent, DisplayName = "ElecFenceBeginPlay")
	void ElecFenceReceiveBeginPlay()
	{
	}

	private void ElecFenceBeginPlay()
	{
		if (IsValid(OwningCharacter) && OwningCharacter.IsLocallyControlled())
		{
			ElecFenceReceiveBeginPlay();
			CleanMarkerEffect();
		}
	}

	UFUNCTION(BlueprintEvent, DisplayName = "ElecFenceEndPlay")
	void ElecFencerReceiveEndPlay(EEndPlayReason EndPlayReason)
	{
	}

	private void ElecFenceEndPlay(EEndPlayReason EndPlayReason)
	{
		if (IsValid(OwningCharacter) && OwningCharacter.IsLocallyControlled())
		{
			ElecFencerReceiveEndPlay(EndPlayReason);
			CleanMarkerEffect();
			RemoveWidgetComponent();
		}
	}

	private void ElecFenceTick(float DeltaSeconds)
	{
		// 仅在装备后执行后续逻辑
		if (bEquippedElecFence && IsValid(OwningCharacter) && OwningCharacter.IsLocallyControlled())
		{
			if (!bHasCompleted)
			{
				// 刷新预瞄落点(旋转的圆圈)逻辑
				UpdatePreAimingPosition();
			}

			// 刷新落地标记朝向
			UpdateMarkerEffectRotation();
		}
	}

	// 装备电网技能的处理函数
	UFUNCTION(BlueprintCallable)
	void OnElecFenceEquipMessage(FNeonMessageWithBool PayLoad)
	{
		if (PayLoad.Instigator == OwningCharacter)
		{
			bEquippedElecFence = PayLoad.bFlag;
			if (bEquippedElecFence)
			{
				OnEquippedElecFence();
			}
			else
			{
				OnUnequippedElecFence();
			}
		}
	}

	// 装备
	private void OnEquippedElecFence()
	{
		bHasCompleted = false;
		LoadAysncEffectAsset(LogicConfig.PreAimingEffect);

		// 加载预瞄准资产
		PreAimingNC = Niagara::SpawnSystemAtLocation(LogicConfig.PreAimingEffect.Get(), FVector::ZeroVector, FRotator::ZeroRotator, LogicConfig.PreAimingScale);
		// 设置旋转
		if (IsValid(PreAimingNC))
		{
			PreAimingNC.SetFloatParameter(n"Rotate", LogicConfig.PreAimingRotateRate);
			PreAimingNC.SetVisibility(false);
		}

		// 加载软引用资产
		LoadAysncEffectAsset(LogicConfig.EleTowerAEffect);
		LoadAysncEffectAsset(LogicConfig.EleTowerBEffect);
		LoadAysncEffectAsset(LogicConfig.EleTowerCEffect);
		LoadAysncSoundAsset(LogicConfig.RequestAudio);
		LoadAysncSoundAsset(LogicConfig.RespondAudio);

		// 清理上一次的特效
		CleanMarkerEffect();

		// 装载控件组件
		CreateWidgetComponent(LogicConfig.ElecWidgetClass, LogicConfig.ElecWidgetRenderScale, LogicConfig.ElecWidgetRenderTranslation);
	}

	// 卸载
	private void OnUnequippedElecFence()
	{
		// 销毁特效
		if (IsValid(PreAimingNC))
		{
			PreAimingNC.Deactivate();
			PreAimingNC.SetVisibility(false);
			PreAimingNC.DestroyComponent();
		}

		// 如果信标没放满, 则销毁特效
		if (ElecTowersNC.Num() <= 2)
		{
			CleanMarkerEffect();
		}

		// 销毁UI
		if (IsValid(SkillWidgetComp))
		{
			SkillWidgetComp.SetWidget(nullptr);
		}
	}

	// 更新预瞄落点位置
	private void UpdatePreAimingPosition()
	{
		if (IsValid(PreAimingNC))
		{
			FVector ImpactPoint = FVector::ZeroVector;
			bool bHitPawn = false;
			bool bHitLegal = false;
			// 判断屏幕准星位置是否合法
			bool bBlockingHit = NeonAbilitySystem::CheckReticleTarget(OwningCharacter, LogicConfig.ElecFenceRegistryId, ImpactPoint, bHitLegal, bHitPawn);
			if (bBlockingHit && !bHasCompleted)
			{
				PreAimingNC.SetVisibility(true);
				FVector Position = ImpactPoint + LogicConfig.VerticalOffset;
				PreAimingNC.SetWorldLocation(Position);

				// 更新预瞄特效颜色 YK: 易雨想要红色常驻, 而且更亮， R=5
				// UpdatePreAimingColor(bHitLegal);

				// 更新预瞄特性透明度
				UpdatePreAimingOpacity(bHitPawn);
			}
			else
			{
				// 完全没有碰撞, 隐藏预瞄特效
				PreAimingNC.SetVisibility(false);
			}
		}
		else
		{
			PreAimingNC = Niagara::SpawnSystemAtLocation(LogicConfig.PreAimingEffect.Get(), FVector::ZeroVector, FRotator::ZeroRotator, LogicConfig.PreAimingScale);
		}
	}

	// 更新预瞄落点特效颜色
	private void UpdatePreAimingColor(bool bDoubleCheck)
	{
		if (!bDoubleCheck)
		{
			PreAimingNC.SetColorParameter(n"Color", FLinearColor::Red);
		}
		else
		{
			PreAimingNC.SetColorParameter(n"Color", FLinearColor::White);
		}
	}

	// 更新预瞄落点特效透明度
	private void UpdatePreAimingOpacity(bool bHitPawn)
	{
		if (bHitPawn)
		{
			// 射线途径pawn, 设置透明度
			PreAimingNC.SetFloatParameter(n"Opacity", LogicConfig.PreAimingOpacity);
		}
		else
		{
			PreAimingNC.SetFloatParameter(n"Opacity", 1.0f);
		}
	}

	// 更新预瞄特效朝向, 始终面向屏幕
	private void UpdateMarkerEffectRotation()
	{
		APlayerCameraManager PlayerCameraManager = Gameplay::GetPlayerCameraManager(0);
		if (IsValid(PlayerCameraManager))
		{
			FRotator FaceFront = FRotator::ZeroRotator;
			FaceFront.Yaw = PlayerCameraManager.GetCameraRotation().Yaw + 90.0f;
			for (auto ElecMarker : ElecTowersNC)
			{
				if (IsValid(ElecMarker))
				{
					ElecMarker.SetWorldRotation(FaceFront);
				}
			}
		}
	}

	// 初始化电网信标配置
	UFUNCTION(BlueprintCallable)
	void InitElecBeaconConfig(float InMaxMarkRadius)
	{
		MaxMarkRadius = InMaxMarkRadius;
	}

	UFUNCTION(BlueprintCallable)
	void OnMissileLaunch(const FMissileLaunchEvent& LaunchEvent)
	{
		// 电塔发射
		if (LaunchEvent.MissileStage == ENeonMissileStage::Launch && LaunchEvent.MissileIndex == 1)
		{
			AkGameplay::PostEvent(LogicConfig.RespondAudio.Get(), OwningCharacter, 0, FOnAkPostEventCallback());
		}

		// 电塔落地
		if (LaunchEvent.MissileStage == ENeonMissileStage::Complete)
		{
			UpdateMarkerEffect(false, FVector::ZeroVector, LaunchEvent.MissileIndex);
		}
	}

	// 更新电塔预瞄特效
	UFUNCTION(BlueprintCallable)
	void UpdateMarkerEffect(bool bInit, FVector Position, int32 MissileIndex)
	{
		if (bInit)
		{
			int32 Index = ElecTowersNC.Num();
			UNiagaraSystem EffectTemplate;
			switch (Index)
			{
				case 0:
					EffectTemplate = LogicConfig.EleTowerAEffect.Get();
					break;
				case 1:
					EffectTemplate = LogicConfig.EleTowerBEffect.Get();
					break;
				case 2:
					EffectTemplate = LogicConfig.EleTowerCEffect.Get();
					bHasCompleted = true;
					break;
				default:
					break;
			}

			// 生成特效
			UNiagaraComponent ElecTowerNC = Niagara::SpawnSystemAtLocation(EffectTemplate, Position + FVector(0.0f, 0.0f, 50.0f), FRotator(0.0f, 90.0f, 0.0f));
			ElecTowersNC.AddUnique(ElecTowerNC);

			if (bHasCompleted /* && PreAimingNC.IsValid_() */)
			{
				// 如果是最后一个预瞄特效, 则隐藏预瞄落点
				if(IsValid(PreAimingNC))
				{
					PreAimingNC.SetVisibility(false);
				}
				AkGameplay::PostEvent(LogicConfig.RequestAudio.Get(), OwningCharacter, 0, FOnAkPostEventCallback());
			}
		}
		else
		{
			if (ElecTowersNC.IsValidIndex(MissileIndex))
			{
				auto ElecTowerEffct = ElecTowersNC[MissileIndex];
				ElecTowerEffct.Deactivate();
				ElecTowerEffct.SetVisibility(false);
			}
		}
	}

	// 异步加载特效资产
	void LoadAysncEffectAsset(TSoftObjectPtr<UNiagaraSystem> Effect)
	{
		if (!(Effect.IsNull()))
		{
			if (Effect.IsPending())
			{
				Effect.LoadAsync(FOnSoftObjectLoaded());
			}
		}
	}

	// 异步加载音频资产
	void LoadAysncSoundAsset(TSoftObjectPtr<UAkAudioEvent> AkEvent)
	{
		if (!(AkEvent.IsNull()))
		{
			if (AkEvent.IsPending())
			{
				AkEvent.LoadAsync(FOnSoftObjectLoaded());
			}
		}
	}

	// 清理标记特效
	private void CleanMarkerEffect()
	{
		// 清理上一次的特效
		for (auto Effect : ElecTowersNC)
		{
			if (IsValid(Effect))
			{
				Effect.Deactivate();
				Effect.SetVisibility(false);
				Effect.DestroyComponent();
			}
		}
		ElecTowersNC.Empty();
	}
// #endregion ElecFence

// #region AutoHoming
	UFUNCTION(BlueprintEvent, DisplayName = "AutoHomingBeginPlay")
	void ReceiveAutoHomingPlay()
	{
	}

	private void AutoHomingBeginPlay()
	{
		ReceiveAutoHomingPlay();
	}

	private void AutoHomingEndPlay(EEndPlayReason EndPlayReason)
	{
		ReceiveAutoHomingEndPlay(EndPlayReason);
	}

	UFUNCTION(BlueprintEvent, DisplayName = "AutoHomingEndPlay")
	void ReceiveAutoHomingEndPlay(EEndPlayReason EndPlayReason)
	{
	}

	private void AutoHomingTick(float DeltaTime)
	{
		ReceiveAutoHomingTick(DeltaTime);
	}

	UFUNCTION(BlueprintEvent, DisplayName = "AutoHomingTick")
	void ReceiveAutoHomingTick(float DeltaTime)
	{
	}
// #endregion AutoHoming

// #region REGION HellFire
	UFUNCTION(BlueprintEvent, DisplayName = "HellFireBeginPlay")
	void ReceiveHellFirePlay()
	{
	}

	private void HellFireBeginPlay()
	{
		ReceiveHellFirePlay();
	}

	UFUNCTION(BlueprintEvent, DisplayName = "HellFireEndPlay")
	void ReceiveHellFireEndPlay(EEndPlayReason EndPlayReason)
	{
	}

	private void HellFireEndPlay(EEndPlayReason EndPlayReason)
	{
		ReceiveHellFireEndPlay(EndPlayReason);
	}

	UFUNCTION(BlueprintEvent, DisplayName = "HellFireTick")
	void ReceiveHellFireTick(float DeltaTime)
	{
	}

	private void HellFireTick(float DeltaTime)
	{
		ReceiveHellFireTick(DeltaTime);
	}

	// 激光大招3DUI
	UFUNCTION(BlueprintCallable)
	void RegisterHellFireWidgetComp()
	{
		CreateWidgetComponent(LogicConfig.HellfireWidgetClass, LogicConfig.HellfireWidgetRenderScale, LogicConfig.HellfireWidgetRenderTranslation);
	}
// #endregion HellFire

// #region REGION Mark
	FGameplayMessageListenerHandle MarkProjectileMessageHandle;
	FGameplayTagContainer AbilityTags;
	bool bRegistered = false;
	EGameplayCooldownReductionType CDReductionType = EGameplayCooldownReductionType::PercentOfTotal;
	float MarkDuration = 10.f;
	FTimerHandle AbilityDurationHandle;
	ANeonAICharacter AICharacter;
	UXiaoYuAbilityConfig AbilityConfig;

	// TODO Yanke
	void InitializeMarkAbility(UXiaoYuAbilityConfig InAbilityConfig, FGameplayTagContainer InAbilityTags)
	{
		if (IsValid(AICharacter))
		{
			AICharacter.OnCharacterDeath.Unbind(this, n"OnTargetDead");
			AICharacter = nullptr;
		}

		if (!bRegistered)
		{
			AbilityConfig = InAbilityConfig;
			AbilityTags = InAbilityTags;

			if (AbilityConfig.MarkConfig.ProjectileMessageTag.IsValid())
			{
				MarkProjectileMessageHandle = UGameplayMessageSubsystem::Get().RegisterListener(
					AbilityConfig.MarkConfig.ProjectileMessageTag,
					this,
					n"OnReceiveProjectileMessage",
					FNeonProjectileMessage()
				);
			}
			bRegistered = true;
		}
	}

	void UninitializeMarkAbility()
	{
		MarkProjectileMessageHandle.Unregister();
	}

	// 服务器监听，开始降低CD
	UFUNCTION()
	void OnReceiveProjectileMessage(FGameplayTag Channel, FNeonProjectileMessage InMessage)
	{
		if (InMessage.OwnerPC == OwningPlayerController)
		{
			AICharacter = Cast<ANeonAICharacter>(InMessage.Hit.GetActor());

			if (IsValid(AICharacter) && AICharacter.GetRoleType() == ERoleType::Monster)
			{
				AICharacter.OnCharacterDeath.AddUFunction(this, n"OnTargetDead");
				AbilityDurationHandle = System::SetTimerByName(this, n"OnMarkEnd", MarkDuration, false);

				auto Pawn = OwningPlayerController.GetControlledPawn();
				if (IsValid(Pawn))
				{
					if (IsValid(AbilityConfig.Voice_MarkHit) && OwningPlayerController.IsLocalController())
					{
						// AkGameplay::PostEvent(AbilityConfig.Voice_MarkHit, Pawn, 0);
						auto ScanComponent = Cast<UScanComponent_AS>(NeonScan::GetScanComponent(Pawn));

						if (IsValid(ScanComponent))
						{
							auto Character = Cast<ACharacter>(Pawn);
							TArray<FName> BoneNames;
							BoneNames.Add(NAME_None);
							ScanComponent.BeforeLaunch(Character, BoneNames, nullptr, AbilityConfig.Voice_MarkHit);
						}
					}
					auto Components = LyraSystem::FindComponentsByClass(Pawn, UScanComponent_AS);
					if (Components.Num() > 0)
					{
						auto ScanComp = Components[0];
						ScanComp.SetMarkedTarget(AICharacter);
					}
				}
			}
			// 没有打中怪物
			else
			{
				ReduceCooldown();
			}
		}
	}

	void ReduceCooldown()
	{

		NeonAbilitySystem::ReduceCooldownWithMatchingTag(OwningPlayerController, AbilityTags.First(), AbilityConfig.MarkConfig.SkillCDReductionTag, AbilityConfig.MarkConfig.SkillReductionRatio, CDReductionType);
	}

	UFUNCTION()
	void OnTargetDead(ACharacter DeadCharacter)
	{
		ReduceCooldown();
		System::ClearAndInvalidateTimerHandle(AbilityDurationHandle);

		// TODO Yanke Refactor
		auto Pawn = OwningPlayerController.GetControlledPawn();
		if (IsValid(Pawn))
		{
			if (IsValid(AbilityConfig.Voice_MarkCharacterDeath) && OwningPlayerController.IsLocalController())
			{
				AkGameplay::PostEvent(AbilityConfig.Voice_MarkCharacterDeath, Pawn, 0);
			}
		}
		OnMarkEnd();
	}

	UFUNCTION()
	void OnMarkEnd()
	{
		AICharacter.OnCharacterDeath.Unbind(this, n"OnTargetDead");
		AICharacter = nullptr;

		auto Pawn = OwningPlayerController.GetControlledPawn();
		if (IsValid(Pawn))
		{
			auto Components = LyraSystem::FindComponentsByClass(Pawn, UScanComponent_AS);
			if (Components.Num() > 0)
			{
				auto ScanComp = Components[0];
				ScanComp.SetMarkedTarget(nullptr);
			}
		}
	}
// #endregion Mark

// #region REGION ChargeAbility
	// 充能次数改变 只有服务器会广播 所以需要ClientRPC
	// 初始化的时候客户端会广播, 但是也只是初始化的时候会, 后续变化都是服务器广播
	UFUNCTION(BlueprintOverride)
	void BroadcastChargeCountChange(FGameplayTag ChargeChangedMessageTag, const int32 NewCount)
	{
		ClientBroadcastChargeCountChange(ChargeChangedMessageTag, NewCount);
	}

	UFUNCTION(Client)
	void ClientBroadcastChargeCountChange(FGameplayTag ChargeChangedMessageTag, const int32 NewCount)
	{
		// 充能次数改变(UI监听)
		FNeonAbilityChargeChangedMessage EventData;
		EventData.NewChargeCount = NewCount;

		UGameplayMessageSubsystem::Get().BroadcastMessage(ChargeChangedMessageTag, EventData);
	}

	// 充能恢复UI通知同上 只有初始化的时候客户端会广播, 后续变化都是服务器广播
	UFUNCTION(BlueprintOverride)
	void BroadcastRechargeDuration(FGameplayTag RechargeDurationMessageTag, const float Duration, const float ElapsedTime)
	{
		ClientBroadcastRechargeDuration(RechargeDurationMessageTag, Duration, ElapsedTime);
	}

	UFUNCTION(Client)
	void ClientBroadcastRechargeDuration(FGameplayTag RechargeDurationMessageTag, const float Duration, const float ElapsedTime)
	{
		FLyraInteractionDurationMessage DurationMessage;
		DurationMessage.Duration = Duration;
		DurationMessage.ElapsedTime = ElapsedTime;
		UGameplayMessageSubsystem::Get().BroadcastMessage(RechargeDurationMessageTag, DurationMessage);
	}
// #endregion ChargeAbility

// #region REGION Q1轰炸信标
	UAbilityConfig1004 AbilityConfig1004;
	// 轰炸总时间定时器
	FTimerHandle TotalDurationTimerHandle;
	// 下一轮齐射开启的定时器句柄 (3-6s 间隔)
	FTimerHandle NextVolleyTimerHandle;
	// 齐射内单发间隔定时器句柄 (0.4s 间隔)
	FTimerHandle InterShotTimerHandle;
	// 用于追踪当前这一轮齐射射出了第几发 (0, 1, 2)
	int32 CurrentVolleyShotCount = 0;
	// 缓存指挥中心引用
	ANeonCommandCenterAS CommandCenter;
	// 缓存火车引用 
	ANeonTrainBase TranCar;
	// 锁定特效 地面的贴花粒子
	UNiagaraComponent LockingNC_Decal;
	// 锁定特效 空中的粒子
	UNiagaraComponent LockingNC_Air;
	// 是否正在轰炸中
	bool bIsActiveBombarding = false;

	void Set1004Config(UAbilityConfig1004 InAbilityConfig1004)
	{
		AbilityConfig1004 = InAbilityConfig1004;
	}

	void Set1004CC(ANeonCommandCenterAS InCommandCenter)
	{
		CommandCenter = InCommandCenter;
	}

	access:Internal
	void BombardCommandCenterTick(float DeltaSeconds)
	{
		UpdateLockingNC();
	}

	void StartExecuteBombardment(UAbilityConfig1004 InAbilityConfig1004)
	{
		bIsActiveBombarding = true;
		AbilityConfig1004 = InAbilityConfig1004;
		UNeonCommandCenterSubsystem CCSubsystem = UNeonCommandCenterSubsystem::Get();
        CommandCenter = Cast<ANeonCommandCenterAS>(CCSubsystem.GetActiveCommandCenter(OwningCharacter));
		GlobalFunctionLibrary::CacheTrainActor(TranCar);
		// 轰炸持续30s结束 客户端和服务器都需要开启定时器定时器 通知GA结束技能
		float Duration = AbilityConfig1004.TotalActiveDuration > 0.f ? AbilityConfig1004.TotalActiveDuration : 30.0f;
		TotalDurationTimerHandle = System::SetTimer(this, f"StopBombardment", Duration, false);
		// 监听指挥中枢状态变化
		BindCommandCenterEvents();
		// 设置轰炸特效
		SetBombardPreviewEffect();
		// 生成天线特效
		SpawnAntennaEffect();

		// 仅服务器执行轰炸逻辑
		if (Neon::IsDedicatedServerOrStandalone(OwningCharacter))
		{
			// 安排第一轮齐射轰炸
			ScheduleNextVolley(0.1f);
		}
	}

	void BindCommandCenterEvents()
    {
        UNeonCommandCenterSubsystem CommandCenterSubsystem = UNeonCommandCenterSubsystem::Get();
        if (CommandCenterSubsystem.IsValid_())
        {
            CommandCenterSubsystem.OnCommandCenterActive.AddUFunction(this, n"OnCommandCenterActive");
        }
    }

	UFUNCTION()
	void OnCommandCenterActive(ANeonCommandCenter CC, bool bIsActive)
	{
		// 指挥中心被摧毁或失去激活状态，立即停止轰炸
		if (!bIsActive && bIsActiveBombarding)
		{
			StopBombardment();
		}
	}

	access:Internal
	void SetBombardPreviewEffect()
	{
		if (CommandCenter.IsValid_() && Neon::IsDedicatedServerOrStandalone(this))
		{
			CommandCenter.SetBombardCommandCenterPreviewEffect();
		}
	}

	access:Internal
	UFUNCTION()
	void ScheduleNextVolley(float Delay = -0.1f)
	{
		float ActualDelay = Delay;
		if (Delay < 0.f)
		{
			ActualDelay = Math::RandRange(AbilityConfig1004.MinVolleyInterval, AbilityConfig1004.MaxVolleyInterval);
		}
		NextVolleyTimerHandle = System::SetTimer(this, f"ExecuteBombardmentVolley", ActualDelay, false);
	}

	/*
	 * 单轮齐射轰炸入口
	 */
	access:Internal
	UFUNCTION()
	void ExecuteBombardmentVolley()
	{
		CurrentVolleyShotCount = 0;
		// 立即发射第一发
		FireSingleBombardmentShot();
	}

	/*
	 * 执行实际的发射逻辑，并处理 0.4s 的内循环或跳转到下一轮调度
	 */
	access:Internal
	UFUNCTION()
	void FireSingleBombardmentShot()
	{
		if (CommandCenter.IsValid_())
		{
			AActor OutTarget;
			GetTargetInAnnulus(CommandCenter.GetActorLocation(), OutTarget);

			// 如果找到目标，则执行发射逻辑；如果没找到，跳过发射，但继续走下面的调度流程。
			if (OutTarget.IsValid_())
			{
				// 轰炸优先级最高的目标
				AActor TargetActor = OutTarget;
				FVector SpawnLoc = TranCar.GetTrainHead().GetActorLocation() + AbilityConfig1004.SpawnOffset;
				FVector TargetLoc = Neon::GetAIPawnCenterPoint(TargetActor);
				FVector IdealDirVector = (TargetLoc - SpawnLoc).GetSafeNormal();
				FRotator FinalSpawnRot = IdealDirVector.GetSafeNormal().Rotation();

				float RandomOffsetX = Math::RandRange(-AbilityConfig1004.HomingLocOffsetX, AbilityConfig1004.HomingLocOffsetX);
				float RandomOffsetY = Math::RandRange(-AbilityConfig1004.HomingLocOffsetY, AbilityConfig1004.HomingLocOffsetY);
				FVector RandomOffset = FVector(RandomOffsetX, RandomOffsetY, 0.f);

				FProjectileLaunchParams LaunchParams;
				TArray<FProjectileLaunchDiffParams> ThisBatch;
				LaunchParams.SpawnTransform.SetLocation(SpawnLoc);
				LaunchParams.SpawnTransform.SetRotation(FinalSpawnRot.Quaternion());
				LaunchParams.RegistryId = AbilityConfig1004.RegistryId;
				LaunchParams.HomingLocation = TargetLoc;
				LaunchParams.LocalAimOffset = RandomOffset;

				RangeFunctionLibrary::LaunchProjectilesBatch(
					OwningPlayerController.GetControlledPawn(),
					LaunchParams,
					ThisBatch
				);
			}
		}

		CurrentVolleyShotCount++;
		if (CurrentVolleyShotCount < AbilityConfig1004.ShotsPerVolley)
		{
			// A. 如果这一轮还没打满 3 发：
			// 设置一个 0.4秒 的短定时器，回调自身以发射下一发
			InterShotTimerHandle = System::SetTimer(this, f"FireSingleBombardmentShot", AbilityConfig1004.ShotInterval, false);
		}
		else
		{
			// B. 如果这一轮 3 发已经全部打完：
			// 调度下一轮
			ScheduleNextVolley();
		}
	}

	/*
	 * 更新锁定特效位置
	 */
	access:Internal
	void UpdateLockingNC()
	{
		if (!bIsActiveBombarding) return;
		if (Neon::IsClientOrStandalone(OwningPlayerController))
		{
			if (!CommandCenter.IsValid_()) return;
			AActor OutTarget;
			GetTargetInAnnulus(CommandCenter.GetActorLocation(), OutTarget);
			SetLockingNiagaraVisible(OutTarget.IsValid_());
			// 没有目标则不显示特效
			if (!OutTarget.IsValid_()) return;

			USkinnedMeshComponent MeshComp = Cast<USkinnedMeshComponent>(OutTarget.GetComponentByClass(USkinnedMeshComponent));
			if (!MeshComp.IsValid_()) return;
			FTransform RootBoneTransform = MeshComp.GetBoneTransform(n"root");
			if (LockingNC_Decal == nullptr)
			{
				LockingNC_Decal = Niagara::SpawnSystemAtLocation(
					AbilityConfig1004.LockingDecalNiagara,
					RootBoneTransform.GetLocation(),
					RootBoneTransform.GetRotation().Rotator(),
				);
			}
			else
			{
				LockingNC_Decal.SetWorldLocationAndRotation(
					RootBoneTransform.GetLocation(),
					RootBoneTransform.GetRotation().Rotator()
				);
			}

			FTransform HeadBoneTransform = MeshComp.GetBoneTransform(n"head");
			if (LockingNC_Air == nullptr)
			{
				LockingNC_Air = Niagara::SpawnSystemAtLocation(
					AbilityConfig1004.LockingAirNiagara,
					HeadBoneTransform.GetLocation(),
					FRotator::ZeroRotator,
				);
			}
			else
			{
				LockingNC_Air.SetWorldLocationAndRotation(
					HeadBoneTransform.GetLocation(),
					FRotator::ZeroRotator
				);
			}

			UpdateLockingNiagara(MeshComp);

			if (AbilityConfig1004.bDrawDebug)
			{
				System::DrawDebugSphere(RootBoneTransform.GetLocation(), 100.f, 12, FLinearColor::Yellow, 0.2f);
			}
		}
	}

	access:Internal
	void ClearNiagaraEffect()
	{
		if (LockingNC_Decal != nullptr)
		{
			LockingNC_Decal.DestroyComponent();
			LockingNC_Decal = nullptr;
		}

		if (LockingNC_Air != nullptr)
		{
			LockingNC_Air.DestroyComponent();
			LockingNC_Air = nullptr;
		}
	}

	access:Internal
	void ResetDefaultPreviewEffect()
	{
		if (CommandCenter.IsValid_() && Neon::IsDedicatedServerOrStandalone(this))
		{
			CommandCenter.SetDefaultPreviewEffect();
		}
	}

	/*
	 * 技能结束出口：清理状态
	 */
    UFUNCTION()
	void StopBombardment()
	{
		bIsActiveBombarding = false;
		CurrentVolleyShotCount = 0;
		// 销毁特效
		ClearNiagaraEffect();
		ResetDefaultPreviewEffect();
		// 【关键修复】技能结束时，必须清除所有可能还在等待的定时器
		// 否则在技能结束后，轰炸可能还会继续几秒
		System::ClearAndInvalidateTimerHandle(TotalDurationTimerHandle);
		System::ClearAndInvalidateTimerHandle(NextVolleyTimerHandle);
		System::ClearAndInvalidateTimerHandle(InterShotTimerHandle);
	}

	access:Internal
    void GetTargetInAnnulus(FVector CommandCenterLocation, AActor& OutTarget)
	{
		TArray<AActor> OutSortedTargets;
		FVector BoxExtents = FVector(AbilityConfig1004.TargetOuterRadius, AbilityConfig1004.TargetOuterRadius, AbilityConfig1004.TargetOuterRadius);
		TArray<EObjectTypeQuery> ObjectTypes;
		ObjectTypes.AddUnique(EObjectTypeQuery::Pawn);
		ObjectTypes.AddUnique(EObjectTypeQuery::NeonAIPawn);
		ObjectTypes.AddUnique(EObjectTypeQuery::NeonHugeAIPawn);
		TArray<AActor> PotentialActors;
		bool bOverlapped = GlobalFunctionLibrary::GetActorsInOrientedBox(
			PotentialActors,
			ObjectTypes,
			CommandCenterLocation,
			BoxExtents,
			FRotator::ZeroRotator,
			TArray<AActor>(),
			AbilityConfig1004.bDrawDebug
		);

		if (!bOverlapped)
		{
			return;
		}

		// 使用平方距离进行比较，避免开平方根，性能更好
		const float MinRadiusSq = AbilityConfig1004.TargetInnerRadius * AbilityConfig1004.TargetInnerRadius;

		TArray<FCandidateTarget> SortableCandidates;
		// 预分配内存以提高性能，最大可能数量就是 PotentialActors 的数量
		SortableCandidates.Reserve(PotentialActors.Num());

		for (AActor PotentialActor : PotentialActors)
		{
			if (!PotentialActor.IsValid_())
			{
				continue;
			}

			ANeonCharacterBase PotentialCharacter = Cast<ANeonCharacterBase>(PotentialActor);
			if (!PotentialCharacter.IsValid_() || !PotentialCharacter.IsAlive())
			{
				continue;
			}

			// 仅考虑怪物单位
			if (!Neon::IsMonster(PotentialCharacter))
			{
				continue;
			}

			ANeonAICharacter AIChar = Cast<ANeonAICharacter>(PotentialCharacter);
			// todo:针对飞行怪单独特殊处理, 后续用接口
			if (!AIChar.IsValid_() || AIChar.GetTypeID() == 3010501)
			{
				continue;
			}

			// 计算敌人到"指挥中枢"的平方距离
			float DistSqToCommandCenter = PotentialActor.GetActorLocation().DistSquared(CommandCenterLocation);

			// *核心逻辑*: 只有距离大于等于最小半径平方，才算在环形区域内
			if (DistSqToCommandCenter < MinRadiusSq)
			{
				continue;
			}

			FCandidateTarget Wrapper;
			Wrapper.Actor = PotentialActor;
			Wrapper.Priority = DistSqToCommandCenter;

			// 加入带排序列表
			SortableCandidates.AddUnique(Wrapper);
		}

		if (SortableCandidates.IsEmpty())
		{
			return;
		}
		// 根据距离指挥中枢的远近进行排序, 距离越近优先级越高
		SortableCandidates.Sort();

		OutSortedTargets.SetNum(SortableCandidates.Num());
		for (int i = 0; i < SortableCandidates.Num(); i++)
		{
			OutSortedTargets[i] = SortableCandidates[i].Actor;
		}

		if (AbilityConfig1004.bDrawDebug)
		{
			for (AActor TargetActor : OutSortedTargets)
			{
				// System::DrawDebugSphere(TargetActor.GetActorLocation(), 50.f, 12, FLinearColor::Green, 10.f);
			}
			// System::DrawDebugSphere(OutSortedTargets[0].GetActorLocation(), 50.f, 12, FLinearColor::Red, 10.f);
		}
		OutTarget = OutSortedTargets[0];
	}

	void SpawnAntennaEffect()
	{
		UNeonScriptAbilityLogicHelperPawnComponent PawnComp = ScriptAbilityLogicHelperPawnComponent::FindScriptAbilityLogicHelperPawnComponent(OwningCharacter);
		if (!PawnComp.IsValid_()) return;
		if (!OwningCharacter.IsValid_()) return;
		USkeletalMeshComponent SkeletalMesh = OwningCharacter.Mesh;
		if (!SkeletalMesh.IsValid_()) return;
		if (Neon::IsClient(this)) return;
		PawnComp.MulticastSpawnAntennaEffect(
			CommandCenter.GetActorLocation(),
			SkeletalMesh,
			AbilityConfig1004.AntennaEffect,
			AbilityConfig1004.AntennaEffectColor,
			AbilityConfig1004.AntennaEffectDuration
		);
	}

	access:Internal
	void SetLockingNiagaraVisible(bool bIsVisible)
	{
		if (LockingNC_Decal.IsValid_())
		{
			LockingNC_Decal.SetVisibility(bIsVisible);
		}
		if (LockingNC_Air.IsValid_())
		{
			LockingNC_Air.SetVisibility(bIsVisible);
		}
	}

	// 更新锁定特效大小和位置
	access:Internal
	void UpdateLockingNiagara(USkinnedMeshComponent MeshComp)
	{
		if (!LockingNC_Decal.IsValid_() || !MeshComp.IsValid_()) return;
		// 获取Mesh的Bounds
		FBoxSphereBounds Bounds = MeshComp.GetBounds();
		FVector BoxExtent = Bounds.BoxExtent;
		FVector Origin = Bounds.Origin;

		// 设置缩放参数
		LockingNC_Decal.SetVariableFloat(n"X_scale", BoxExtent.X * 2);
		LockingNC_Decal.SetVariableFloat(n"box_scale", BoxExtent.X * 2);
		// System::DrawDebugBox(Origin, BoxExtent, FLinearColor::Blue, FRotator::ZeroRotator, 2.f);
	}
// #endregion Q1轰炸信标
}
