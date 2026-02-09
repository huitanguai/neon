
class UGA_ElectromagneticAnchor_AS : UNeonGameplayAbility_Slash
{
   

    UPROPERTY()
    TObjectPtr<UElectromagneticAnchorDataAsset> ElectromagneticAnchorDataAsset;

    ANeonCharacterBase OwningNeonCharacter;
    //扔电磁锚动画任务
    UNeonAbilityTask_PlayMontageAndWaitWithNotify ThrowMontageTask;

    UAbilityTask_WaitInputRelease WaitInputReleaseTask;
    //q3技能替换模型
    USkeletalMeshComponent ReplaceSkillComponent;

    UNeonProjectileComponent ProjectileComponent;


    //保存技能激活前手持武器状态
    bool bIsHeroHasWeapon;

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        InitHeroData();
        //监听松手task
        WaitInputReleaseTask = AngelscriptAbilityTask::WaitInputRelease(this);
        WaitInputReleaseTask.OnRelease.AddUFunction(this,n"WaitInputReleaseTaskOnInputReleased");
        WaitInputReleaseTask.ReadyForActivation();
        //ShowPathPrediction();
        //开始播放音效
        if(ElectromagneticAnchorDataAsset.Get().ThrowAnchorSoundEvent != nullptr)
        {
            AkGameplay::PostEventAtLocation(ElectromagneticAnchorDataAsset.Get().ThrowAnchorSoundEvent, GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
        }

        //抛物线指示器特效
        UNeonProjectileComponent ProjectileTipComponent = OwningNeonCharacter.GetComponentByClass(UNeonProjectileComponent);
        if(ProjectileTipComponent != nullptr)
        {
            FDataRegistryId EmptyId ;
            EmptyId.ItemName = FName("10053");
            EmptyId.RegistryType.Name = FName("GrenadeType");
            FName SocketName = FName(""); 
            ProjectileTipComponent.EnablePathPrediction(true,OwningNeonCharacter.Mesh,SocketName,EmptyId,FVector(0.f,20.f,70.f));
        }
        
        
    }
    //初始化角色数据
    UFUNCTION()
    void InitHeroData()
    {
        OwningNeonCharacter = Cast<ANeonCharacterBase>(GetOwningActorFromActorInfo());
        ProjectileComponent = GetAvatarActorFromActorInfo().GetComponentByClass(UNeonProjectileComponent);
        bIsHeroHasWeapon = !OwningNeonCharacter.GetCurrentPlayerIsEmptyHand();
        if(ElectromagneticAnchorDataAsset.Get().WeaponComponentClass != nullptr)
        {
            ReplaceSkillComponent = OwningNeonCharacter.GetComponentByClass(ElectromagneticAnchorDataAsset.Get().WeaponComponentClass);
        }
        SetMovementModeWhenActivateAbility();
    }
    //显示提示抛物线特效
    //UNeonProjectileComponent::EnablePathPrediction
    UFUNCTION()
    void ShowPathPrediction()
    {
        if(HasAuthority()) return;
        if(OwningNeonCharacter != nullptr)
        {
            UNeonProjectileComponent ProjectileComp = OwningNeonCharacter.GetComponentByClass(UNeonProjectileComponent);
            ProjectileComp.EnablePathPrediction(true,OwningNeonCharacter.Mesh,n"spine_04",ElectromagneticAnchorDataAsset.Get().ProjectilePathRegistryId,FVector(100.f,100.f,100.f));
        }
    }

    UFUNCTION()
    void ThrowMontageTaskOnNotifyBegin(FName NotifyName)
    {
        if(NotifyName == n"ThrowAnchor")
        {
            //换绑模型
            if(OwningNeonCharacter != nullptr)
            {
                if(ReplaceSkillComponent != nullptr && ElectromagneticAnchorDataAsset.Get().AnchorAttachSocketName != NAME_None)
                {
                    //切枪
                    if(bIsHeroHasWeapon)//判断是否空手
                    {
                        ULyraEquipmentManagerComponent::FindEquipmentManagerComp(OwningNeonCharacter).ChangePlayerToEmptyHand(true);
                    }
                    ReplaceSkillComponent.AttachToComponent(OwningNeonCharacter.Mesh,ElectromagneticAnchorDataAsset.Get().AnchorAttachSocketName,EAttachmentRule::KeepRelative);
                    
                } 
            }
        }
        //已经将模型扔出去了
        if(NotifyName == n"EndThrowAnchor")
        {
            if(ReplaceSkillComponent != nullptr)
            {
                ReplaceSkillComponent.AttachToComponent(OwningNeonCharacter.Mesh,ElectromagneticAnchorDataAsset.Get().HeroAttachSocketName,EAttachmentRule::KeepRelative);
                ReplaceSkillComponent.SetHiddenInGame(true);
                LaunchElectromagneticAnchor();
            }
        }
        if(NotifyName == n"EndAbility")
        {
            //武器退栈
            if(bIsHeroHasWeapon)
            {
                ULyraEquipmentManagerComponent::FindEquipmentManagerComp(GetAvatarActorFromActorInfo()).RemoveActiveWeaponInst();
            }
            //EndAbility();
        }

    }
    UFUNCTION()
    void ThrowMontageTaskOnBlendOut(FName NotifyName)
    {
        Print("ThrowMontageTaskOnBlendOut");
    }
    //松手回调 释放技能
    UFUNCTION()
    void WaitInputReleaseTaskOnInputReleased(float32 TimeHeld)
    {
        //释放技能
        if(ElectromagneticAnchorDataAsset.Get() != nullptr)
        {
           ThrowMontageTask = CreatePlayMontageAndWaitWithNotify_AS(this,n"none",ElectromagneticAnchorDataAsset.Get().AnchorThrowMontage.Get(),1.f,NAME_None,true);
           ThrowMontageTask.OnNotifyBegin.AddUFunction(this,n"ThrowMontageTaskOnNotifyBegin");
           ThrowMontageTask.OnBlendOut.AddUFunction(this,n"ThrowMontageTaskOnBlendOut");
           ThrowMontageTask.OnCancelled.AddUFunction(this,n"CancelMontage");
           ThrowMontageTask.OnInterrupted.AddUFunction(this,n"CancelMontage");
           ThrowMontageTask.ReadyForActivation();
        }
        if(ElectromagneticAnchorDataAsset.Get().HeroActivateEvent.Get() != nullptr)
        {
            AkGameplay::PostEventAtLocation(ElectromagneticAnchorDataAsset.Get().HeroActivateEvent.Get(), GetLyraCharacterFromActorInfo().GetActorLocation(), FRotator::ZeroRotator);
        }

    }

    UFUNCTION()
    void CancelMontage(FName Info)
    {
        EndAbility();
    }


    //发射抛体组件
    UFUNCTION()
    void LaunchElectromagneticAnchor()
    {
        if(HasAuthority()) return;
        if(ProjectileComponent != nullptr)
        {
            FProjectileLaunchParams SharedParams = FProjectileLaunchParams(); 
            SharedParams.RegistryId = ElectromagneticAnchorDataAsset.Get().AnchorActorRegistryId;
            FVector Loc = OwningNeonCharacter.Mesh.GetSocketLocation(ElectromagneticAnchorDataAsset.Get().HeroAttachSocketName);
            SharedParams.SpawnTransform.SetLocation(Loc); 
            SharedParams.SpawnTransform.SetRotation( OwningNeonCharacter.GetControlRotation());
            SharedParams.LaunchVelocity = 200.f;
            TArray<FProjectileLaunchDiffParams> DiffParams;
            ProjectileComponent.PredictLaunchProjectilesBatch(SharedParams,DiffParams);
        }
        //结束预瞄特效
        UNeonProjectileComponent ProjectileTipComponent = OwningNeonCharacter.GetComponentByClass(UNeonProjectileComponent);
        if(ProjectileTipComponent != nullptr)
        {
            ProjectileTipComponent.EnablePathPrediction(false,nullptr,NAME_None,FDataRegistryId());
        }
    }
    //冷却完成
    UFUNCTION(BlueprintOverride)
    void OnAbilityCDReady()
    {
        if(ReplaceSkillComponent != nullptr) 
        {
            //显示替换技能模型
            ReplaceSkillComponent.SetHiddenInGame(false);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        
        //返还状态
        // if(OwningNeonCharacter != nullptr)
        // {
        //     float CharacterZVel = OwningNeonCharacter.GetMovementComponent().Velocity.Z;
        //     UCharacterMovementComponent CMC = Cast<UCharacterMovementComponent>(OwningNeonCharacter.GetMovementComponent());
        //     if(IsValid(CMC))
        //     {

        //         CMC.SetMovementMode(EMovementMode::MOVE_Falling);
        //     }
        // }
        SetMovementModeWhenActivateAbility();
        UNeonProjectileComponent ProjectileTipComponent = OwningNeonCharacter.GetComponentByClass(UNeonProjectileComponent);
        if(ProjectileTipComponent != nullptr)
        {
            ProjectileTipComponent.EnablePathPrediction(false,nullptr,NAME_None,FDataRegistryId());
        }
    }
    
    UFUNCTION()
    void SetMovementModeWhenActivateAbility()
    {
        if(OwningNeonCharacter != nullptr)
        {
            float CharacterZVel = OwningNeonCharacter.GetMovementComponent().Velocity.Z;
            UCharacterMovementComponent CMC = Cast<UCharacterMovementComponent>(OwningNeonCharacter.GetMovementComponent());
            if(IsValid(CMC))
            {
                if(CharacterZVel < 0.f)
                {
                    CMC.SetMovementMode(EMovementMode::MOVE_Falling);
                }
                else if(CharacterZVel == 0.f)
                {
                    CMC.SetMovementMode(EMovementMode::MOVE_Walking);
                }
            }
        }
    }

   
};