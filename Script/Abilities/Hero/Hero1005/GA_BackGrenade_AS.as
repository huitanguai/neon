struct FProjectileDirectionConfig
{
    // 中心水平角度（Degree，相对于角色正前方，0 = 前方, 180 = 后方）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile")
    float CenterYaw = 230.f; 

    // 水平角度偏差，例如 20 = 在 CenterYaw ±20 范围内随机
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile")
    float YawHalfRange = 10.f;

    // 中心垂直角
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile")
    float CenterPitch = 45.f;

    // 垂直角偏差
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile")
    float PitchHalfRange = 0.f;

    // 发射速度范围（m/s）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile")
    float MinSpeed = 6.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile")
    float MaxSpeed = 8.f;

    // 一次发射的导弹数量
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile")
    int32 ProjectilePerShot = 3;

    // // 一次内多枚导弹的延迟
    // UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile")
    // float DelayBetweenProjectiles = 0.05f;

    // 发射位置相对于角色位置的偏移
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile")
    FVector PositionOffset = FVector(0.f, 0.f, 0.f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Projectile")
	FDataRegistryId ProjectileID;
    //首次发射延迟时间
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile")
    float FirstDelay = 0.f;
    //每枚导弹发射间隔
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile")
    float DelayBetweenProjectiles = 0.1f;
    //导弹发射次数
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile")
    int32 LaunchTimes = 1;

    // 获取随机Yaw
    float GetRandomYaw() const
    {
        return Math::RandRange(CenterYaw - YawHalfRange, CenterYaw + YawHalfRange);
    }

    // 获取随机Pitch
    float GetRandomPitch() const
    {
        return Math::RandRange(CenterPitch - PitchHalfRange, CenterPitch + PitchHalfRange);
    }
}
USTRUCT()
struct FWaitDelayParams
{
    //发射轮次数
    int32 Times;
    //每轮发射次数
    int32 PerShotTimes;
    //间隔时间
    float Delay;
    //索引
    int32 Index;
    ALyraCharacter Character;
    TArray<FProjectileDirectionConfig> DirectionConfigs;
    FDataRegistryId ProjectileID;
    bool bLastTimes = false;
    bool bCanEndAbility = false;

    int32 CurrentGroupIndex;
    int32 CurrentBurstIndex;

    int32 GroupIndex; // 哪一个发射方向 (0, 1, 2...)
    int32 ShotIndex;  // 该方向的第几发导弹
};

class UScriptGameplayAbility_BackGrenade_AS : UNeonSkillGameplayAbilityBase
{
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Projectile")
    TArray<FProjectileDirectionConfig> AirDirectionConfigs;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Projectile")
    TArray<FProjectileDirectionConfig> GroundDirectionConfigs;

    private int32 ActiveTaskCount = 0; // 用于追踪是否所有序列都完成了

    // // 每轮方向发射间隔
    // UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Projectile")
    // float FireInterval = 0.2f;

    // // 发射持续时间
    // UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Projectile")
    // float FireDuration = 2.0f;
     
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Projectile")
	bool bDebugLine = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Components")
    UAnimationAsset BackGrenadeAnimation_Open;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Components")
    UAnimationAsset BackGrenadeAnimation_Close;

    default IsTickOnBegin = true;
    default TickRate = 0.2f;


    float SKillTime = 0.f;

    private UBackGrenadeComponent BackGrenadeComp;

    //Camera Params---------------------------------
    //相机模式class
    UPROPERTY(EditDefaultsOnly,Category = "Camera")
    TSubclassOf<UNeonCameraMode> CameraModeClass;
    UPROPERTY(EditDefaultsOnly,Category = "Camera")
    TArray<FCameraType> CurveArray;
    //------------------------------------------

    //切换技能模式高度
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Trace")
    float SwitchSkillSModeHeightDistance = 500.f;

    //音效
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Audio")
    TObjectPtr<UAkAudioEvent> AudioEvent;
    //发射角色语音音效
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Audio")
    TObjectPtr<UAkAudioEvent> HeroActivateEvent;


    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        ALyraCharacter Character = GetLyraCharacterFromActorInfo();
        if(!IsValid(Character)) return;

        FireOnce();
        InitCameraMode(CurveArray, CameraModeClass);
        ActivateCameraShakeByMapId(0);
        OpenBackGrenade(true);
        BackGrenadeComp = Character.GetComponentByClass(UBackGrenadeComponent);

        //播放音效
        if(HeroActivateEvent != nullptr)
        {
            AkGameplay::PostEventAtLocation(HeroActivateEvent, GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
        }
        
	}
    // 播放背部手榴弹打开动画
    UFUNCTION()
    void OpenBackGrenade(bool bIsOpen)
    {
        UAnimationAsset AnimationToPlay = bIsOpen ? BackGrenadeAnimation_Open : BackGrenadeAnimation_Close;
        TArray<USkeletalMeshComponent> OutComponents;
        ALyraCharacter Character = GetLyraCharacterFromActorInfo();
        OutComponents = Character.GetComponentsByClass(USkeletalMeshComponent);
        for(auto BackGrenade : OutComponents)
        {
            if(BackGrenade == Character.Mesh) continue;
            if(BackGrenade != nullptr && AnimationToPlay != nullptr)
            {
                BackGrenade.PlayAnimation(AnimationToPlay,false);
            }
        }
    }
    void LaunchProjectiles(int32 DirectionIndex, ALyraCharacter Character,bool bAir,const TArray<FProjectileDirectionConfig>& DirectionConfigs,const FDataRegistryId& ProjectileID)
    {
        if (!DirectionConfigs.IsValidIndex(DirectionIndex)) 
        {
            return;
        }

        UNeonProjectileComponent ProjectileComponent = GetProjectileComponent();
        if (!IsValid(ProjectileComponent))
        {
            return;
        }

        const FProjectileDirectionConfig& DirConfig = DirectionConfigs[DirectionIndex];

        // 随机角度
        float RandomYawOffset   = DirConfig.GetRandomYaw();
        float RandomPitchOffset = DirConfig.GetRandomPitch();

        // 获取角色当前旋转
        FRotator CharacterRotation = Character.GetActorRotation();
        // 从角色右方向得到基准旋转
        FRotator RightRotation = Character.GetActorRightVector().Rotation();
        // 构造局部偏移旋转（相对于右方向）
        float RealRandomPitchOffset = RandomPitchOffset;
        if(bAir)
        {
            RealRandomPitchOffset = -RandomPitchOffset;
        }

        FRotator LocalOffsetRotation(RealRandomPitchOffset, -RandomYawOffset, 0.f);
        // 合成旋转：在右方向的基础上加上偏移
        FRotator FinalRotation;
        FinalRotation.Pitch = LocalOffsetRotation.Pitch + RightRotation.Pitch;
        FinalRotation.Yaw   = LocalOffsetRotation.Yaw   + RightRotation.Yaw;
        FinalRotation.Roll  = LocalOffsetRotation.Roll  + RightRotation.Roll;
        // 角度归一化，避免超过 ±180
        FinalRotation.Normalize();

        // 生成位置
        FVector BackpackLoc = (BackGrenadeComp == nullptr) ? Character.GetActorLocation() : BackGrenadeComp.GetWorldLocation();
        FVector SpawnLocation = BackpackLoc + CharacterRotation.RotateVector(DirConfig.PositionOffset);
        
        float LaunchSpeed = Math::RandRange(DirConfig.MinSpeed, DirConfig.MaxSpeed)*100;

        FProjectileLaunchParams LaunchParams = FProjectileLaunchParams();
        LaunchParams.LaunchVelocity = LaunchSpeed;
        Log("LaunchProjectiles RandomYawOffset:" + RandomYawOffset + " RandomPitchOffset:" + RandomPitchOffset + " LaunchSpeed: " + LaunchSpeed);
        if(bDebugLine)
        {
            // --- 画线 START ---
            FVector Forward = CharacterRotation.Vector(); // 世界方向单位向量
            FVector Start = Character.GetActorLocation();
            FVector Left = CharacterRotation.GetRightVector();
            int32 Length = 200;
            Start = Start - Forward * Length; // 200cm 长
            FVector End = Start + Forward * Length * 2; // 200cm 长
            System::DrawDebugLine(Start, End, FLinearColor::Blue, 10.0f, 1);
            FVector LeftStart = Character.GetActorLocation() - Left * Length;
            FVector LeftEnd = Character.GetActorLocation() + Left * Length;
            System::DrawDebugLine(LeftStart, LeftEnd, FLinearColor::Yellow, 10.0f, 1);

            FVector TraceStart = SpawnLocation;
            FVector TraceDir = FinalRotation.Vector();
            FVector TraceEnd = TraceStart + TraceDir * 100000.0f; // 向前 100m  
            System::DrawDebugLine(TraceStart, TraceEnd, FLinearColor::White, 10.0f, 1);
            // --- 画线 END ---
        }

        SpawnLocation = Character.Mesh.GetSocketLocation(n"hp_skill1");//spine_04_Q1SkillSocket
        FTransform SpawnTransform = FTransform();
        SpawnTransform.SetLocation(SpawnLocation);
        SpawnTransform.SetRotation(FinalRotation);
        //Neon::FindSafeSphereSpawnLocation(SpawnTransform, 10.0f, 50.0f);
        
        LaunchParams.SpawnTransform = SpawnTransform;
        LaunchParams.RegistryId = ProjectileID;

        ProjectileComponent.PredictLaunchGrenade(LaunchParams);

        //播放音效
        if(AudioEvent != nullptr)
        {
            AkGameplay::PostEventAtLocation(AudioEvent, GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
        }
        
    }

    UFUNCTION()
    void FireOnce()
    {
        if(HasAuthority()) return;
        ALyraCharacter Character = GetLyraCharacterFromActorInfo();
        if(!IsValid(Character))
        {
            return;
        }
        UCharacterMovementComponent CMC = Cast<UCharacterMovementComponent>(Character.GetMovementComponent());
        if(!IsValid(CMC))
        {
            return;
        }

        // 初始启动：开启 N 条发射轨道（根据 Ground/Air 较长的那个来决定轨道数，通常两边是对等的）
        int32 MaxGroups = Math::Max(GroundDirectionConfigs.Num(), AirDirectionConfigs.Num());
        ActiveTaskCount = MaxGroups;

        for (int32 i = 0; i < MaxGroups; i++)
        {
            ScheduleNextShot(i, 0);
        }
    }
    void ScheduleNextShot(int32 GroupIdx, int32 ShotIdx)
    {
        // 【实时检查】每一发等待前都检查当前是在地上还是空中
        bool bCurrentAir = TraceHeroHeight();
        const TArray<FProjectileDirectionConfig>& CurrentConfigs = bCurrentAir ? AirDirectionConfigs : GroundDirectionConfigs;

        // 越界检查：如果当前状态下没有这一组，或者这一组已经发完了
        if (!CurrentConfigs.IsValidIndex(GroupIdx) || ShotIdx >= CurrentConfigs[GroupIdx].LaunchTimes)
        {
            CheckAndEndAbility();
            return;
        }

        const FProjectileDirectionConfig& DirConfig = CurrentConfigs[GroupIdx];
        float Delay = (ShotIdx == 0) ? DirConfig.FirstDelay : DirConfig.DelayBetweenProjectiles;

        // 只传递索引，不传递状态
        FInstancedStruct Params;
        Params.InitializeAs(FWaitDelayParams);
        auto& P = Params.GetMutable(FWaitDelayParams);
        P.GroupIndex = GroupIdx;
        P.ShotIndex = ShotIdx;

        UNeonAbilityTask_WaitDelayWithParam Task = NeonAbilitySystem::AngelScriptCreateWaitDelay(this, Delay, Params);
        Task.OnFinishDelegate.AddUFunction(this, n"ExecuteShotAndContinue");
        Task.ReadyForActivation();
    }
     UFUNCTION()
    void ExecuteShotAndContinue(FInstancedStruct& Params)
    {
        auto& P = Params.Get(FWaitDelayParams);
        int32 GroupIdx = P.GroupIndex;
        int32 ShotIdx = P.ShotIndex;

        // 【再次实时检查】发射这一刻的状态
        bool bNowAir = TraceHeroHeight();
        const TArray<FProjectileDirectionConfig>& CurrentConfigs = bNowAir ? AirDirectionConfigs : GroundDirectionConfigs;

        if (CurrentConfigs.IsValidIndex(GroupIdx))
        {
            // 确保发射次数没超标（防止状态切换后新状态的次数比旧状态少）
            if (ShotIdx < CurrentConfigs[GroupIdx].LaunchTimes)
            {
                for(int i = 0; i < CurrentConfigs[GroupIdx].ProjectilePerShot; i++)
                {
                    // 使用当前最新的状态发射
                    LaunchProjectiles(GroupIdx, GetLyraCharacterFromActorInfo(), bNowAir, CurrentConfigs, CurrentConfigs[GroupIdx].ProjectileID);
                }
            }
        }
        // 递归：安排下一发
        ScheduleNextShot(GroupIdx, ShotIdx + 1);
    }
    void CheckAndEndAbility()
    {
        ActiveTaskCount--;
        if (ActiveTaskCount <= 0)
        {
            OpenBackGrenade(false);
            EndAbility();
        }
    }

    UFUNCTION()
    UNeonProjectileComponent GetProjectileComponent() 
    {
        UNeonProjectileComponent ProjectileComponent = GetAvatarActorFromActorInfo().GetComponentByClass(UNeonProjectileComponent);
        // Output log
        if (ensure(IsValid(ProjectileComponent), GetAvatarActorFromActorInfo().GetName() + " without Grenade Component"))
        {
            
        }
        return ProjectileComponent;
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        SKillTime = 0.f;
        ClearCameraHandlesByMapId(0);
    }

    UFUNCTION(BlueprintOverride)
    void OnTick(float DeltaTime)
    {
    }
    //检测角色离地间距
    UFUNCTION()
    bool TraceHeroHeight()
    {
        UHeroHeightStateComponent HHSC = GetOwningActorFromActorInfo().GetComponentByClass(UHeroHeightStateComponent);
        if(HHSC != nullptr)
        {
            return HHSC.TraceHeroHeight() > SwitchSkillSModeHeightDistance ?  true : false;
        }
        return false;
    }
};
