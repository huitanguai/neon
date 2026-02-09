
enum ELaserStage
{
	None,
	ChargeLoop,
	StartLaser,
	LaserLoop,
	End
};

UCLASS(meta = (DisplayName = "MB008激光梨刀"))
class UScriptGameplayAbility_Laser_AS : UNeonAIAbilityMontageBase
{
	// 禁用移动阻塞检测, 释放激光过程中可能需要移动
	default bDisableMoveBlockDetection = true;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "水平偏转角度限制 作用范围：蓄力，前摇，喷射期间")
	float HeadMaxHorizontalOffsetAngle = .0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "垂直偏转角度限制 作用范围：蓄力 仅作为头部表现")
	float HeadMaxVerticalOffsetAngle = .0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "是否激光在范围内跟随目标")
	bool bIsFollowTarget = false;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "蓄力阶段头部偏转速度, 仅作为头部表现")
	float ChargeHeadOffsetSpeed = 20.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "喷射阶段头部偏转速度")
	float LaserHeadOffsetSpeed = 25.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "偏转的骨骼点, 特效挂点")
	FName OffsetSocketName;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "喷射开始时，低头角度")
	float DownAngle = 20.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "喷射开始时，抬头角度")
	float UpAngle = 80.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "远程技能资源")
	TSubclassOf<AScriptNeonAISkill_Laser_AS> RangeSkill;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "收到蓄力Loop的EventTag")
	FGameplayTagContainer ChargeLoopTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "蓄力结束后跳转的SectionName")
	FName StartLaserSectionName = FName("StartLaser");

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "收到喷射激光的EventTag")
	FGameplayTagContainer StartLaserSectionTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "喷射激光结束后跳转的蒙太奇Section名字")
	FName LaserEndToSectionName = FName("End");

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "蓄力过程时间")
	float ChargeTime = 2.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光持续喷射的时间")
	float JetLaserTime = 3.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "是否开启射线检测 描绘激光正确方向")
	bool bUseDebugLineTrace = false;

	UPROPERTY()
	ANeonAICharacter Owner = nullptr;

	UPROPERTY()
	AActor LockTarget = nullptr;

	// 远程技能的实体
	UPROPERTY()
	AScriptNeonAISkill_Laser_AS RangeSkillEntity;

	// 蓄力时头朝向
	FRotator StartChargeRotation;

	// 当前骨骼的朝向
	FRotator CurHeadRotation;

	// 蓄力结束Timer
	FTimerHandle ChargeEndTimerHandle;

	// 激光喷射结束Timer
	FTimerHandle JetLaserEndTimerHandle;

	// 当前技能的阶段
	ELaserStage CurStage = ELaserStage::None;

	FVector FinalPoint;

	FRotator FinalRotator;

	FVector LockLocation;

	UScriptGameplayAbility_Laser_AS()
	{
	}

	UFUNCTION()
	void ChargeEnd()
	{
		// 蓄力结束
		CurStage = ELaserStage::StartLaser;
		if (IsValid(Owner.Mesh.GetAnimInstance()))
		{
			// 跳出激光蓄力Loop
			Owner.Mesh.GetAnimInstance().Montage_JumpToSection(StartLaserSectionName);
		}
	}

	UFUNCTION()
	void JetLaserEnd()
	{
		// 激光结束
		CurStage = ELaserStage::End;
		if (IsValid(RangeSkillEntity))
		{
			RangeSkillEntity.ClearData();
			RangeSkillEntity = nullptr;
		}

		// 跳出喷射激光的Section
		if (IsValid(Owner.Mesh.GetAnimInstance()))
		{
			Owner.Mesh.GetAnimInstance().Montage_JumpToSection(LaserEndToSectionName);
		}
		EndTick();
	}

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		AActor AbilityActor = GetAvatarActorFromActorInfo();
		if (!IsValid(AbilityActor))
		{
			return;
		}
		ANeonAICharacter AbilityCharacter = Cast<ANeonAICharacter>(AbilityActor);

		if (!IsValid(AbilityCharacter))
		{
			return;
		}
		Owner = AbilityCharacter;
		EnableServerCharacterMeshRefreshBones();
		CurStage = ELaserStage::None;
		LockLocation = FVector::ZeroVector;
		if (bIsFollowTarget)
		{
			CalculateLockLocation();
		}
		LockLocation = FVector::ZeroVector;
		AAIController AiController = Cast<AAIController>(Owner.GetController());
		NeonAI::NeonClearFocus(AiController);
	}

	UFUNCTION(BlueprintOverride)
	void OnReceivedGameplayEvent(FGameplayTag EventTag, FGameplayEventData EventData)
	{
		if (!Owner.HasAuthority())
		{
			return;
		}

		if (ChargeLoopTag.HasTag(EventTag) && CurStage != ELaserStage::ChargeLoop)
		{
			// 蓄力阶段
			CurStage = ELaserStage::ChargeLoop;
			ChargeEndTimerHandle = System::SetTimerByName(this, FName("ChargeEnd"), ChargeTime, bLooping = false);
			StartChargeRotation = Owner.Mesh.GetSocketRotation(OffsetSocketName);
			StartChargeRotation.Roll = .0f;
			CurHeadRotation = StartChargeRotation;

			StartTick();
		}
		if (StartLaserSectionTag.HasTag(EventTag) && CurStage != ELaserStage::LaserLoop)
		{
			// 激光喷射阶段
			CurStage = ELaserStage::LaserLoop;
			RangeSkillEntity = SpawnActor(RangeSkill, FVector(), FRotator());
			if (!IsValid(RangeSkillEntity))
			{
				return;
			}

			RangeSkillEntity.InitData(Owner, GetTargetActor());
			// 挂载到相应的骨骼
			RangeSkillEntity.AttachToComponent(Owner.Mesh, OffsetSocketName, EAttachmentRule::SnapToTarget);
			SetFinalRotator();
			JetLaserEndTimerHandle = System::SetTimerByName(this, FName("JetLaserEnd"), JetLaserTime, bLooping = false);
			StartTick();
		}
	}

	UFUNCTION(BlueprintOverride)
	void OnTick(float DeltaTime)
	{
		if (!IsValid(Owner))
		{
			return;
		}

		if (!Owner.HasAuthority())
		{
			return;
		}

		if (!IsValid(GetTargetActor()))
		{
			return;
		}

		AAIController AiController = Cast<AAIController>(Owner.GetController());
		if (!IsValid(AiController))
		{
			return;
		}
		if (CurStage == ELaserStage::ChargeLoop)
		{
			// 蓄力阶段
			ChargeLook(DeltaTime);
		}
		else if (CurStage == ELaserStage::StartLaser)
		{
			// 前摇阶段
			LookDown();
		}
		else if (CurStage == ELaserStage::LaserLoop)
		{
			// 激光释放阶段
			if (bIsFollowTarget)
			{
				CalculateLockLocation();
				FollowTargetLocation(DeltaTime);
			}
			else
			{
				LookUp(DeltaTime);
			}

			if (bUseDebugLineTrace)
			{
				// 调试用  用射线表示头部正确朝向
				FVector CurLocation = Owner.Mesh.GetSocketLocation(OffsetSocketName);
				FVector EndPoint = CurLocation + CurHeadRotation.Vector().GetSafeNormal() * 20000;
				TArray<AActor> ActorsToIgnore;
				FHitResult HitResult;
				System::LineTraceSingle(CurLocation, EndPoint, ETraceTypeQuery::TraceTypeQuery1, false, ActorsToIgnore, EDrawDebugTrace::ForDuration, HitResult, true);
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	void OnEndAbility(bool bWasCancelled)
	{
		EndTick();

		if (IsValid(RangeSkillEntity))
		{
			RangeSkillEntity.DestroyActor();
		}
		CurStage = ELaserStage::None;
		DisableServerCharacterMeshRefreshBones();

		System::ClearAndInvalidateTimerHandle(ChargeEndTimerHandle);
		System::ClearAndInvalidateTimerHandle(JetLaserEndTimerHandle);

		AAIController AiController = Cast<AAIController>(Owner.GetController());
		if (IsValid(AiController))
		{
			NeonAI::NeonClearFocus(AiController, ENeonAIFocusPriority::Gameplay);
		}
	}

	FRotator GetTargetRotator()
	{
		FVector CurLocation = Owner.Mesh.GetSocketLocation(OffsetSocketName);
		FVector TargetFootLocation = Neon::GetTargetFootLocation(GetTargetActor());
		FVector TargetDir = TargetFootLocation - CurLocation;
		return TargetDir.ToOrientationRotator();
	}

	void SetControllerFocus(FVector Dir)
	{
		// 设置Focus  影响动画头部lookAt点
		FVector CurLocation = Owner.Mesh.GetSocketLocation(OffsetSocketName);
		FVector ChargeFocus = CurLocation + Dir * 10000;
		AAIController AiController = Cast<AAIController>(Owner.GetController());
		NeonAI::NeonSetFocalPoint(AiController, ChargeFocus);
	}

	void ChargeLook(float DeltaTime)
	{
		// 蓄力阶段,按照配置速度 及最大偏转角 持续向目标偏移
		FRotator TargetRotation = GetTargetRotator();
		FRotator NewRotator = Math::RInterpConstantTo(CurHeadRotation, TargetRotation, DeltaTime, ChargeHeadOffsetSpeed);

		// 检测垂直 方向夹角范围
		NewRotator.Pitch = Math::ClampAngle(NewRotator.Pitch, StartChargeRotation.Pitch - HeadMaxVerticalOffsetAngle, StartChargeRotation.Pitch + HeadMaxVerticalOffsetAngle);
		// 检测水平 方向夹角范围
		NewRotator.Yaw = Math::ClampAngle(NewRotator.Yaw, StartChargeRotation.Yaw - HeadMaxHorizontalOffsetAngle, StartChargeRotation.Yaw + HeadMaxHorizontalOffsetAngle);

		SetControllerFocus(NewRotator.Vector());
		CurHeadRotation = NewRotator;
	}

	void LookDown()
	{
		// 喷射激光前摇阶段  头部Pitch向下  Yaw按照限制范围 将头部持续看向 面向目标方向的一个低头点
		FRotator TargetRotation = GetTargetRotator();

		// 检测水平 方向夹角范围
		TargetRotation.Yaw = Math::ClampAngle(TargetRotation.Yaw, StartChargeRotation.Yaw - HeadMaxHorizontalOffsetAngle, StartChargeRotation.Yaw + HeadMaxHorizontalOffsetAngle);

		FVector DownVector = FVector(.0f, .0f, -1.0f);
		FRotator DownRotator = DownVector.ToOrientationRotator();
		DownRotator.Yaw = TargetRotation.Yaw;
		CurHeadRotation = DownRotator + FRotator(DownAngle, .0f, .0f);

		SetControllerFocus(CurHeadRotation.Vector());
	}

	void SetFinalRotator()
	{
		FRotator TargetRotation = GetTargetRotator();

		// 检测水平 方向夹角范围
		TargetRotation.Yaw = Math::ClampAngle(TargetRotation.Yaw, StartChargeRotation.Yaw - HeadMaxHorizontalOffsetAngle, StartChargeRotation.Yaw + HeadMaxHorizontalOffsetAngle);

		FVector DownVector = FVector(.0f, .0f, -1.0f);
		FRotator DownRotator = DownVector.ToOrientationRotator();
		DownRotator.Yaw = TargetRotation.Yaw;
		FinalRotator = DownRotator + FRotator(UpAngle, .0f, .0f);
	}

	void CalculateLockLocation()
	{
		// 判断目标是否在范围
		if (IsValid(GetTargetActor()))
		{
			FVector CurHeadLocation = Owner.Mesh.GetSocketLocation(OffsetSocketName);
			FVector FootLocation = Neon::GetTargetFootLocation(GetTargetActor());
			FVector TargetDir = FootLocation - CurHeadLocation;
			FRotator TargetRotator = TargetDir.ToOrientationRotator();

			float Temp = Math::ClampAngle(TargetRotator.Yaw, StartChargeRotation.Yaw - HeadMaxHorizontalOffsetAngle, StartChargeRotation.Yaw + HeadMaxHorizontalOffsetAngle);
			if (Temp != TargetRotator.Yaw)
			{
				return;
			}

			Temp = Math::ClampAngle(TargetRotator.Pitch, StartChargeRotation.Pitch - HeadMaxVerticalOffsetAngle, StartChargeRotation.Pitch + HeadMaxVerticalOffsetAngle);
			if (Temp != TargetRotator.Pitch)
			{
				return;
			}
			LockLocation = FootLocation;
		}
	}

	void FollowTargetLocation(float DeltaTime)
	{
		// 跟随目标
		if (LockLocation.IsNearlyZero())
		{
			return;
		}
		FVector CurHeadLocation = Owner.Mesh.GetSocketLocation(OffsetSocketName);
		FVector TargetDir = LockLocation - CurHeadLocation;
		FRotator TargetRotation = TargetDir.ToOrientationRotator();
		CurHeadRotation = Math::RInterpConstantTo(CurHeadRotation, TargetRotation, DeltaTime, LaserHeadOffsetSpeed);
		SetControllerFocus(CurHeadRotation.Vector());
	}

	void LookUp(float DeltaTime)
	{
		// 更新锁定点
		CurHeadRotation = Math::RInterpConstantTo(CurHeadRotation, FinalRotator, DeltaTime, LaserHeadOffsetSpeed);
		SetControllerFocus(CurHeadRotation.Vector());
	}
};