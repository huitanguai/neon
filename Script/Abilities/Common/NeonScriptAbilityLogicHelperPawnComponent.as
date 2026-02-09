namespace ScriptAbilityLogicHelperPawnComponent
{
	UFUNCTION(BlueprintCallable)
	UNeonScriptAbilityLogicHelperPawnComponent FindScriptAbilityLogicHelperPawnComponent(AActor Actor)
	{
		if (Actor.IsValid_())
		{
			ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(Actor);
			if (LyraCharacter.IsValid_())
			{
				return LyraCharacter.GetComponentByClass(UNeonScriptAbilityLogicHelperPawnComponent);
			}
		}
		return nullptr;
	}
}

class UNeonScriptAbilityLogicHelperPawnComponent : UNeonAbilityLogicHelperPawnComponent
{
// #region REGION Base
    access Internal = private;

    UPROPERTY(BlueprintReadOnly)
	ALyraCharacter OwningCharacter;

    UFUNCTION(BlueprintOverride)
	void BeginPlay()
    {
        OwningCharacter = Cast<ALyraCharacter>(GetOwner());
    }

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		GhostTriggerTick(DeltaSeconds);
	}
// #endregion Base

// #region REGION Camouflage
	// 激活迷彩状态入口
	void ActivateCamouflage(ALyraCharacter Character, float FadeOutDuration)
	{	
		// 客户端先本地激活
		if (Neon::IsClientOrStandalone(Character))
		{
			ActivateCamouflageImpl(Character, FadeOutDuration);
		}

		// 服务器广播到其他客户端
		if (System::IsDedicatedServer())
		{
			MulticastActivateCamouflage(Character, FadeOutDuration);
		}
	}

	UFUNCTION(NetMulticast)
	void MulticastActivateCamouflage(ALyraCharacter Character, float FadeOutDuration)
	{
		// 主控客户端无需再激活一次, 它已经在本地激活
		if (Character.IsLocallyControlled())
			return;

		ActivateCamouflageImpl(Character, FadeOutDuration);
	}

	// 激活迷彩状态的实现函数
	void ActivateCamouflageImpl(ALyraCharacter Character, float FadeOutDuration)
	{
		// 服务器不需要执行该逻辑
		if (Neon::IsClientOrStandalone(Character))
		{
			UCharacterAppearanceComponent AppearanceComp = Character.GetComponentByClass(UCharacterAppearanceComponent);
			if (IsValid(AppearanceComp))
			{
				// 施加迷彩效果, 过渡时间为FadeOutDuration
				AppearanceComp.InitializeSkillMaterialOverride();
				AppearanceComp.StartFadeOutForSkillEffect(ESkillEffectStatus::Camouflage, FadeOutDuration);
			}
		}
	}

	// 解除迷彩状态入口
	void DeactivateCamouflage(ALyraCharacter Character, float FadeInDuration)
	{
		// 客户端先本地激活
		if (Neon::IsClientOrStandalone(Character))
		{
			DeactivateCamouflageImpl(Character, FadeInDuration);
		}

		// 服务器广播到其他客户端
		if (System::IsDedicatedServer())
		{
			MulticastDeactivateCamouflage(Character, FadeInDuration);
		}
	}

	UFUNCTION(NetMulticast)
	void MulticastDeactivateCamouflage(ALyraCharacter Character, float FadeInDuration)
	{
		// 主控客户端无需再解除一次, 它已经在本地解除
		if (Character.IsLocallyControlled())
			return;

		DeactivateCamouflageImpl(Character, FadeInDuration);
	}

	// 解除迷彩状态的实现函数
	void DeactivateCamouflageImpl(ALyraCharacter Character, float FadeInDuration)
	{
		// 服务器不需要执行该逻辑
		if (Neon::IsClientOrStandalone(Character))
		{
			UCharacterAppearanceComponent AppearanceComp = Character.GetComponentByClass(UCharacterAppearanceComponent);
			if (IsValid(AppearanceComp))
			{
				// 移除迷彩效果, 过渡时间为FadeInDuration
				AppearanceComp.StartFadeInForSkillEffect(FadeInDuration);
			}
		}
	}
// #endregion Camouflage

// #region REGION Invisible
	// 进入隐身入口
	void EnterInvisibilityState(ALyraCharacter Character, float FadeOutDuration)
	{
		// 客户端先本地执行
		if (Neon::IsClientOrStandalone(Character))
		{
			EnterInvisibilityStateImpl(Character, FadeOutDuration);
		}

		// 服务器广播到其他客户端
		if (System::IsDedicatedServer())
		{
			MulticastEnterInvisibilityState(Character, FadeOutDuration);
		}
	}

	UFUNCTION(NetMulticast)
	void MulticastEnterInvisibilityState(ALyraCharacter Character, float FadeOutDuration)
	{
		// 主控客户端无需再执行一次, 它已经在本地自行执行
		if (Character.IsLocallyControlled())
			return;

		EnterInvisibilityStateImpl(Character, FadeOutDuration);
	}

	// 进入隐身状态的实现函数
	void EnterInvisibilityStateImpl(ALyraCharacter Character, float FadeOutDuration)
	{
		// 服务器不需要执行该逻辑
		if (Neon::IsClientOrStandalone(Character))
		{
			UCharacterAppearanceComponent AppearanceComp = Character.GetComponentByClass(UCharacterAppearanceComponent);
			if (IsValid(AppearanceComp))
			{
				// 施加隐身效果, 过渡时间为InvisibleDuration
				AppearanceComp.InitializeSkillMaterialOverride();
				AppearanceComp.StartFadeOutForSkillEffect(ESkillEffectStatus::Invisibility, FadeOutDuration);
			}
		}
	}

	// 退出隐身入口
	void ExitInvisibilityState(ALyraCharacter Character, float FadeInDuration)
	{
		// 客户端先本地执行
		if (Neon::IsClientOrStandalone(Character))
		{
			ExitInvisibilityStateImpl(Character, FadeInDuration);
		}

		// 服务器广播到其他客户端
		if (System::IsDedicatedServer())
		{
			MulticastExitInvisibilityState(Character, FadeInDuration);
		}
	}

	UFUNCTION(NetMulticast)
	void MulticastExitInvisibilityState(ALyraCharacter Character, float FadeInDuration)
	{
		// 主控客户端无需再执行一次, 它已经在本地自行执行
		if (Character.IsLocallyControlled())
			return;

		ExitInvisibilityStateImpl(Character, FadeInDuration);
	}

	// 退出隐身的实现函数
	void ExitInvisibilityStateImpl(ALyraCharacter Character, float FadeInDuration)
	{
		// 服务器不需要执行该逻辑
		if (Neon::IsClientOrStandalone(Character))
		{
			UCharacterAppearanceComponent AppearanceComp = Character.GetComponentByClass(UCharacterAppearanceComponent);
			if (IsValid(AppearanceComp))
			{
				AppearanceComp.StartFadeInForSkillEffect(FadeInDuration);
			}
		}
	}

// #endregion Invisible

// #region REGION Bait
	// 替换诱饵材质入口
	UFUNCTION(BlueprintCallable)
	void ReplaceBaitMaterial(ALyraCharacter Character, float FadeOutDuration)
	{
		// 服务器不需要执行该逻辑
		if (Neon::IsClientOrStandalone(Character))
		{
			UCharacterAppearanceComponent AppearanceComp = Character.GetComponentByClass(UCharacterAppearanceComponent);
			if (IsValid(AppearanceComp))
			{
				AppearanceComp.InitializeSkillMaterialOverride();
				AppearanceComp.StartFadeOutForSkillEffect(ESkillEffectStatus::Substitute, FadeOutDuration);
			}
		}
	}

	UFUNCTION(Client)
	void ClientPlaySpawnBaitVoiceAudioEvent(UAkAudioEvent AudioEvent)
	{
		if (IsValid(AudioEvent))
		{
			AkGameplay::PostEvent(AudioEvent, GetOwner(), 0);
		}
	}
// #endregion Bait

// #region REGION ChargeAttack
	UFUNCTION(NetMulticast)
	void MulticastPlayDetonationCordExplosionNiagaraEffect(UNiagaraSystem ExplosionNiagaraSystem, FVector ExplosionLocation, FVector ExplosionDirection, float AttackStartOffset, float ExplosionStep, float ExplosionScaleRate, float ExplosionOffset, float ExplosionRightOffset, float ExplosionInterval, UAkAudioEvent ExplosionAudioEvent)
	{
		if (Neon::IsClientOrStandalone(this))
		{
			PlayDetonationCordExplosionNiagaraEffectImpl(ExplosionNiagaraSystem, ExplosionLocation, ExplosionDirection, AttackStartOffset, ExplosionStep, ExplosionScaleRate, ExplosionOffset, ExplosionRightOffset, ExplosionInterval, ExplosionAudioEvent);
		}
	}

	/** 
	 * @brief 播放导爆索爆炸 Niagara 效果, 从导爆头位置向导爆索方向发射, 每次爆炸步长为 ExplosionStep
	 * @brief 播放爆炸音效
	 * @param ExplosionNiagaraSystem 导爆索爆炸 Niagara 系统
	 * @param DetonationHead 导爆头
	 * @param ExplosionStep 导爆索特效爆炸步长
	 */
	access:Internal
	void PlayDetonationCordExplosionNiagaraEffectImpl(UNiagaraSystem ExplosionNiagaraSystem, FVector ExplosionLocation, FVector ExplosionDirection, float AttackStartOffset, float ExplosionStep, float ExplosionScaleRate, float ExplosionOffset, float ExplosionRightOffset, float ExplosionInterval, UAkAudioEvent ExplosionAudioEvent)
	{
		AkGameplay::PostEvent(ExplosionAudioEvent, GetOwner(), 0);
		StartChainedExplosions(ExplosionNiagaraSystem, ExplosionLocation, ExplosionDirection, AttackStartOffset, ExplosionStep, ExplosionScaleRate, ExplosionOffset, ExplosionRightOffset, ExplosionInterval);
	}

	UFUNCTION(NetMulticast)
	void MulticastPlayDetonationCordMontage(USkeletalMeshComponent DetonationCordMeshComponent, UAnimMontage DetonationCordMontage, FName SectionName)
	{
		if (Neon::IsClientOrStandalone(this))
		{
			PlayDetonationCordMontageImpl(DetonationCordMeshComponent, DetonationCordMontage, SectionName);
		}
	}

	access:Internal
	void PlayDetonationCordMontageImpl(USkeletalMeshComponent DetonationCordMeshComponent, UAnimMontage DetonationCordMontage, FName SectionName)
	{
		UPlayMontageCallbackProxy DetonationCordMontageProxy = Gameplay::CreateProxyObjectForPlayMontage(
			DetonationCordMeshComponent,
			DetonationCordMontage,
			1.f,
			0.f,
			SectionName
		);
	}
// #endregion ChargeAttack

// #region REGION GhostTrigger
	// 无人机Niagara组件数组
	access:Internal
	TArray<UNiagaraComponent> DroneNiagaraComponents;

	// 枪口Niagara组件
	access:Internal
	UNiagaraComponent MuzzleNiagaraComponent;

	access:Internal
	void GhostTriggerTick(float DeltaSeconds)
	{
		if (MuzzleNiagaraComponent.IsValid_())
		{
			// 获取武器枪口位置
			FVector OutPos, OutDir;
			OwningCharacter.GetMainHandShootWeaponFireSocketPosData(OutPos, OutDir);
			// 获取特效的旋转角度, 它的X轴应该和武器枪口方向一致
			FRotator OutDirRotator = OutDir.ToOrientationRotator();
			MuzzleNiagaraComponent.SetWorldLocationAndRotation(OutPos, OutDirRotator);
		}
	}

	UFUNCTION(NetMulticast)
	void MulticastSetShouldMuffleWeapon(bool bShouldMuffleWeapon)
	{
		if (Neon::IsClientOrStandalone(this))
		{
			OwningCharacter.SetShouldMuffleWeapon(bShouldMuffleWeapon);
		}
	}

	/** 
	 * @brief 服务器广播无人机激活Montage到其他客户端
	 * @param GhostTriggerDroneMeshComponent 无人机Mesh组件
	 * @param DroneMontage 无人机激活Montage
	 * @param SectionName 无人机激活Montage Section名称
	 */
	UFUNCTION(Server)
	void ServerPlayDroneAnimMontage(USkeletalMeshComponent GhostTriggerDroneMeshComponent, UAnimMontage DroneMontage, FName SectionName)
	{
		MulticastPlayDroneAnimMontage(GhostTriggerDroneMeshComponent, DroneMontage, SectionName);
	}

	UFUNCTION(NetMulticast)
	void MulticastPlayDroneAnimMontage(USkeletalMeshComponent GhostTriggerDroneMeshComponent, UAnimMontage DroneMontage, FName SectionName)
	{
		if (Neon::IsClientOrStandalone(this) && !OwningCharacter.IsLocallyControlled())
		{
			UPlayMontageCallbackProxy DroneMontageProxy = Gameplay::CreateProxyObjectForPlayMontage(
				GhostTriggerDroneMeshComponent,
				DroneMontage,
				1.f,
				0.f,
				SectionName
			);
		}
	}

	/** 
	 * @brief 服务器广播无人机可见性到其他客户端
	 * @param GhostTriggerDroneMeshComponent 无人机Mesh组件
	 * @param GhostTriggerDeviceComponent 无人机设备Mesh组件
	 * @param BoneName 无人机设备上的无人机骨骼名称
	 * @param bDroneVisible 无人机可见性
	 */
	UFUNCTION(Server)
	void ServerSetDroneVisible(USkeletalMeshComponent GhostTriggerDroneMeshComponent, USkeletalMeshComponent GhostTriggerDeviceComponent, TArray<FName> DroneBoneNames, bool bDroneVisible)
	{
		GhostTriggerDroneMeshComponent.SetVisibility(bDroneVisible);
		MulticastSetDroneDeviceBoneVisible(GhostTriggerDeviceComponent, DroneBoneNames, !bDroneVisible);
	}

	UFUNCTION(NetMulticast)
	void MulticastSetDroneDeviceBoneVisible(USkeletalMeshComponent GhostTriggerDeviceComponent, TArray<FName> DroneBoneNames, bool bDroneVisible)
	{
		for (FName BoneName : DroneBoneNames)
		{
			if (bDroneVisible)
			{
				GhostTriggerDeviceComponent.UnHideBoneByName(BoneName);
			}
			else
			{
				GhostTriggerDeviceComponent.HideBoneByName(BoneName, EPhysBodyOp::PBO_Term);
			}
		}
	}

	/** 
	 * @brief 服务器广播无人机Niagara效果到其他客户端
	 * @param DroneNiagaraSystem 无人机Niagara系统
	 * @param GhostTriggerDroneMeshComponent 无人机Mesh组件
	 * @param DroneBoneSocketNames 无人机骨骼Socket名称数组
	 */
	UFUNCTION(Server)
	void ServerSpawnDroneNiagaraEffect(UNiagaraSystem DroneNiagaraSystem, USkeletalMeshComponent GhostTriggerDroneMeshComponent, TArray<FName> DroneBoneSocketNames)
	{
		MulticastSetDroneNiagaraVisible(DroneNiagaraSystem, GhostTriggerDroneMeshComponent, DroneBoneSocketNames);
	}

	UFUNCTION(NetMulticast)
	void MulticastSetDroneNiagaraVisible(UNiagaraSystem DroneNiagaraSystem, USkeletalMeshComponent GhostTriggerDroneMeshComponent, TArray<FName> DroneBoneSocketNames)
	{
		// 主控客户端不需要生成, 它本地会生成
		if (Neon::IsClientOrStandalone(this) && !OwningCharacter.IsLocallyControlled())
		{
			if (DroneNiagaraSystem.IsValid_())
			{
				for (int i = 0; i < DroneBoneSocketNames.Num(); i++)
				{
					UNiagaraComponent NiagaraComp = Niagara::SpawnSystemAttached(
						DroneNiagaraSystem,
						GhostTriggerDroneMeshComponent,
						DroneBoneSocketNames[i],
						FVector::ZeroVector,
						FRotator::ZeroRotator,
						EAttachLocation::SnapToTarget,
						false
					);

					DroneNiagaraComponents.AddUnique(NiagaraComp);
				}
			}
		}
	}

	UFUNCTION(Server)
	void ServerDestroyDroneNiagaraEffect()
	{
		MulticastDestroyDroneNiagaraEffect();
	}

	UFUNCTION(NetMulticast)
	void MulticastDestroyDroneNiagaraEffect()
	{
		for (UNiagaraComponent NiagaraComp : DroneNiagaraComponents)
		{
			if (NiagaraComp.IsValid_())
			{
				NiagaraComp.DestroyComponent();
			}
		}
		DroneNiagaraComponents.Empty();
	}


	UFUNCTION(Server)
	void ServerSpawnMuzzleNiagaraEffect(UNiagaraSystem MuzzleNiagaraSystem, FVector OutPos, FRotator OutDirRotator)
	{
		MulticastSpawnMuzzleNiagaraEffect(MuzzleNiagaraSystem, OutPos, OutDirRotator);
	}

	UFUNCTION(NetMulticast)
	void MulticastSpawnMuzzleNiagaraEffect(UNiagaraSystem MuzzleNiagaraSystem, FVector OutPos, FRotator OutDirRotator)
	{
		if (Neon::IsClientOrStandalone(this) && !OwningCharacter.IsLocallyControlled())
		{
			MuzzleNiagaraComponent = Niagara::SpawnSystemAtLocation(
				MuzzleNiagaraSystem,
				OutPos,
				OutDirRotator
			);
		}
	}

	UFUNCTION(Server)
	void ServerDestroyMuzzleNiagaraEffect()
	{
		MulticastDestroyMuzzleNiagaraEffect();
	}

	UFUNCTION(NetMulticast)
	void MulticastDestroyMuzzleNiagaraEffect()
	{
		if (MuzzleNiagaraComponent.IsValid_())
		{
			MuzzleNiagaraComponent.DestroyComponent();
			MuzzleNiagaraComponent = nullptr;
		}
	}
// #endregion GhostTrigger

// #region REGION Q1轰炸信标
	UNiagaraComponent LeftAntennaNC;
	UNiagaraComponent RightAntennaNC;

	UFUNCTION(NetMulticast)
	void MulticastSpawnAntennaEffect(FVector EndLocation, USkeletalMeshComponent SkeletalMeshComponent, UNiagaraSystem AntennaEffect, FLinearColor AntennaEffectColor, float AntennaEffectDuration)
	{
		if (!SkeletalMeshComponent.IsValid_() || !AntennaEffect.IsValid_() || System::IsDedicatedServer()) return;

		EAttachLocation AttachLocation = EAttachLocation::KeepRelativeOffset;
		ClearAntennaEffect();
		LeftAntennaNC = Niagara::SpawnSystemAttached(
			AntennaEffect,
			SkeletalMeshComponent,
			n"LeftAntennaSocket",
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			AttachLocation,
			true
		);

		RightAntennaNC = Niagara::SpawnSystemAttached(
			AntennaEffect,
			SkeletalMeshComponent,
			n"RightAntennaSocket",
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			AttachLocation,
			true
		);

		// LeftAntennaNC.SetAbsolute(false, true, true);
		// RightAntennaNC.SetAbsolute(false, true, true);
		LeftAntennaNC.SetVariableLinearColor(n"Color", AntennaEffectColor);
		RightAntennaNC.SetVariableLinearColor(n"Color", AntennaEffectColor);
		LeftAntennaNC.SetVariablePosition(n"BeamEndLocation", EndLocation);
		RightAntennaNC.SetVariablePosition(n"BeamEndLocation", EndLocation);

		System::SetTimer(this, f"ClearAntennaEffect", AntennaEffectDuration, false);
	}

	UFUNCTION()
	void ClearAntennaEffect()
	{
		if (LeftAntennaNC.IsValid_())
		{
			LeftAntennaNC.DestroyComponent();
			LeftAntennaNC = nullptr;
		}

		if (RightAntennaNC.IsValid_())
		{
			RightAntennaNC.DestroyComponent();
			RightAntennaNC = nullptr;
		}
	}
// #endregion Q1轰炸信标
}