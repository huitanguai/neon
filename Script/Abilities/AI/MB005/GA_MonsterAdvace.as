

//Print("ok***");
//MB005冲刺GA
UCLASS()
class UGA_MonsterAdvace : UNeonGameplayAbility_Advance
{

	//资产配置表
    UPROPERTY(EditDefaultsOnly,Category = "Skill Config | DataAsset")
    TObjectPtr<UFlashDataAsset> FlashDataAsset;

    // //俯冲蒙太奇
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | Montage")
    // TSoftObjectPtr<UAnimMontage> AdvanceMontage;
    // //蓄力蒙太奇
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | Montage")
    // TSoftObjectPtr<UAnimMontage> ChargeMontage;
    
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | Montage")
    // TSoftObjectPtr<UAnimMontage> ShineMontage;

    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | Curve")
    // TSoftObjectPtr<UCurveVector> MoveCurve;

    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | CollisionActorClass")
    // TSubclassOf<AAIChargeActor_AS> CollisionActorClass;
    // //蓄力打爆后触发的GA类
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | AbilityClass")
    // TSubclassOf<UGameplayAbility> BangAbilityClass;
    
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | AbilityClass")
    // TSubclassOf<AActor> FlashClass;

    
    // //背闪裁决角度
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | Angle ")
    // float DeterminationAngle = 90.f;

    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | Angle ")
    // float BackFlashAngle = 5.f;
    // //蓄力Actor生命值
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | ChargeActorHealth ")
    // float ChargeActorHealth = 100.f;

    // //蓄力特效GC
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | GameplayCueTag ")
    // FGameplayTag ChargeGameplayCueTag;
    // //打爆GC
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | GameplayCueTag ")
    // FGameplayTag ExplodeGameplayCueTag;
    // //闪光GC
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | GameplayCueTag ")
    // FGameplayTag FlashGameplayCueTag;
    // //是否绘制检测体
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | DrawDebugCollision ")
    // bool bIsDrawCollision = false;

    UPROPERTY()
    AAIChargeActor_AS ChargeActor = nullptr;


    UPROPERTY()
    ANeonAICharacter OwnerAICharacter = nullptr;

    UPROPERTY()
    FTimerHandle FlashPlayerHandle;

    

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        
        OwnerAICharacter = Cast<ANeonAICharacter>(GetOwningActorFromActorInfo());
        //FlashDataAsset.Get().AdvanceMontage.LoadAsync(FOnSoftObjectLoaded(this,n"OnAdvanceMontageLoaded"));

        if(FlashDataAsset.Get().AdvanceMontage.Get() != nullptr)
        {   
            //播放俯冲蒙太奇
            UAbilityTask_PlayMontageAndWait AdvanceTask_PlayMontageAndWait = AngelscriptAbilityTask::PlayMontageAndWait(this,n"Task_PlayMontageAndWait_Adcance",FlashDataAsset.Get().AdvanceMontage.Get());
            AdvanceTask_PlayMontageAndWait.OnCompleted.AddUFunction(this,n"AdvanceTaskOnCompleted");
            AdvanceTask_PlayMontageAndWait.ReadyForActivation();
            
            //调整面向
            //GetTargetActor().GetActorLocation()后面接了ai行为树用这个作为target，暂时先冲刺到（0，0，0）点
            FRotator AIFaceTo = FindLookAtRotation_AS(OwnerAICharacter.GetActorLocation(),FVector(0,0,0));
            OwnerAICharacter.SetActorRotation(FRotator(0.f,AIFaceTo.Yaw,0.f));
            
            //冲刺 
            //Location暂时到0点，后续俯冲到1仇
            UAbilityTask_MoveToLocation AdvanceTask_MoveToLocation = AngelscriptAbilityTask::MoveToLocation(this,n"Task_MoveToLoc_Advance",FVector(0,0,300.f),1.f,nullptr);
            AdvanceTask_MoveToLocation.OnTargetLocationReached.AddUFunction(this,n"MoveToLoc_OnTargetLocationReached");
            AdvanceTask_MoveToLocation.ReadyForActivation();
        }



        
    }



    UFUNCTION()
    void NewChargeActor(TSubclassOf<AAIChargeActor_AS> Class)
    {
        if(FlashDataAsset.Get().CollisionActorClass.Get() == nullptr)
        {
            Error("FlashDataAsset.Get().CollisionActorClass.Get() == nullptr");
            return;

        }
        ACharacter Owner = Cast<ACharacter>(GetOwningActorFromActorInfo());
        ChargeActor = SpawnActor(FlashDataAsset.Get().CollisionActorClass);
        if(IsValid(ChargeActor))
        {
            
          
            USkeletalMeshComponent ParentComp = Owner.GetComponentByClass(USkeletalMeshComponent);
            ChargeActor.AttachToComponent(ParentComp,n"chest_m");
            ChargeActor.OwningGameplayAbility = this;
            ChargeActor.SetActorHealth(FlashDataAsset.Get().ChargeActorHealth);
        };

    }

    //蓄力被打爆
    UFUNCTION()
    void ExplodeCharge()
    {

        //Print("打爆了！");
        UAbilitySystemComponent ASC = GetAbilitySystemComponentFromActorInfo();
        if(ASC != nullptr && FlashDataAsset.Get().BangAbilityClass.Get() != nullptr)
        {
            FGameplayAbilitySpecHandle Handle = GetAbilitySystemComponentFromActorInfo().GiveAbility(FlashDataAsset.Get().BangAbilityClass.Get());
            GetAbilitySystemComponentFromActorInfo().TryActivateAbility(Handle);

            //播打爆特效GC
            FGameplayCueParameters GameplayCueParameter;
            GameplayCueParameter.Location = GetOwningActorFromActorInfo().GetActorLocation();
            AddGameplayCueWithParams(FlashDataAsset.Get().ExplodeGameplayCueTag,GameplayCueParameter);

        }
            
        EndAbility();
        
    }



    //判断方向方法
    UFUNCTION()
    bool IsInFrontOfAngle(const FVector& MonsterLoc, const FVector& PlayerLoc)
    {
        FVector V = PlayerLoc - MonsterLoc;
        FVector VNormalized = V.GetSafeNormal();

        FVector MonsterForwardNormalized = GetOwningActorFromActorInfo().GetActorForwardVector().GetSafeNormal();

        float DotProduct = MonsterForwardNormalized.DotProduct(VNormalized);

        float Cos45 = Math::Cos(Math::DegreesToRadians(FlashDataAsset.Get().DeterminationAngle));
        
        return DotProduct > Cos45;

    }




    //call back functions

    //冲刺蒙太奇结束
    UFUNCTION()
    void AdvanceTaskOnCompleted()
    {
        if(FlashDataAsset.Get().ChargeMontage.Get() == nullptr)
        {
            Error("FlashDataAsset.Get().ChargeMontage.Get() == nullptr");
            return;
        }
        //播放蓄力蒙太奇
        UNeonAbilityTask_PlayMontageAndWaitWithNotify ChargeTask_PlayMontageAndWaitWithNotify = CreatePlayMontageAndWait_AS(this,n"Task_PlayMontageAndWaitWithNotify_Charge",FlashDataAsset.Get().ChargeMontage.Get());
        ChargeTask_PlayMontageAndWaitWithNotify.OnNotifyBegin.AddUFunction(this,n"ChargeTask_OnNotifyBegin");
        ChargeTask_PlayMontageAndWaitWithNotify.OnCompleted.AddUFunction(this,n"ChargeTask_OnCompleted");
        ChargeTask_PlayMontageAndWaitWithNotify.ReadyForActivation();
        /**
         * 蓄力效果
         * 
         * 1.生成受击球体actor
         * 2.激活特效
         * 3.蓄力音效（不确定？）
         * 
         */
        
        
        //1.生成受击球体actor
        NewChargeActor(AAIChargeActor_AS);

        //2.激活特效
        // if(IsValid(ChargeFX.Get()))
        // {
        //     ANeonAICharacter OwnerAI = Cast<ANeonAICharacter>(GetAvatarActorFromActorInfo());
        //     USkeletalMeshComponent OwnerMesh = OwnerAI.Mesh;
        //     UNiagaraComponent ChargeNiagaraComp = Niagara::SpawnSystemAttached(ChargeFX.Get(),OwnerMesh,FName(n"head_m"), OwnerMesh.GetSocketLocation(FName(n"head_m")),FRotator::ZeroRotator,EAttachLocation::KeepWorldPosition,false);
        //     //UNiagaraComponent ChargeNiagaraComp = Niagara::SpawnSystemAtLocation(ChargeFX.Get(),OwnerMesh.GetSocketLocation(FName(n"head_m")),FRotator::ZeroRotator);
        //     Print("1");

        // }
        
        FGameplayCueParameters GameplayCueParameter;
        GameplayCueParameter.Location = GetOwningActorFromActorInfo().GetActorLocation();
        AddGameplayCueWithParams(FlashDataAsset.Get().ChargeGameplayCueTag,GameplayCueParameter);
        
    }

    //moveto结束
    UFUNCTION()
    void MoveToLoc_OnTargetLocationReached()
    {
        EndTaskByInstanceName(n"Task_MoveToLoc_Advance");
    }


    // //蓄力蒙太奇结束
    // UFUNCTION()
    // void ChargeTaskOnCompleted()
    // {

    //     if(IsValid(ChargeActor))
    //     {

    //         ChargeActor.DestroyActor();
    //         ChargeActor = nullptr;
    //         //播放闪光蒙太奇
    //         UAbilityTask_PlayMontageAndWait Shine_PlayMontageAndWait = AngelscriptAbilityTask::PlayMontageAndWait(this,n"Task_PlayMontageAndWait_Shine",ShineMontage.Get());
    //         Shine_PlayMontageAndWait.OnCompleted.AddUFunction(this,n"ShineTaskOnCompleted");
    //         ActivateTask_PlayMontageAndWait(Shine_PlayMontageAndWait);
            
    //         //闪光效果
    //         //Print("闪光！");
            
    //         TArray<ACharacter> Players = SpawnDamageTraceCollision(GetOwningActorFromActorInfo().GetActorLocation(),3000,true);
    //         for(ACharacter Player : Players)
    //         {
    //             //裁定角度是否符合标准
    //             if(IsInFrontOfAngle(GetOwningActorFromActorInfo().GetActorLocation(),Player.GetActorLocation()))
    //             {
    //                 //角色背对角度
    //                 float Angle = FindLookAtRotation_AS(GetOwningActorFromActorInfo().GetActorLocation(),Player.GetActorLocation()).Yaw - Player.GetActorRotation().Yaw;
    //                 if(BackFlashAngle > Angle)
    //                 {
    //                     //背对就不被闪到
    //                     if(IsValid(FlashClass.Get()))
    //                     {
    //                         //AActor FlashActor = SpawnActor(FlashClass.Get(),Player.GetActorLocation());
                            
    //                         //UPostProcessComponent PostProcessComponent = FlashActor.GetComponentByClass(UPostProcessComponent);
    //                         //FWeightedBlendable Value;
    //                         //Value.Weight = 0.5f;
    //                         //Value.Object = MaterialInst.Get();
    //                         //PostProcessComponent.Settings.WeightedBlendables.Array.Add(Value);
                            
                            
                            
    //                         ANeonCharacterBase HitPlayer = Cast<ANeonCharacterBase>(Player);
    //                         HitPlayer.SpawnActorClient(FlashClass.Get(),Player.GetActorLocation(),FRotator::ZeroRotator);
                            
                            
                            

    //                     }

    //                 }
                   
    //                 //
                    
    //             }
                
               

    //         }

    //     }
       
    
    // }


    UFUNCTION()
    void ShineTaskOnCompleted()
    {




    }

    UFUNCTION()
    void ChargeTask_OnNotifyBegin(FName NotifyName)
    {
        //闪光通知
        if(NotifyName == FName("Flash")) 
        {
           if(IsValid(ChargeActor))
            {

                ChargeActor.DestroyActor();
                ChargeActor = nullptr;
                //播放闪光蒙太奇 暂时不需要闪光后播放蒙太奇
                //后续开发：
                //闪光后飞到随机导航点
                // UAbilityTask_PlayMontageAndWait Shine_PlayMontageAndWait = AngelscriptAbilityTask::PlayMontageAndWait(this,n"Task_PlayMontageAndWait_Shine",ShineMontage.Get());
                // Shine_PlayMontageAndWait.OnCompleted.AddUFunction(this,n"ShineTaskOnCompleted");
                // ActivateTask_PlayMontageAndWait(Shine_PlayMontageAndWait);

               
                //播放闪光特效GC
                FGameplayCueParameters GameplayCueParameter;
                GameplayCueParameter.Location = GetOwningActorFromActorInfo().GetActorLocation();
                AddGameplayCueWithParams(FlashDataAsset.Get().FlashGameplayCueTag,GameplayCueParameter);

               
                //闪光效果
                //Print("闪光！");
                FlashPlayerHandle = System::SetTimerByName(this, n"FlashPlayer", 0.25f, bLooping = false);


                // TArray<ACharacter> Players = SpawnDamageTraceCollision(GetOwningActorFromActorInfo().GetActorLocation(),3000,FlashDataAsset.Get().bIsDrawCollision);
                // for(ACharacter Player : Players)
                // {
                //     //裁定角度是否符合标准
                //     if(IsInFrontOfAngle(GetOwningActorFromActorInfo().GetActorLocation(),Player.GetActorLocation()))
                //     {
                //         //角色背对角度
                //         float Angle = FindLookAtRotation_AS(GetOwningActorFromActorInfo().GetActorLocation(),Player.GetActorLocation()).Yaw - Player.GetActorRotation().Yaw;
                //         float FinalAngle = Math::Abs(Angle);
                //         if(FlashDataAsset.Get().BackFlashAngle < FinalAngle)
                //         {
                            
                //             //背对就不被闪到
                //             if(IsValid(FlashDataAsset.Get().FlashClass.Get()))
                //             {
                        
                //                 ANeonCharacterBase HitPlayer = Cast<ANeonCharacterBase>(Player);
                //                 HitPlayer.SpawnActorClient(FlashDataAsset.Get().FlashClass.Get(),Player.GetActorLocation(),FRotator::ZeroRotator);
                //             }
                //         }   
                //     }
                // }
            }
        }
    }

    //蓄力Task结束
    //这里闪光完成了，然后执行接下来的动作
    UFUNCTION()
    void ChargeTask_OnCompleted(FName Task)
    {

        //结束前如果有其他动作写在上面，可激活别的能力
        EndAbility();

    }

    // UFUNCTION()
    // void OnAdvanceMontageLoaded(UObject Object)
    // {

    // }


    UFUNCTION()
    void FlashPlayer()
    {

        
                TArray<ACharacter> Players = SpawnDamageTraceCollision(GetOwningActorFromActorInfo().GetActorLocation(),3000,FlashDataAsset.Get().bIsDrawCollision);
                for(ACharacter Player : Players)
                {
                    //裁定角度是否符合标准
                    if(IsInFrontOfAngle(GetOwningActorFromActorInfo().GetActorLocation(),Player.GetActorLocation()))
                    {
                        //角色背对角度
                        float Angle = FindLookAtRotation_AS(GetOwningActorFromActorInfo().GetActorLocation(),Player.GetActorLocation()).Yaw - Player.GetActorRotation().Yaw;
                        float FinalAngle = Math::Abs(Angle);
                        if(FlashDataAsset.Get().BackFlashAngle < FinalAngle)
                        {
                            
                            //背对就不被闪到
                            if(IsValid(FlashDataAsset.Get().FlashClass.Get()))
                            {
                        
                                ANeonCharacterBase HitPlayer = Cast<ANeonCharacterBase>(Player);
                                HitPlayer.SpawnActorClient(FlashDataAsset.Get().FlashClass.Get(),Player.GetActorLocation(),FRotator::ZeroRotator);
                            }
                        }   
                    }
                }




        System::ClearAndInvalidateTimerHandle(FlashPlayerHandle);

    }

};