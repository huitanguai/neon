
class UScriptGameplayAbility_SuperJump_AS : UNeonGameplayAbility_Slash
{
    default IsTickEveryFrame = true;
    UPROPERTY(EditDefaultsOnly,Category = "config")
    TObjectPtr<USuperJumpDataAsset> SuperJumpData;

    float SKillTime = 0.f;

    bool bCanApplyHorizontal = false;
    //阻断Tick
    bool bIsTickBlocked = true;

    FVector2D HorizontalInput = FVector2D::ZeroVector;

    default IsTickOnBegin = true;
    default TickRate = 0.01f;

    UPROPERTY(BlueprintReadWrite, Category = "Config")
    float InterpSpeed = 10.f;  // 插值速度

    FVector LastVelocity = FVector::ZeroVector;  // 上一帧的速度
    FVector TargetVelocity = FVector::ZeroVector;  // 目标速度
    //保底等待任务
    UAbilityTask_WaitDelay EndAbilityDelayTask;

    // 添加速度插值处理函数
    FVector InterpVelocity(const FVector& CurrentTarget, float DeltaTime)
    {
        // 更新目标速度
        TargetVelocity = CurrentTarget;
        
        FVector NewVelocity = Math::VInterpTo(
        LastVelocity,
        TargetVelocity,
        DeltaTime,
        InterpSpeed
        );

        // 保存当前速度用于下一帧插值
        LastVelocity = NewVelocity;

        return NewVelocity;
    }

    bool CanApplyVertical()
    {
        return true;
    }

    bool CanApplyHorizontal(ALyraCharacter Character)
    {
        FVector Velo = Character.GetVelocity();
        HorizontalInput.X = Velo.X;
        HorizontalInput.Y = Velo.Y;
        Log("SuperJump CanApplyHorizontal " + Velo  + " HorizontalInput: " + HorizontalInput + HorizontalInput.Size());
        if(HorizontalInput.Size() > 0.01)
        {
            HorizontalInput.Normalize();
            return true;
        }
        
        return false;
    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        ALyraCharacter Character = GetLyraCharacterFromActorInfo();
        FVector CurrentVel = Character.GetMovementComponent().Velocity;
        Character.GetMovementComponent().Velocity = FVector(CurrentVel.X,CurrentVel.Y,0.f);
        
        TObjectPtr<UAnimMontage> UsedMontage;
        UsedMontage = (Character.GetCurrentPlayerIsEmptyHand() ? SuperJumpData.Get().JumpMontageWithoutGun.Get() : SuperJumpData.Get().JumpMontage.Get());
        UNeonAbilityTask_PlayMontageAndWaitWithNotify JumpMontageTask = CreatePlayMontageAndWaitWithNotify_AS(this,n"none",UsedMontage);
        JumpMontageTask.OnNotifyBegin.AddUFunction(this,n"JumpMontageTaskOnNotifyBegin");
        JumpMontageTask.ReadyForActivation();

        //Character.AddMovementInput(FVector(0,0,3000.f));
        if(SuperJumpData.Get().SuperJumpSound_Jump.Get() != nullptr)
        {
            PlayAKSound(SuperJumpData.Get().SuperJumpSound_Jump.Get());
        }
        
        if(SuperJumpData.Get().SuperJumpSound_JumpStart.Get() != nullptr)
        {
            PlayAKSound(SuperJumpData.Get().SuperJumpSound_JumpStart.Get());
        }

        InitCameraMode(SuperJumpData.Get().CurveArray, SuperJumpData.Get().CameraModeClass);
        ActivateCameraShakeByMapId(0);
        //强制技能1.5s后结束，如果正常结束就无事发生
        EndAbilityDelayTask = AngelscriptAbilityTask::WaitDelay(this, 1.5f);
		EndAbilityDelayTask.OnFinish.AddUFunction(this, n"EndAbilityOnDelay");
		EndAbilityDelayTask.ReadyForActivation();
	}
    //防止卡BUG保底结束技能逻辑
    UFUNCTION()
    void EndAbilityOnDelay()
    {
        if(EndAbilityDelayTask != nullptr)
        {
            EndAbility();
        }
    }

    UFUNCTION()
    void JumpMontageTaskOnNotifyBegin(FName Notify)
    {
        if(Notify == n"StartJump")
        {
            ALyraCharacter Character = GetLyraCharacterFromActorInfo();
            if(!IsValid(Character)) return;
            bCanApplyHorizontal = CanApplyHorizontal(Character);
            StartJump(Character);

        }
        
        if(Notify == n"SecondFX")
        {
            
            UAbilitySystemComponent ASC = GetAbilitySystemComponentFromActorInfo();
            //播大跳第二个特效GC
            FGameplayCueParameters GameplayCueParameter;
            ExecuteGameplayCueWithParams(SuperJumpData.Get().GCJumpEndTag,GameplayCueParameter);
        }
        
    }

    UFUNCTION()
    void StartJump(ALyraCharacter Character)
    {
        // 转换为 NeonCharacterMovementComponentBase 以访问自定义移动模式
        UNeonCharacterMovementComponentBase CMC = Cast<UNeonCharacterMovementComponentBase>(Character.GetMovementComponent());
        if(IsValid(CMC))
        {
            // 设置自定义移动模式为 CMOVE_Skill
            CMC.SetMovementMode(EMovementMode::MOVE_Custom, uint8(ENeonCustomMovementMode::CMOVE_Skill));
            bIsTickBlocked = false;
        }
        Log("SuperJump StartJump");
        if(SuperJumpData.Get().HeroJumpEventSound.Get() != nullptr)
        {
            AkGameplay::PostEventAtLocation(SuperJumpData.Get().HeroJumpEventSound.Get(), GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
        }
    }

    UFUNCTION()
	private void OnLoaded(UObject LoadedObject)
    {
        Log("SuperJump LoadedObject: "+LoadedObject);
    }

    UFUNCTION(BlueprintOverride)
    void OnTick(float DeltaTime)
    {
        if(bIsTickBlocked) return;
        SKillTime += DeltaTime;
        if(SKillTime >= /*SkillLastTime*/ SuperJumpData.Get().SkillLastTime)
        {
            
            EndAbility();
        }
        ALyraCharacter Character = GetLyraCharacterFromActorInfo();
        if(Character == nullptr || !Character.IsLocallyControlled())
        {
            return;
        }
        bool bCanApplyVertical = CanApplyVertical();
        //UCurveFloat VerticalCurve = VerticalSpeedCurve.Get();
        UCurveFloat VerticalCurve = SuperJumpData.Get().VerticalSpeedCurve.Get();
        bool ValidVerticalCurve = VerticalCurve != nullptr;
        if(!ValidVerticalCurve)
        {
            //VerticalSpeedCurve.LoadAsync(FOnSoftObjectLoaded(this, n"OnLoaded"));
            SuperJumpData.Get().VerticalSpeedCurve.LoadAsync(FOnSoftObjectLoaded(this, n"OnLoaded"));
        }
        UCurveFloat HorizontalCurve = SuperJumpData.Get().HorizontalSpeedCurve.Get();
        bool ValidHorizontalCurve = HorizontalCurve != nullptr;
        if(!ValidHorizontalCurve)
        {
            SuperJumpData.Get().HorizontalSpeedCurve.LoadAsync(FOnSoftObjectLoaded(this, n"OnLoaded"));
        }
        bool JetFXStart = SuperJumpData.Get().JumpFX.Get() != nullptr;
        if(!JetFXStart)
        {
            SuperJumpData.Get().JumpFX.LoadAsync(FOnSoftObjectLoaded(this, n"OnLoaded"));
        }
        bool JetFXEnd = SuperJumpData.Get().JumpEndFX.Get() != nullptr;
        if(!JetFXEnd)
        {
            SuperJumpData.Get().JumpEndFX.LoadAsync(FOnSoftObjectLoaded(this, n"OnLoaded"));
        }
        // 计算目标速度
        float VerticalSpeed = 0.f;
        if(bCanApplyVertical && ValidVerticalCurve)
        {
            VerticalSpeed = VerticalCurve.GetFloatValue(SKillTime) * 100;
            // Print(f"{VerticalCurve.GetFloatValue(SKillTime) = }");
        }
        float HorizontalSpeed = 0.f;
        float XSpeed = 0.f,YSpeed = 0.f;
        if( bCanApplyHorizontal && ValidHorizontalCurve)//
        {
            HorizontalSpeed = HorizontalCurve.GetFloatValue(SKillTime) * 100 ;//HorizontalCurve.GetFloatValue(SKillTime)* 100  param：100为跳跃时平移的幅度

            if(Character.GetLastInputMove().Size() > 0.f)
            {
                XSpeed = CalculateWorldMoveDirection().X * HorizontalSpeed;
                YSpeed = CalculateWorldMoveDirection().Y * HorizontalSpeed;
                //Print(f"{XSpeed  = }{YSpeed = }");
            }
        }
        // 创建目标速度向量
        FVector TargetSpeed(XSpeed,YSpeed, VerticalSpeed);
        // 进行速度插值
        FVector InterpolatedSpeed = InterpVelocity(TargetSpeed, DeltaTime);
        // 应用插值后的速度
        Character.AddMovementInput((TargetSpeed - Character.GetMovementComponent().Velocity) / DeltaTime);
        // Print("superJump123" + f"{GFrameNumber}");
        // Print("superJump123" + f"{Character.GetMovementComponent().Velocity=}");
        
    }

    UFUNCTION()
    FVector CalculateWorldMoveDirection()
    {
        APlayerController PC;
        if(PC == nullptr)
        {
            PC = Cast<APlayerController>(GetLyraCharacterFromActorInfo().GetController());
        }
        ALyraCharacter Player;
        if(Player == nullptr)
        {
            Player = GetLyraCharacterFromActorInfo();
        }
        const FRotator ControlRotation = PC.GetActorRotation();
        const FRotator YawRotation(0.f, ControlRotation.Yaw, 0.f);
        const FVector ForwardDirection = YawRotation.GetForwardVector();
        const FVector RightDirection = YawRotation.GetRightVector();
        FVector WorldDirection = (ForwardDirection * Player.GetLastInputMove().Y) + (RightDirection * Player.GetLastInputMove().X);
        return WorldDirection.GetSafeNormal();


    }

    UFUNCTION(BlueprintCallable)
    void EndJump()
    {
        SKillTime = 0.f;
        bCanApplyHorizontal = false;
        HorizontalInput = FVector2D::ZeroVector;
        ALyraCharacter Character = GetLyraCharacterFromActorInfo();
        UCharacterMovementComponent CMC = Cast<UCharacterMovementComponent>(Character.GetMovementComponent());
        if(IsValid(CMC))
        {
            CMC.SetMovementMode(EMovementMode::MOVE_Falling);
        }
        Log("SuperJump EndJump" + Character.GetMovementComponent().Velocity);
        
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        bIsTickBlocked = true;
        EndJump();
        ClearCameraHandlesByMapId(0);
        // todo:临时修改速度 后续修改
        FVector CurVelocity = GetLyraCharacterFromActorInfo().GetMovementComponent().Velocity;
        GetLyraCharacterFromActorInfo().GetMovementComponent().Velocity = FVector(CurVelocity.X, CurVelocity.Y, -1.f);
    }
    void PlayAKSound(UAkAudioEvent AudioEvent)
	{
		AkGameplay::PostEventAtLocation(AudioEvent, GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
	}
};