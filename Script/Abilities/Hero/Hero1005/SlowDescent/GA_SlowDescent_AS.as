
class UGA_SlowDescent_AS : UNeonGameplayAbility_SlowDescent
{
    UPROPERTY(EditDefaultsOnly,Category = "config")
    TObjectPtr<USlowDescentDataAsset_AS> ConfigDataAsset;

    //---- 后面移到 ConfigDataAsset 中 ----//
    // 按下多长时间判定为“长按”，建议 0.2s - 0.3s
    // UPROPERTY(EditDefaultsOnly, Category = "Config")
    // float LongPressThreshold = 0.25f;
    

    ALyraCharacter Owner;
    APlayerController OwnerController;
    default IsTickOnBegin = true;
    default IsTickEveryFrame = true;
    private int StartLoopSoundID = -1;

    protected FVector2D LastFrameInputMove;

    private float ActivationStartTime = 0.f;
    private bool bInToggleMode = false;

    private bool bWaitingForInitialRelease = true;
    private bool bToggleModeActive = false;

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        Owner = Cast<ALyraCharacter>(GetOwningActorFromActorInfo());
        if(Owner == nullptr) return;
        OwnerController = Cast<APlayerController>(Owner.GetController());
        UCharacterMovementComponent CMC = Cast<UCharacterMovementComponent>(Owner.GetMovementComponent());
        if(IsValid(CMC))
        {
            CMC.SetMovementMode(EMovementMode::MOVE_Custom, uint8(ENeonCustomMovementMode::CMOVE_Skill));
        }
        //记录启动时间，否则长短按判定失效
        ActivationStartTime = GetWorld().GetTimeSeconds();
        bWaitingForInitialRelease = true;
        bToggleModeActive = false;

        LastFrameInputMove = FVector2D::ZeroVector;

        //喷气效果
        FGameplayCueParameters GameplayCueParameter;
        AddGameplayCueWithParams(ConfigDataAsset.Get().SlowDescentJetGCTag,GameplayCueParameter);
        //音效
        if(ConfigDataAsset.Get().SlowDescentSound_Start.Get() != nullptr)
        {
            StartLoopSoundID = PlayAKSound(ConfigDataAsset.Get().SlowDescentSound_Start.Get());
        }

        // 使用内置 Task 监听按键释放
        UAbilityTask_WaitInputRelease InputReleaseTask = AngelscriptAbilityTask::WaitInputRelease(this,true);
        InputReleaseTask.OnRelease.AddUFunction(this, n"OnInputReleased");
        InputReleaseTask.ReadyForActivation();
        
       
    }
   


    // 当玩家松开按键时触发
    UFUNCTION()
    void OnInputReleased(float32 TimeHeld)
    {
        float Duration = GetWorld().GetTimeSeconds() - ActivationStartTime;
        if (Duration > ConfigDataAsset.Get().LongPressThreshold)
        {
            // --- 情况A：长按 ---
            // 玩家按住了一段时间后才松开，直接结束技能
            EndAbility();
        }
        else
        {
            // --- 情况B：短按 ---
            // 玩家快速点击并松开，进入 Toggle (切换) 模式
            // Print("Short Press Detected - Toggle Mode ON");
            bInToggleMode = true;

            // 启动新任务：监听下一次按键按下以结束
            UAbilityTask_WaitInputPress InputPressTask = AngelscriptAbilityTask::WaitInputPress(this, true);
            InputPressTask.OnPress.AddUFunction(this, n"OnSecondInputPressed");
            InputPressTask.ReadyForActivation();
        }
    }
    // 在 Toggle 模式下，第二次按下按键时触发
    UFUNCTION()
    void OnSecondInputPressed(float32 TimeWaited)
    {
        if (bInToggleMode)
        {
            EndAbility();
        }
    }



    UFUNCTION(BlueprintOverride)
    void OnTick(float DeltaTime)
    {
        
        //if(HasAuthority()) return;
       if(Owner == nullptr || OwnerController == nullptr) return;
        FVector MoveVelocity = FVector(0,0,0);
        if(Owner == nullptr)
        {
            Owner = Cast<ALyraCharacter>(GetOwningActorFromActorInfo());
            return;
        }
        if(OwnerController == nullptr)
        {
            OwnerController = Cast<APlayerController>(Owner.GetController());
            return;
        }

        // 获取玩家输入状态
        bool bIsInputPressed = IsInputPressed(); // 这是一个辅助函数，见下文

        if (bWaitingForInitialRelease)
        {
            // 模式 A：正在等待初始的长按松开
            if (!bIsInputPressed)
            {
                // 玩家松手了！
                bWaitingForInitialRelease = false;
                HandleInitialRelease();
            }
        }
        else if (bToggleModeActive)
        {
            // 模式 B：已经进入了切换模式，等待下一次按下
            if (bIsInputPressed)
            {
                // 玩家又按了一次，结束技能
                EndAbility();
            }
        }


        //监听输入变化
        const FVector2D CurrentInput = Owner.GetLastInputMove();
        if(CurrentInput != LastFrameInputMove)
        {
            OnInputMoveChanged(CurrentInput);
            LastFrameInputMove = CurrentInput;
        }

        //角色转向控制器方向 --------------------------------------------------
        FRotator NewRotator = Math::RInterpTo(
            Owner.GetActorRotation(),
            OwnerController.GetActorRotation(),
            DeltaTime,
            10.f
        );
        Owner.SetActorRotation(FRotator(Owner.GetActorRotation().Pitch,NewRotator.Yaw,Owner.GetActorRotation().Roll));
        //设置角色最大平移速度
        Owner.GetMovementComponent().Velocity = Owner.GetMovementComponent().Velocity.GetClampedToMaxSize(ConfigDataAsset.Get().SlowDescentMaxMoveSpeed);
        //角色平移
        const FVector ForwardDirection = OwnerController.GetActorForwardVector() * ConfigDataAsset.Get().MoveSpeed;
        const FVector RightDirection = OwnerController.GetActorRightVector() * ConfigDataAsset.Get().MoveSpeed;
        MoveVelocity = ForwardDirection * Owner.GetLastInputMove().Y + RightDirection *  Owner.GetLastInputMove().X;
        //MoveVelocity.Z = (Owner.GetMovementComponent().Velocity.Z  * (-1)) + ConfigDataAsset.Get().SlowDescentSpeed;
        Owner.AddMovementInput(MoveVelocity);
        
        //没有任何输入就将速度逐步变为0
        if(Owner.GetLastInputMove() == FVector2D(0,0) && !HasAuthority())
        {
            if(!Owner.GetMovementComponent().Velocity.IsNearlyZero())
            {
                FVector ReturnDir = Owner.GetMovementComponent().Velocity.GetSafeNormal() * -ConfigDataAsset.Get().SlowDescentReturnSpeed;
                Owner.AddMovementInput(FVector(ReturnDir.X,ReturnDir.Y,MoveVelocity.Z));
            }
        } 
        Owner.GetMovementComponent().Velocity.Z = ConfigDataAsset.Get().SlowDescentSpeed;
        //Print(f"{Owner.GetMovementComponent().Velocity.Z = }");
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        Print("OnEndAbility");
        if(Owner != nullptr)
        {
            UCharacterMovementComponent CMC = Cast<UCharacterMovementComponent>(Owner.GetMovementComponent());
            if(IsValid(CMC))
            {
                //CMC.SetMovementMode(EMovementMode::MOVE_Walking);
                CMC.SetMovementMode(EMovementMode::MOVE_Falling);
            }
        }
        if(ConfigDataAsset.Get().SlowDescentSound_End.Get() != nullptr)
        {
            PlayAKSound(ConfigDataAsset.Get().SlowDescentSound_End.Get());
            Neon::StopSoundEvent(StartLoopSoundID);
        }
        RemoveGameplayCue(ConfigDataAsset.Get().SlowDescentJetGCTag);

        bInToggleMode = false;
        // 【可选】停止当前动画任务，防止姿态卡住
        Owner.StopAnimMontage();
    }

    UFUNCTION()
    void OnInputMoveChanged(FVector2D NewInput)
    {
        //ConfigDataAsset
        TObjectPtr<UAnimMontage> UsedMontage = nullptr;
        if(NewInput.Size() == 0.f)//没有移动
        {
            Print("没动");
            UsedMontage = ConfigDataAsset.Get().SlowDescentMontages[0]; 
        }
        else
        {
            // 1. 获取X和Y分量的绝对值
            const float X_Abs = Math::Abs(NewInput.X);
            const float Y_Abs = Math::Abs(NewInput.Y);
            // 2. 判断哪个轴的输入更强（主导轴）
            if (Y_Abs > X_Abs)
            {
                // 垂直方向输入更强
                if (NewInput.Y > 0)
                {
                    Print("↑");
                }
                else
                {
                    Print("↓");
                }
                UsedMontage = (NewInput.Y > 0 ? ConfigDataAsset.Get().SlowDescentMontages[1] : ConfigDataAsset.Get().SlowDescentMontages[2]); 
            }
            else
            {
                // 水平方向输入更强，或两者相等
                if (NewInput.X > 0)
                {
                    Print("→");
                }
                else
                {
                    Print("←");
                }
                UsedMontage = (NewInput.X > 0 ? ConfigDataAsset.Get().SlowDescentMontages[3] : ConfigDataAsset.Get().SlowDescentMontages[4]); 
            }
        }
        

        UNeonAbilityTask_PlayMontageAndWaitWithNotify SlowMOntageTask = CreatePlayMontageAndWaitWithNotify_AS(
            this,
            n"none",
            UsedMontage.Get(),
            1.f,
            NAME_None,
            false
            );
        SlowMOntageTask.ReadyForActivation();

    }

    int PlayAKSound(UAkAudioEvent AudioEvent)
	{
		return AkGameplay::PostEventAtLocation(AudioEvent, GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
	}


    // 判定松手的逻辑
    void HandleInitialRelease()
    {
        float HeldDuration = GetWorld().GetTimeSeconds() - ActivationStartTime;

        if (HeldDuration > ConfigDataAsset.Get().LongPressThreshold)
        {
            // 长按松开 -> 结束
        
            Print("长按松开 -> 结束 - Ending Ability",5.f,FLinearColor::Yellow);
            EndAbility();
        }
        else
        {
            // 短按松开 -> 开启 Toggle 模式
            bToggleModeActive = true;
        }
    }

    // 辅助函数：通过 Lyra 的方式检查按键是否还被按着
    bool IsInputPressed()
    {
        ALyraCharacter Character = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
        if (Character == nullptr) return false;

        APlayerController PC = Cast<APlayerController>(Character.GetController());
        if (PC == nullptr) return false;

        // 检查绑定到该技能的 Action 是否处于按下状态
        // 注意：你需要知道你的 InputMapping 里对应的 InputAction
        // 如果不方便获取 InputAction，请优先使用方案 A
        return PC.IsInputKeyDown(EKeys::SpaceBar); // 举例，如果是固定按键
    }

};