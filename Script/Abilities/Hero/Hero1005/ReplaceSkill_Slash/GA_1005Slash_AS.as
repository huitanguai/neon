

UENUM()
enum EHammerMontageType
{
    EHammerType_Open,
    EHammerType_Release,
    EHammerType_Close,
}


UCLASS()
class UGA_1005Slash_AS : UNeonGameplayAbility_Slash
{
    UPROPERTY(EditAnywhere,Category = "DataConfig")
    USlashDataAsset SlashData;
   
    ACharacter Owner;

    FVector OwnerLoc;

    APlayerController OwnerPC;

    FTimerHandle TraceHandle;

    FTimerHandle TraceDistanceTimerHandle;

    FVector SlashPointLoc;

    ADecal_1005 DecalActor;

    UAbilityTask_ApplyRootMotionMoveToForce MoveTask;

    UAbilityTask_WaitInputRelease WaitInputReleaseTask;

    UNeonAbilityTask_PlayMontageAndWaitWithNotify SlashStart;

    FTimerHandle SlashStartTimerHandle;

    FTimerHandle WaitChangeWeaponTimerHandle;

    UNeonSkillBarComponent NSBC;

    FTimerHandle ChangWeaponEndCallBackHandle;

    bool bIsTirggered = false;

    //是否需要設置角色朝向
    bool bIsRotatePlayer = false;

    bool bIsEndMontagePlayed = false;

    //突进后期处理材质
    ASkillPostProcessVolumeActor PostProcessVolumeActor;

    UAbilityTask_WaitDelay WaitDelayTask;
    
    UFUNCTION(BlueprintOverride)
    void NotifyAbilityActivateFailed(const FGameplayTagContainer& GameplayTags)
    {
        ShowSkillFailedUI();
    }
    UFUNCTION(BlueprintOverride)
    bool CanActivateAbility(FGameplayAbilityActorInfo ActorInfo, FGameplayAbilitySpecHandle Handle,
                            FGameplayTagContainer& RelevantTags) const
    {

        UHeroHeightStateComponent HHSC = Cast<ACharacter>(ActorInfo.AvatarActor.Get()).GetComponentByClass(UHeroHeightStateComponent);
        if(HHSC == nullptr)
        {
            Log("UHeroHeightStateComponent没有被正确挂载！UGA_1005Slash_AS_Line:61");
            return false;
        }
        if(Math::Abs(HHSC.TraceHeroHeight()) <= SlashData.Height) 
        {           
            float Distance = Math::Abs(HHSC.TraceHeroHeight());
            
            return false;
        }
        return true;
        

    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        Log("GA_1005Slash : ActivateAbility");
        //增加6秒强制结束保底策略
        WaitDelayTask = AngelscriptAbilityTask::WaitDelay(this,6.f);
        WaitDelayTask.OnFinish.AddUFunction(this,n"FinalCancelAbility");
        WaitDelayTask.ReadyForActivation();
        Owner = Cast<ACharacter>(GetOwningActorFromActorInfo());
        OwnerPC = Cast<APlayerController>(Owner.GetController());
        
        UNeonCharacterMovementComponentBase CMC = Cast<UNeonCharacterMovementComponentBase>(GetLyraCharacterFromActorInfo().GetMovementComponent());
        if(IsValid(CMC))
        {
            // 设置自定义移动模式为 CMOVE_Skill
            CMC.SetMovementMode(EMovementMode::MOVE_Custom, uint8(ENeonCustomMovementMode::CMOVE_Skill));
        }
        Owner.GetMovementComponent().Velocity = FVector(0,0,0);
        
        if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            NSBC = UNeonSkillBarComponent::FindSkillBarComp(Cast<ACharacter>(GetOwningActorFromActorInfo()).GetController());
            NSBC.SetActiveSlotIndexForEquip(0);
        }

        bIsRotatePlayer = true;

        //每隔一段时间选点一次
        if (!HasAuthority())
        {
            TraceHandle = System::SetTimerByName(this,n"LineTracePoint",0.05f,true);
        }
        
        WaitInputReleaseTask = AngelscriptAbilityTask::WaitInputRelease(this);
        WaitInputReleaseTask.ReadyForActivation();
        WaitInputReleaseTask.OnRelease.AddUFunction(this,n"WaitInputReleaseTaskOnRelease");

        if(SlashData.SmashStart.Get() != nullptr)
        {
            SlashStart = CreatePlayMontageAndWaitWithNotify_AS(this,n"SlashStartMontageTask",SlashData.SmashStart.Get());
            SlashStart.OnNotifyBegin.AddUFunction(this,n"SlashStartOnNotifyBegin");
            SlashStart.OnCancelled.AddUFunction(this,n"OnMontageCancel");
            //SlashStart.OnBlendOut.AddUFunction(this,n"OnMontageCancel");
            //打断切枪动画的等待时间
            SlashStartTimerHandle = System::SetTimerByName(this, n"SlashStartCallBack", 0.7f, bLooping = false);
        }
        //记录等待切换武器动画完成的时间戳
        WaitChangeWeaponTimerHandle = System::SetTimerByName(this, n"ChangeWeaponCallBack", 3.f, bLooping = false);
        //播放武器展开动画
        UAbilityTask_WaitDelay OpenFoldingHammerStartTask = AngelscriptAbilityTask::WaitDelay(this,0.5f);
        OpenFoldingHammerStartTask.OnFinish.AddUFunction(this,n"OpenFoldingHammerStartTaskOnFinish");
        OpenFoldingHammerStartTask.ReadyForActivation();
        
        //瞄准音效
        if(SlashData.AimSound.Get() != nullptr )
        {
            AkGameplay::PostEventAtLocation(SlashData.AimSound.Get(), GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
        }
        //瞄准表现gc
        FGameplayCueParameters GameplayCueParameter;
        AddGameplayCueWithParams(SlashData.SlashJetAimGCTag,GameplayCueParameter);
        //初始化相机mode
        InitCameraMode(SlashData.CurveArray, SlashData.CameraModeClass);
       
        
    }

    //显示技能失败提示
    UFUNCTION()
    void ShowSkillFailedUI() 
    {
        FText ActivationFailedText = NeonL10N::GetCodeText("ActivationFailed_Slash");
        FName UIResID = n"T_Skill_Hero005_002";
        ViewUtil::ShowSkillTips(ActivationFailedText, nullptr, UIResID);
    }
    //显示HUD提示UI ---------------------------------------------
   
    UFUNCTION(BlueprintOverride)
    void OnTick(float DeltaTime)
    {
        if(bIsRotatePlayer && Owner != nullptr)
        {
           Owner.SetActorRotation(FRotator(0.f,Owner.GetController().GetActorRotation().Yaw,0.f));
        }
        Owner.GetMovementComponent().Velocity = FVector(0,0,0);
    }
   
    UFUNCTION()
    void OpenFoldingHammerStartTaskOnFinish()
    {
        OpenFoldingHammer(Owner,EHammerMontageType::EHammerType_Open);
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        Log("GA_1005Slash : OnEndAbility");
        if(NSBC != nullptr)
        {
            NSBC.RemoveActiveSkillInst();
        }
        bIsEndMontagePlayed = false;
        if(Owner == nullptr)
        {
            Owner = Cast<ACharacter>(GetOwningActorFromActorInfo());
        }
        if(Owner != nullptr)
        {
            Cast<UCharacterMovementComponent>(Owner.GetMovementComponent()).SetMovementMode(EMovementMode::MOVE_Walking);
            OpenFoldingHammer(Owner,EHammerMontageType::EHammerType_Close);
        }
        bIsTirggered = false;

        if(PostProcessVolumeActor != nullptr)
        {
            PostProcessVolumeActor.DestroyActor();
            PostProcessVolumeActor = nullptr;
        }
         // 1) 先停所有Timer（不管是否有效都调用）
        System::ClearAndInvalidateTimerHandle(TraceHandle);
        System::ClearAndInvalidateTimerHandle(TraceDistanceTimerHandle);
        System::ClearAndInvalidateTimerHandle(SlashStartTimerHandle);
        System::ClearAndInvalidateTimerHandle(WaitChangeWeaponTimerHandle);
        System::ClearAndInvalidateTimerHandle(ChangWeaponEndCallBackHandle);

        // 2) 清理相机：停止所有本技能触发的shake + 还原camera mode
        ClearCameraHandlesByMapId(0);
        ClearCameraHandlesByMapId(1);

        

        // 3) 清理GC（Add过的都要Remove/Execute结束）
        FGameplayCueParameters P;
        ExecuteGameplayCueWithParams(SlashData.SlashJetAimGCTag, P);   // 如果你们项目约定 Execute=Remove，就用它
        ExecuteGameplayCueWithParams(SlashData.SlashJetStartGCTag, P); // 同上
        // 如果你们有 RemoveGameplayCue 接口，用 Remove 更明确：
        // RemoveGameplayCue(SlashData.SlashJetAimGCTag);
        // RemoveGameplayCue(SlashData.SlashJetStartGCTag);

        // 4) 终止任务（避免rootmotion/蒙太奇状态卡住）
        if (MoveTask != nullptr)
        {
            MoveTask.EndTask();   // 或者 ExternalCancel()
            MoveTask = nullptr;
        }
        if (WaitInputReleaseTask != nullptr)
        {
            WaitInputReleaseTask.EndTask();
            WaitInputReleaseTask = nullptr;
        }
        if (SlashStart != nullptr)
        {
            SlashStart.EndTask();
            SlashStart = nullptr;
        }

        // 5) 销毁贴花与后处理
        if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer && DecalActor != nullptr)
        {
            DecalActor.DestroyActor();
            DecalActor = nullptr;
        }
        if(PostProcessVolumeActor != nullptr)
        {
            PostProcessVolumeActor.DestroyActor();
            PostProcessVolumeActor = nullptr;
        }

        // 6) 恢复移动与朝向锁定
        bIsRotatePlayer = false;
        if(Owner == nullptr) Owner = Cast<ACharacter>(GetOwningActorFromActorInfo());
        if(Owner != nullptr)
        {
            Cast<UCharacterMovementComponent>(Owner.GetMovementComponent()).SetMovementMode(EMovementMode::MOVE_Walking);
            Owner.GetMovementComponent().Velocity = FVector(0,0,0);
        }

        // 7) UI/skillbar清理
        if(NSBC != nullptr) NSBC.RemoveActiveSkillInst();

        bIsEndMontagePlayed = false;
        bIsTirggered = false;
    }

    UFUNCTION()
    void OnMontageCancel(FName Info)
    {
        Log("GA_1005Slash : OnMontageCancel" + f"{Info=}");
        EndAbility();
    }

    UFUNCTION()
    void FinalCancelAbility()
    {
        Log("保底结束技能");
        EndAbility();
    }
    //打开折叠锤
    UFUNCTION()
    void OpenFoldingHammer(AActor OwnerActor,EHammerMontageType Type = EHammerMontageType::EHammerType_Open)
    {
        if(OwnerActor == nullptr) return;
        TArray<AActor> OutActors;
        Owner.GetAttachedActors(OutActors);
        if(!OutActors.IsEmpty())
        {
            TObjectPtr<UAnimMontage> UsedMontage;
            switch(Type)
            {
                case EHammerMontageType::EHammerType_Open:
                    UsedMontage = SlashData.HammerOpen.Get();
                    break;
                case EHammerMontageType::EHammerType_Release:
                    UsedMontage = SlashData.HammerRelease.Get();
                    break;
                case EHammerMontageType::EHammerType_Close:
                    UsedMontage = SlashData.HammerClose.Get();
                    break;
            }
            for(auto OutActor : OutActors)
            {
                if(OutActor.GetComponentByClass(USkeletalMeshComponent) == nullptr) continue;
                if(OutActor.GetComponentByClass(USkeletalMeshComponent).GetAnimInstance() == nullptr) continue;
                OutActor.GetComponentByClass(USkeletalMeshComponent).GetAnimInstance().Montage_Play(UsedMontage,1.f);
            }
        }
    }

    //设置目标点
    UFUNCTION()
    void SetSlashPointLocation(FVector Loc)
    {   
        SlashPointLoc = Loc;
    }

    //测量斜坡角度
    float GetAngleWithHorizontalPlane(const FVector InNormal)
    {
        const FVector UpVector = FVector::UpVector;
        const float DotProduct = InNormal.GetSafeNormal().DotProduct(UpVector);
        const float AngleRad = Math::Acos(DotProduct); 
        const float AngleDeg = Math::RadiansToDegrees(AngleRad);
        return AngleDeg;
    }
    //选点
    UFUNCTION()
    void LineTracePoint()
    {
        FHitResult OutHit;
        FCollisionQueryParams Params = FCollisionQueryParams::DefaultQueryParam;
        Params.AddIgnoredActor(Owner);
        FVector2D ViewSize2D = WidgetLayout::GetViewportSize();
        FVector WorldLoc,WorldDir;

        if(OwnerPC.DeprojectScreenPositionToWorld(ViewSize2D.X / 2,ViewSize2D.Y / 2,WorldLoc,WorldDir))
        {
            //判断点位是否再角度区间内
            FVector SafeStartVector = WorldDir.GetSafeNormal();
            FVector UpVector1 = FVector::UpVector * -1; 
            float AimAngle = Math::RadiansToDegrees(Math::Acos(UpVector1.DotProduct(SafeStartVector)));
            //正下方是0 ，平视是90
            //Print(f"{AimAngle = }");
            if(AimAngle >= 0 && AimAngle <= SlashData.SlashAngle)
            {           
                //选点射线
                System::LineTraceSingleByChannel(OutHit,WorldLoc,WorldLoc + WorldDir * 10000.f,ECollisionChannel::ECC_Camera,Params);
                //System::LineTraceSingleByChannel(OutHit,WorldLoc,WorldLoc + WorldDir * 10000.f,ECollisionChannel::ECC_Visibility,Params);
                if(SlashData.bIsDrawCollision)
                {
                    System::DrawDebugLine(WorldLoc, WorldLoc + WorldDir * 10000.f, FLinearColor::Red, 10.0f, 1);
                }
                //SlashPointLoc = OutHit.Location;//OutHit.Location 射线检测终点
                SetSlashPointLocation( OutHit.Location);               
            }
            else
            {              
                FVector Dir = Owner.GetActorForwardVector().RotateAngleAxis(90.f - SlashData.SlashAngle,Owner.GetActorRightVector().GetSafeNormal());
                System::LineTraceSingleByChannel(OutHit,WorldLoc,WorldLoc + Dir * 10000.f,ECollisionChannel::ECC_Camera,Params);
                if(SlashData.bIsDrawCollision)
                {
                    System::DrawDebugLine(WorldLoc, WorldLoc + Dir * 10000.f, FLinearColor::Red, 10.0f, 1);
                }
                SetSlashPointLocation( OutHit.Location);
            }
            FHitResult DownCapsultHitResult;
            DownCapsultHitResult.Normal = OutHit.Normal;
            
            for(int i = 1; i <= 10 ; i++)
            {
                //判断点位角度
                if(GetAngleWithHorizontalPlane(DownCapsultHitResult.Normal) >= 45.f)
                {  
                    FVector StartLoc = OutHit.Location + (Owner.GetActorLocation() - OutHit.Location).GetSafeNormal() * 200.f * i;
                    FVector EndLoc = StartLoc +  FVector(0,0,-10000); 
                    FCollisionShape DownCapsultCollisionShape;
                    DownCapsultCollisionShape.SetCapsule(10.f,95.f);
                    System::SweepSingleByChannel(DownCapsultHitResult,StartLoc,EndLoc,FQuat::Identity,ECollisionChannel::ECC_Camera,DownCapsultCollisionShape);
                    if(SlashData.bIsDrawCollision)
                    {

                        System::DrawDebugCapsule(DownCapsultHitResult.Location,95.f,10.f,FRotator::ZeroRotator,FLinearColor::Yellow,1.f);
                    }
                    SetSlashPointLocation(DownCapsultHitResult.Location);
                }
                else
                {
                    break;
                } 
            }
            //校验检测
            FHitResult CheckCapsultHitRes;
            FCollisionShape CheckCapsulCollisionShape;
            CheckCapsulCollisionShape.SetCapsule(51.f,96.f);

            if(GetAngleWithHorizontalPlane(OutHit.Normal) >= 45.f)
            {
                System::SweepSingleByChannel(CheckCapsultHitRes,Owner.GetActorLocation(),FVector(SlashPointLoc.X,SlashPointLoc.Y,SlashPointLoc.Z + 0.f),FQuat::Identity,ECollisionChannel::ECC_Camera,CheckCapsulCollisionShape);
                if(SlashData.bIsDrawCollision)
                {
                    System::DrawDebugCapsule(CheckCapsultHitRes.Location,96.f,50.f,FRotator::ZeroRotator,FLinearColor::Red,5.f);
                }
            }
            else
            {
                System::SweepSingleByChannel(CheckCapsultHitRes,Owner.GetActorLocation(),FVector(SlashPointLoc.X,SlashPointLoc.Y,SlashPointLoc.Z + 90.f),FQuat::Identity,ECollisionChannel::ECC_Camera,CheckCapsulCollisionShape);
                if(SlashData.bIsDrawCollision)
                {
                    System::DrawDebugCapsule(CheckCapsultHitRes.Location,96.f,50.f,FRotator::ZeroRotator,FLinearColor::Red,5.f);
                }
            }
            //校验射线点和胶囊体碰撞位置是否重合  
            //Print(f"{CheckCapsultHitRes.Location.Distance(SlashPointLoc) = }");
            if(CheckCapsultHitRes.Location.Distance(OutHit.Location) < 120.f)
            {
                SetSlashPointLocation(CheckCapsultHitRes.Location);
            }
            else
            {
                //不满足说明是校验胶囊体撞到东西了，那么就向下做检测
                FHitResult FinalHitRes;
                FVector StartLoc = CheckCapsultHitRes.Location + (Owner.GetActorLocation() - CheckCapsultHitRes.Location).GetSafeNormal() * 500.f;
                FVector EndLoc = StartLoc +  FVector(0,0,-10000);
                System::SweepSingleByChannel(FinalHitRes,CheckCapsultHitRes.Location,EndLoc,FQuat::Identity,ECollisionChannel::ECC_Camera,CheckCapsulCollisionShape);
                if(SlashData.bIsDrawCollision)
                {
                    System::DrawDebugCapsule(CheckCapsultHitRes.Location,96.f,50.f,FRotator::ZeroRotator,FLinearColor::Red,5.f);
                }
                SetSlashPointLocation(FinalHitRes.Location);
            }
        }
        //生成贴花actor
        if(DecalActor == nullptr)
        {
            if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
            {
                if(SlashData.AimDecal == nullptr) return;
                DecalActor = SpawnActor(SlashData.AimDecal,SlashPointLoc);
            }
        }
        else
        {
            DecalActor.CurrentLocation = SlashPointLoc;
        }
    }
    //检测并造成伤害
    UFUNCTION()
    void AttackEffect()
    {
        if(HasAuthority())
        {
            //trace character
            TArray<AActor> HitCharacters;
            //检测范围（震慑范围）
            HitCharacters = SpawnDamageTraceCollision(GetOwningActorFromActorInfo().GetActorLocation(),SlashData.DeterrenceRadius,SlashData.bIsDrawCollision);
            for(auto HitActor : HitCharacters)
            {
                ANeonAICharacter HitPawn = Cast<ANeonAICharacter>(HitActor);
                if(!HitCharacters.IsEmpty() && IsValid(HitPawn))
                {
                    if(HitPawn.GetRoleType() != ERoleType::Monster) continue;
                    FNeonDamageContext DamageContext;
                    DamageContext.CommonDamageInfo = SlashData.SlshCommonDamageConfig;
                    DamageContext.DamageTypeTag = SlashData.DamageTag;
                    DamageContext.Damage = SlashData.SlashDamage;
                    if(SlashData.DamageFalloffCurve != nullptr)
                    {
                        float MaxRange = Math::Max(1.f, SlashData.DamageRadius);
                        float Distance = Owner.GetActorLocation().Distance(HitPawn.GetActorLocation());
                        float DistanceRatio = Math::Clamp(Distance / MaxRange, 0.f, 1.f);
                        float DamageScale = SlashData.DamageFalloffCurve.Get().GetFloatValue(DistanceRatio);
                        DamageContext.Damage *= Math::Max(0.f, DamageScale); 
                        Log(f"{HitActor=}"+ f"{DamageContext.Damage=}"+ f"{DistanceRatio=}" + f"{Distance=}" + f"{MaxRange=}"+ f"{DamageScale=}");
                    }
                    DamageContext.Instigator = GetOwningActorFromActorInfo();
                    // DamageContext.CommonDamageInfo.AttackLevel = SlashData.AttackLevel;
                    DamageContext.DamageCauserExtendInfo.CauserOrigin = GetOwningActorFromActorInfo().GetActorLocation();
                    DamageContext.DamageCauserExtendInfo.DamageRadius = SlashData.DamageRadius;
                    
                    UNeonHitCommon::ApplyDamage(HitPawn,DamageContext);
                    //震屏效果
                    //给AI挂恐惧BUFF
                    AddFearBuff(HitPawn);
                }
            }
        }
    }
    void AddFearBuff(AActor Target)
    {
        FBuffConfig FearConfig;
        FearConfig.BuffClass = SlashData.FearBuffClass;
        FearConfig.BuffType = ENeonBuffType::Fear;
        FearConfig.Duration = SlashData.FearDuration;
        //恐惧HitResult字段写在context里
        FBuffContext Context;
        //施加恐惧Buff
        UNeonBuffManagerSubsystem::Get().AddBuff(Target, FearConfig, Context);
    }

    //冲刺逻辑
    UFUNCTION()
    void DashToPoint()
    {
        bIsRotatePlayer = false;
        System::ClearAndInvalidateTimerHandle(TraceHandle);
        //Slash
        float Distance = Owner.GetActorLocation().Distance(SlashPointLoc);
        float FinalDistance = Math::Clamp(Distance/SlashData.MoveSpeed,SlashData.MoveSpeedRange_Min,SlashData.MoveSpeedRange_Max);

        MoveTask = ApplyRootMotionMoveToForce_AS(this,n"none",SlashPointLoc,FinalDistance,false,EMovementMode::MOVE_Custom,false,nullptr,ERootMotionFinishVelocityMode::SetVelocity,FVector(0,0,0),0.f);
        MoveTask.OnTimedOutAndDestinationReached.AddUFunction(this,n"MoveTaskOnTimedOutAndDestinationReached");
        MoveTask.OnTimedOut.AddUFunction(this,n"MoveTaskOnTimedOut");
        MoveTask.ReadyForActivation();

        UNeonAbilityTask_PlayMontageAndWaitWithNotify DashMontageTask = CreatePlayMontageAndWaitWithNotify_AS(this,n"DashMontage",SlashData.SmashLoop);
        DashMontageTask.OnCancelled.AddUFunction(this,n"OnMontageCancel");
        DashMontageTask.ReadyForActivation();
        
        //结束瞄准表现gc
        FGameplayCueParameters GameplayCueParameterAim;
        ExecuteGameplayCueWithParams(SlashData.SlashJetAimGCTag,GameplayCueParameterAim);
        //冲刺表现gc
        UAbilitySystemComponent ASC = GetAbilitySystemComponentFromActorInfo();
        FGameplayCueParameters GameplayCueParameter;
        //ExecuteGameplayCueWithParams(SlashData.SlashJetStartGCTag,GameplayCueParameter);
        AddGameplayCueWithParams(SlashData.SlashJetStartGCTag,GameplayCueParameter);
        
        TraceDistanceTimerHandle = System::SetTimerByName(this,n"TraceDistance",SlashData.TraceInterval,true);

        if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer && DecalActor != nullptr)
        {
            DecalActor.DestroyActor();
            DecalActor = nullptr;
        }
        //冲刺音效
        if(SlashData.MoveSound.Get() != nullptr)
        {
            AkGameplay::PostEventAtLocation(SlashData.MoveSound.Get(), GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
        }
        //冲刺角色音效
        if(SlashData.HeroMoveSound.Get() != nullptr)
        {
            AkGameplay::PostEventAtLocation(SlashData.HeroMoveSound.Get(), GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
        }

        // //冲刺相机效果
        ActivateCameraShakeByMapId(0);
        // 冲刺后处理效果
        SpawnAndAttachPostProcessVolume(SlashData.DistortionMaterial.Get());
        //生成后处理效果
        if(!SlashData.ParameterMap.IsEmpty() && PostProcessVolumeActor != nullptr)
        {
            PostProcessVolumeActor.ActivatePostProcessEffect(1.f,SlashData.ParameterMap,2.f);
        }

    }  


    UFUNCTION()
    void WaitInputReleaseTaskOnRelease(float32 TimeHeld)
    {
        if(MoveTask != nullptr) return;
        if(bIsEndMontagePlayed) return;

        if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            StartDash();
        }
    }

    

    //等待武器拔出完成
    UFUNCTION()
    void StartDash()
    {
        float ElapsedTime = System::GetTimerElapsedTimeHandle(WaitChangeWeaponTimerHandle);
        if(ElapsedTime >= 0.5f)//如果按下的时间长于武器拔出时间，那就正常dash逻辑
        {
                
                LineTracePoint();
                System::ClearAndInvalidateTimerHandle(TraceHandle);
                //同步服務器位置
                UNeonAbilityNetworkHelperComponent NetworkHelperComp = UNeonAbilityNetworkHelperComponent::FindNetworkHelperComponent(GetAvatarActorFromActorInfo());
                FHitResult HitResult;
                HitResult.ImpactPoint = SlashPointLoc;
                FNeonAbilityNetEventPayload EventPayload;
                EventPayload.HitResult = HitResult;
                NetworkHelperComp.SendEventToServer(GetAbilityTags().First(),EventPayload);
                DashToPoint();
            
        }
        else
        {
            //时间小于0.5s,武器拔不出来就dash了
            ChangWeaponEndCallBackHandle = System::SetTimerByName(this,n"ChangWeaponEndCallBack",0.5f - ElapsedTime,false);
        }
    }


    UFUNCTION()
    void ChangWeaponEndCallBack()
    {
        LineTracePoint();
        System::ClearAndInvalidateTimerHandle(TraceHandle);
        //同步服務器位置
        UNeonAbilityNetworkHelperComponent NetworkHelperComp = UNeonAbilityNetworkHelperComponent::FindNetworkHelperComponent(GetAvatarActorFromActorInfo());
        FHitResult HitResult;
        HitResult.ImpactPoint = SlashPointLoc;
        FNeonAbilityNetEventPayload EventPayload;
        EventPayload.HitResult = HitResult;
        NetworkHelperComp.SendEventToServer(GetAbilityTags().First(),EventPayload);
        DashToPoint();
        System::ClearAndInvalidateTimerHandle(ChangWeaponEndCallBackHandle);
    }

    //服务器回调通知
    UFUNCTION(BlueprintOverride)
    void OnAbilityNetWorkCompCallBack(FNeonAbilityNetEvent EventData)
    {
        SlashPointLoc = EventData.Payload.HitResult.ImpactPoint;
        SetSlashPointLocation(EventData.Payload.HitResult.ImpactPoint);
        DashToPoint();
    }

    //冲刺结束
    UFUNCTION()
    void MoveTaskOnTimedOutAndDestinationReached()
    {
        Log("GA_1005Slash_AS: MoveTaskOnTimedOutAndDestinationReached ");
        MoveTask = nullptr;
    }
    UFUNCTION()
    void MoveTaskOnTimedOut()
    {
        Log("GA_1005Slash_AS: c ");
        MoveTask = nullptr;
    }


    UFUNCTION()
    void TraceDistance()
    {
        float Distance = Owner.GetActorLocation().Distance(SlashPointLoc);
        //Print(f"{Distance = }");
        if(Distance <= SlashData.MontagePlayDistance)
        {
            //Print("ok!!!");
            System::ClearAndInvalidateTimerHandle(TraceDistanceTimerHandle);
            //创建下砸动画
            UNeonAbilityTask_PlayMontageAndWaitWithNotify EndMontageTask = CreatePlayMontageAndWaitWithNotify_AS(this,n"EndMontageTask",SlashData.SmashEnd.Get(),1.3f);
            EndMontageTask.OnCompleted.AddUFunction(this,n"EndMontageTaskOnCompleted");
            EndMontageTask.OnNotifyBegin.AddUFunction(this,n"EndMontageTaskOnNotifyBegin");
            EndMontageTask.OnCancelled.AddUFunction(this,n"OnMontageCancel");
            EndMontageTask.ReadyForActivation();
            bIsTirggered = true;
        }
    }
    
    UFUNCTION()
    void EndMontageTaskOnCompleted(FName EndMontageName)
    { 
        EndAbility();
    }

    UFUNCTION()
    void EndMontageTaskOnNotifyBegin(FName BeginName)
    {
        if(BeginName == "EndMontage")
        {
            bIsEndMontagePlayed = true;
            if(HasAuthority())
            {
                AttackEffect();
            }   
            //结束音效
            if(SlashData.LandSound.Get() != nullptr )
            {
                AkGameplay::PostEventAtLocation(SlashData.LandSound.Get(), GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
            }
        }
            

        if(BeginName == "ReleaseHammer")
        {
            OpenFoldingHammer(Owner,EHammerMontageType::EHammerType_Release);

        }
        if(BeginName == "CloseHammer")
        {
            OpenFoldingHammer(Owner,EHammerMontageType::EHammerType_Close);
        }
        if(BeginName == "CancelJetNS")
        {
            //结束冲刺表现gc
            FGameplayCueParameters GameplayCueParameter;
            ExecuteGameplayCueWithParams(SlashData.SlashJetStartGCTag,GameplayCueParameter);
        }

        if(BeginName == "SecondCameraShakeStart")
        {
            ClearCameraHandlesByMapId(0);
            ActivateCameraShakeByMapId(1);
            //结束第一段后处理效果
            if(!SlashData.ParameterMap.IsEmpty() && PostProcessVolumeActor != nullptr)
            {
                PostProcessVolumeActor.DestroyActor();
            }
            //开始第二段后处理
            //生成后处理效果
            SpawnAndAttachPostProcessVolume(SlashData.SlashMaterial.Get());
            if(!SlashData.ParameterMap.IsEmpty() && PostProcessVolumeActor != nullptr)
            {
                PostProcessVolumeActor.ActivatePostProcessEffect(1.f,SlashData.ParameterMap,2.f);
            }
          
        }
        if(BeginName == "SecondCameraShakeStop")
        {
            ClearCameraHandlesByMapId(1);
        }
    }

    UFUNCTION()
    void SlashStartOnNotifyBegin(FName BeginName)
    {
        if(BeginName =="ReleaseSkill")
        {
            if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
            {       
                LineTracePoint();
                System::ClearAndInvalidateTimerHandle(TraceHandle);
                //同步服務器位置
                UNeonAbilityNetworkHelperComponent NetworkHelperComp = UNeonAbilityNetworkHelperComponent::FindNetworkHelperComponent(GetAvatarActorFromActorInfo());
                FHitResult HitResult;
                HitResult.ImpactPoint = SlashPointLoc;
                FNeonAbilityNetEventPayload EventPayload;
                EventPayload.HitResult = HitResult;
                NetworkHelperComp.SendEventToServer(GetAbilityTags().First(),EventPayload);
                DashToPoint();
            }
        }
       
        if(BeginName == "OpenHammer")
        {
            OpenFoldingHammer(Owner,EHammerMontageType::EHammerType_Open);
        }

    }

    UFUNCTION()
    void SlashStartCallBack()
    {
        System::ClearAndInvalidateTimerHandle(SlashStartTimerHandle);
        if(bIsTirggered == false)
        {
            SlashStart.ReadyForActivation(); 
        }   
    }

    UFUNCTION()
    void ChangeWeaponCallBack()
    {
        System::ClearAndInvalidateTimerHandle(WaitChangeWeaponTimerHandle);
    }


    //生成后处理体  
    UFUNCTION()
    void SpawnAndAttachPostProcessVolume(UMaterialInterface InMaterial)
    {
        if(!HasAuthority())
        {
            if(SlashData.PostProcessActorClass == nullptr || SlashData.DistortionMaterial == nullptr || Owner == nullptr ) return;
            PostProcessVolumeActor = SpawnActor(SlashData.PostProcessActorClass,Owner.GetActorLocation());
            PostProcessVolumeActor.AttachToActor(Owner,NAME_None,EAttachmentRule::SnapToTarget);
            PostProcessVolumeActor.InitPostProcessMaterial(InMaterial);
        }
    }
};
