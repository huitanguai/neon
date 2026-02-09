class ANeonScriptHomingArea : ANeonSkillHomingArea
{
    // 自动索敌区域配置
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Config")
    UNeonScriptHomingAreaConfig HomingAreaConfig;

    // 索敌区域特效
    UPROPERTY()
    UNiagaraComponent AreaNiagComp;

    int32 RandomInt = 0;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        RandomInt = Math::RandRange(1,100);
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            LoadAsset();
        }

        if (GetOwner().GetLocalRole() == ENetRole::ROLE_AutonomousProxy/*  || System::IsStandalone() */)
        {
            CollisionCapsule.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        }
        else
        {
            CollisionCapsule.SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Log("NeonScriptHomingArea ::Disable Collision");
        }

    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        OnRecycleCallback();

        if(IsValid(AreaNiagComp))
        {
            // 在客户端销毁界面特效
            AreaNiagComp.SetVisibility(false);
            AreaNiagComp.DestroyComponent();
            Log("NeonScriptHomingArea AreaNiagaraComp Destory ,Random int =" + RandomInt);
        }

        Log("NeonScriptHomingArea End");
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
    }

    // 设置胶囊体尺寸
    void SetCapsuleScale()
    {
        if (IsValid(CollisionCapsule) && IsValid(HomingAreaConfig))
        {
            CollisionCapsule.SetCapsuleHalfHeight(HomingAreaConfig.AreaHeight*1.5f);
            CollisionCapsule.SetCapsuleRadius(HomingAreaConfig.AreaRadius);
            //CollisionCapsule.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        }
    }

    FVector GetHitLoc()
    {
        FVector CenterPoint = GetActorLocation();
        FHitResult GroundHit;
        FVector TraceStart = CenterPoint + FVector(0, 0, 200);
        FVector TraceEnd = CenterPoint - FVector(0, 0, 500);

        FHitResult Hit;
        FCollisionQueryParams Params;
        // Params.AddIgnoredActor(PC.GetControlledPawn()); 

        if (System::LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECollisionChannel::ECC_Visibility, Params))
        {
            Log("NeonScriptHomingArea hit suc Hit:" + GroundHit.Location);
            return GroundHit.Location;
        }

        CenterPoint.Z += 50.0f; 
        Log("NeonScriptHomingArea hit Failed CenterPoint:" + CenterPoint);
        return CenterPoint;
    }

    UFUNCTION(BlueprintOverride)
    void ScriptOnMissileLanded()
    {
        // 设置胶囊体, 子弹射击的介质
        SetCapsuleScale();

        // 表现逻辑
        if (GetOwner().GetLocalRole() == ENetRole::ROLE_AutonomousProxy || System::IsStandalone())
        {
            // 区域中心点
            FVector CenterPoint = GetHitLoc();
            // 设置领域介质界面特效
            AreaNiagComp = Niagara::SpawnSystemAtLocation(HomingAreaConfig.AreaRangeEffect.Get(), CenterPoint);
            // 设置特效半径参数
            if (IsValid(AreaNiagComp))
            {
                Log("NeonScriptHomingArea AreaNiagaraComp Spawn ,Random int =" + RandomInt);

                // 领域特效的scale为设置直径比例, 目前默认是20m, 这里由半径参数换算程直径
                float Diameter = HomingAreaConfig.AreaRadius * 2.0f;
                float Scaling = Diameter/2000.0f;

                // 控制中间圆柱的缩放
                AreaNiagComp.SetVariableFloat(n"Mid_scale", Scaling);
                // 控制上面圈和下面圈的缩放
                AreaNiagComp.SetVariableFloat(n"Up&Down", Scaling);

                if (IsValid(HomingAreaConfig.AreaEffectCurve.Get()))
                {
                    AreaNiagComp.SetNiagaraVariableObject("Mid_scale1", HomingAreaConfig.AreaEffectCurve.Get());
                }
            }

            // 播放自动索敌领域生效瞬间的音效(屏障的持续音效)
            AkGameplay::PostEvent(HomingAreaConfig.AreaActivateAudio.Get(), this, 0, FOnAkPostEventCallback());
            // 播放无人机持续投影和飞行音效
            AkGameplay::PostEvent(HomingAreaConfig.DronesLoopAudio.Get(), this, 0, FOnAkPostEventCallback());
        }

        // 权威端逻辑, 通过定时器控制领域装置回收
        if (HasAuthority())
        {
            // 设置回收定时器
            System::SetTimerByName(this, n"OnRecycleCallback", HomingAreaConfig.RecycleDuration, false);
        } 
    }

    // 加载资产
    void LoadAsset()
    {
        LoadAysncEffectAsset(HomingAreaConfig.AreaRangeEffect);
        LoadAysncEffectAsset(HomingAreaConfig.TraceEffect);
        LoadAysncEffectAsset(HomingAreaConfig.HitEffect);

        LoadAysncSoundAsset(HomingAreaConfig.HitAudio);
        LoadAysncSoundAsset(HomingAreaConfig.JumpBulletAudio);
        LoadAysncSoundAsset(HomingAreaConfig.AreaActivateAudio);
        LoadAysncSoundAsset(HomingAreaConfig.DronesLoopAudio);
        LoadAysncSoundAsset(HomingAreaConfig.BulletTransAudio);
    }

    // 异步加载特效资产
    UFUNCTION()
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
    UFUNCTION()
    void LoadAysncSoundAsset(TSoftObjectPtr<UAkAudioEvent> AkEvent)
    {
        if (!AkEvent.IsNull() && AkEvent.IsPending())
        {
            AkEvent.LoadAsync(FOnSoftObjectLoaded());
        }
    }

    UFUNCTION(BlueprintOverride)
    bool ApplyBulletToPulse(const FHitResult& HitResult,int32 WeaponItemID)
    {
        if(!HomingAreaConfig.TransformWeaponItemID.Contains(WeaponItemID))
        {
            return false;
        }

        // 获取最近的怪物
        FHitResult NewHitdata = HitResult;
        bool IsJumpingHit = false;
        FHomingAreaTargetData MonsterData = GetClosestMonsterData(NewHitdata,IsJumpingHit);
        
        // 区域内无怪物可锁定, 沿入射方向做延长射线检测
        if (!IsValid(MonsterData.MonsterInst.Get()))
        {
            NewHitdata = ExtendLineTrace(HitResult, MonsterData);
        }
        // 执行伤害逻辑, 调用RPC函数
        ANeonCharacterBase Owner = Cast<ANeonCharacterBase>(GetOwner());
        if (IsValid(Owner) && Owner.IsLocallyControlled())
        {
            TryAttackTarget(MonsterData,NewHitdata);
        }

        SpawnHitEffect(NewHitdata,IsJumpingHit);

        /* // 主控客户端先行表现脉冲轨迹效果`
        ShowPulseEffect(MonsterData.IncidentPoint, MonsterData.MonsterPosition);
        // 怪物受击特效, 或需延迟播放
        CreateMonsterHitEffect(NewHitdata, IsJumpingHit); */


        // 播放子弹转换音效
        AkGameplay::PostEventAtLocation(HomingAreaConfig.BulletTransAudio.Get(), GetOwner().GetActorLocation(), FRotator::ZeroRotator);

        // 锁定怪物, 返回true
        return true;
    }

    // 重载C++实现, 根据入射点位置, 获取领域区域内最近的怪物
    UFUNCTION(BlueprintOverride)
    FHomingAreaTargetData GetClosestMonsterData(FHitResult& HitResult,bool& IsJumpingHit)
    {
        FHomingAreaTargetData MonsterData;

        // 1. 搜索自动索敌区域内的怪物: 胶囊体检测
        TArray<AActor> OverlapActors;
        System::CapsuleOverlapActorsWithOrientation(GetActorLocation(), 
                                            HomingAreaConfig.AreaRadius, 
                                            HomingAreaConfig.AreaHeight*1.5f, 
                                            FRotator::ZeroRotator, 
                                            HomingAreaConfig.DeteObjectTypes, 
                                            ANeonAICharacter, 
                                            TArray<AActor>(), 
                                            OverlapActors);
        // 领域区域内无怪物
        if (OverlapActors.IsEmpty())
        {
            return MonsterData;
        }

        // 2. 获取距离入射点最近的怪物
        FVector ImpactPoint = HitResult.Location;
        // 最近的目标
        ANeonAICharacter ClosestAIPawn = nullptr;
        float MinOverralDistSqua = MAX_flt;
        // 符合条件的最优目标
        ANeonAICharacter BestValidAIPawn = nullptr;
        float MinValidDistSqua = MAX_flt;

        int AttackLevel = HomingAreaConfig.CommonDamageConfig.CommonDamageInfo.AttackLevel;
        int TargetLevel = 0;
        // 一次遍历
        for (auto Pawn : OverlapActors)
        {
            // 追踪目标应当处于存活状态
            // 排除bot选为目标
            if (Neon::IsFriendlyAI(Pawn)) continue;

            ANeonAICharacter AIPawn = Cast<ANeonAICharacter>(Pawn);
            if (IsValid(AIPawn) && AIPawn.IsAlive())
            {
                // 择优条件: 获取距离最近的
                const float DistSqua = ImpactPoint.DistSquared(AIPawn.GetActorLocation());
                if (DistSqua <= MinOverralDistSqua)
                {
                    MinOverralDistSqua = DistSqua;
                    ClosestAIPawn = AIPawn;
                }
                // 过滤条件: 子弹穿甲等级 >= 怪物护甲等级
                int ArrmorLevel = IsValid(AIPawn.HitReactionComponent) ? AIPawn.HitReactionComponent.GetMaxArmorLevel() : 0;
                if (AttackLevel >= ArrmorLevel)
                {
                    TargetLevel = ArrmorLevel;
                    // 护甲合格, 再从合规者中选择最近的
                    if (DistSqua <= MinValidDistSqua)
                    {
                        MinValidDistSqua = DistSqua;
                        BestValidAIPawn = AIPawn;
                    }
                }
            }
        }

        if (!IsValid(BestValidAIPawn))
        {
            BestValidAIPawn = ClosestAIPawn;
        }
        MonsterData.IncidentPoint = ImpactPoint;
        FBodyPartRuntimeInfo BestPartIndfo;
        bool HasValidPartData = false;
        if(IsValid(BestValidAIPawn.HitReactionComponent))
        {
            TArray<FBodyPartRuntimeInfo> AllPartInfo = BestValidAIPawn.HitReactionComponent.GetBodyPartRuntimeInfos();
            TArray<FBodyPartRuntimeInfo> RandomList;
            for(FBodyPartRuntimeInfo& PartItem : AllPartInfo)
            {
                if(PartItem.IsDestoried || PartItem.IsDismembered)
                {
                    continue;
                }
                USkeletalMeshComponent MeshComp = BestValidAIPawn.HitReactionComponent.GetMainMeshComponent();
                TArray<FName> BoneName = BestValidAIPawn.HitReactionComponent.GetAssociatedSocketNamesByPartInfo(PartItem);
                if(BoneName.Num()<= 0)
                {
                    continue;
                }
                if(BestValidAIPawn.HitReactionComponent.IsWeakPointByPartRuntimeInfo(PartItem))
                {    
                    FCollisionQueryParams Params;
                    Params.AddIgnoredActor(this);
                    Params.AddIgnoredActor(GetOwner());
                    ECollisionChannel TraceChannel = Neon::GetBulletCollisionChannel();
                    for(int32 i = 0; i<2;i++)
                    {
                        if(BoneName.IsValidIndex(i))
                        {
                            FVector TraceStart = HitResult.Location;
                            FVector TraceEnd = MeshComp.GetSocketLocation(BoneName[i]);
                         
                            FHitResult TraceHitData;
                            System::LineTraceSingleByChannel(TraceHitData,TraceStart,TraceEnd,TraceChannel,Params);
                            if(TraceHitData.GetbBlockingHit() && TraceHitData.BoneName == BoneName[i])
                            {
                                BestPartIndfo = PartItem;
                                MonsterData.MonsterPosition = TraceEnd;
                                MonsterData.SocketIndex = MeshComp.GetBoneIndex(BoneName[i]);
                                HasValidPartData = true;
                                HitResult.Location = TraceHitData.Location;
                                HitResult.ImpactPoint = TraceHitData.ImpactPoint;
                                break;
                            }
                        }
                        else
                        {
                            break;
                        }
                    }
                }
                else if(PartItem.ArmorLevel < AttackLevel)
                {
                    RandomList.Add(PartItem);
                }
            }
            if(RandomList.Num() > 0)
            {
                RandomList.Shuffle();
                BestPartIndfo = RandomList[0];
                USkeletalMeshComponent MeshComp = BestValidAIPawn.HitReactionComponent.GetMainMeshComponent();
                TArray<FName> BoneName = BestValidAIPawn.HitReactionComponent.GetAssociatedSocketNamesByPartInfo(BestPartIndfo);
                MonsterData.SocketIndex = MeshComp.GetBoneIndex(BoneName[0]);
                HitResult.Location = MeshComp.GetSocketLocation(BoneName[0]);
                HitResult.ImpactPoint = MeshComp.GetSocketLocation(BoneName[0]);
                HasValidPartData = true;
            }
        }
        MonsterData.MonsterInst = BestValidAIPawn;
        if(!HasValidPartData)
        {
            MonsterData.MonsterPosition = Neon::GetAIPawnCenterPoint(BestValidAIPawn);
            HitResult.Location = Neon::GetAIPawnCenterPoint(BestValidAIPawn);
            HitResult.ImpactPoint = Neon::GetAIPawnCenterPoint(BestValidAIPawn);
        }
        else
        {
            TargetLevel = BestPartIndfo.ArmorLevel;
        }

        IsJumpingHit = AttackLevel < TargetLevel;
        return MonsterData;
    }

    // 子弹穿透领域区域时, 播放特效
    UFUNCTION(BlueprintOverride)
    void OnWeaponBulletHit(FHitResult HitResult)
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
        }
    }

    // RPC函数, 将命中结果发到DS
    UFUNCTION(Server)
    void TryAttackTarget(const FHomingAreaTargetData& TargetData,const FHitResult& HitResult)
    {   
        // 构造命中数据
        FHitResult OutHitResult = HitResult;
         // 当攻击等级低于护甲等级时, 播放跳弹特效
        bool bJumpBullet = false;
        
        if(IsValid(TargetData.MonsterInst.Get())&& System::DoesClassImplementInterface(TargetData.MonsterInst.Get().GetClass(),UNeonDamageHandlerInterface))
        {
            FVector Origin;
            FVector BoxExtent;
            TargetData.MonsterInst.Get().GetActorBounds(true,Origin,BoxExtent);


            if(!Math::IsPointInBox(OutHitResult.ImpactPoint,Origin,BoxExtent * 1.3))
            {
                 // 在权威端做二次射线检测校验
                const auto DebugType = (HomingAreaConfig.bDrawDebug || CanDrawDebug()) ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None;
                TArray<AActor> ActorsToIgnore;
                ActorsToIgnore.Add(this);
                ActorsToIgnore.Add(GetOwner());
                // 获取子弹碰撞通道
                ECollisionChannel TraceChannel = Neon::GetBulletCollisionChannel();
                FVector RuntimeLocation = Neon::GetAIPawnCenterPoint(TargetData.MonsterInst);
                GlobalFunctionLibrary::CheckLineOfSight(TargetData.MonsterInst.Get(), TargetData.IncidentPoint, RuntimeLocation, TraceChannel, DebugType, OutHitResult, ActorsToIgnore);
            }



            auto AIPawn = Cast<ANeonAICharacter>(TargetData.MonsterInst.Get());
            // 护甲等级
            int ArmorLevel = -1;
            if (IsValid(AIPawn))
            {
                // 子弹穿甲等级
                int AttackLevel = HomingAreaConfig.CommonDamageConfig.CommonDamageInfo.AttackLevel;
                // 获取怪物护甲等级
                if (IsValid(AIPawn.HitReactionComponent))
                {
                    ArmorLevel = AIPawn.HitReactionComponent.GetMaxArmorLevel();

                    if(TargetData.SocketIndex != -1)
                    {
                        USkeletalMeshComponent MeshComp = AIPawn.HitReactionComponent.GetMainMeshComponent();
                        FName BoneName = MeshComp.GetBoneName(TargetData.SocketIndex);
                        FBodyPartRuntimeInfo PartIndfo = AIPawn.HitReactionComponent.GetBodyPartRuntimeInfoBySocketName(BoneName);
                        ArmorLevel = PartIndfo.ArmorLevel;
                        OutHitResult.BoneName = BoneName;
                        //OutHitResult.Location = MeshComp.GetSocketLocation(BoneName);
                    }
                }

                // 攻击等级 >= 护甲等级, 才进行伤害计算
                if (AttackLevel >= ArmorLevel && OutHitResult.GetbBlockingHit())
                {
                    // 服务器施加伤害
                    ApplyDamageToTarget(AIPawn, OutHitResult);
                }


                bJumpBullet = AttackLevel<ArmorLevel;
            }
            else
            {
                // 服务器施加伤害，其它可攻击类型
                ApplyDamageToTarget(TargetData.MonsterInst.Get(), OutHitResult);
            }
        }

        //模拟客户端: 弹道轨迹表现,SkipOwner
        FSkillHomingAreaHitDatItem HitData;
        HitData.HitResult = OutHitResult;
        HitData.IsJumpingHit = bJumpBullet;
        AddHitDataToRep(HitData);
    }

    // 施加伤害到目标
    UFUNCTION()
    void ApplyDamageToTarget(AActor Target, FHitResult HitResult)
	{
        // 构造伤害上下文
		FNeonDamageContext DamageContext;
		DamageContext.Instigator = GetOwner();
		DamageContext.DamageCauser = this;
		DamageContext.DamageHitResult = HitResult;
		DamageContext.Damage = HomingAreaConfig.CommonDamageConfig.Damage * 0.01;
        DamageContext.DamageTypeTag = HomingAreaConfig.CommonDamageConfig.DamageTypeTag;
        DamageContext.CommonDamageInfo = HomingAreaConfig.CommonDamageConfig.CommonDamageInfo;
        
        // 施加伤害
		UNeonHitCommon::ApplyDamage(Target, DamageContext);
	}

    //Simulate Only
    UFUNCTION(BlueprintOverride)
    void OnHitDataItemAdded(const FSkillHomingAreaHitDatItem& EventHitData)
    {
        SpawnHitEffect(EventHitData.HitResult,EventHitData.IsJumpingHit);
    }

    // 
    UFUNCTION()
    void SpawnHitEffect(const FHitResult& HitResult, bool bJumpBullet)
    {
        ShowPulseEffect(HitResult.TraceStart, HitResult.Location);
        CreateMonsterHitEffect(HitResult, bJumpBullet);
    }

    // 设置并播放脉冲轨迹
    UFUNCTION()
    void ShowPulseEffect(const FVector& StartPoint, const FVector& EndPoint)
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
       
            UNiagaraComponent TraceNiagComp = Niagara::SpawnSystemAtLocation(HomingAreaConfig.TraceEffect.Get(), EndPoint);
            if(!IsValid(TraceNiagComp))
            {
                Log("NeonScriptHomingArea:: TraceNiagComp SpawnFailed , TryLoadAsset");
            }
            TraceNiagComp.SetVariablePosition(n"End", StartPoint);
            // 设置特效生命周期
            //TraceNiagComp.SetVariableFloat(n"My_LIfetime", HomingAreaConfig.HitEffectDuration);
            
            // 绘制调试信息
            if (HomingAreaConfig.bDrawDebug || CanDrawDebug())
            {
                System::DrawDebugLine(StartPoint, EndPoint, FLinearColor::Green, 20.f, 5.f);
            }
        }
    }

    // 怪物受击特效与音效
    UFUNCTION()
    void CreateMonsterHitEffect(const FHitResult& HitResult, bool bJumpBullet)
    {
        // 获取随机点
        FVector RandomImpartPoint;
        TArray<AActor> ActorsToIgnore;
        ActorsToIgnore.Add(this);
        ActorsToIgnore.Add(GetOwner());
        bool bFind = Neon::CalculateRandomImpactPoint(GetWorld(), HitResult, HomingAreaConfig.RandomRadius, RandomImpartPoint,ActorsToIgnore);
        if (bFind && (HomingAreaConfig.bDrawDebug || CanDrawDebug()))
        {
            System::DrawDebugSphere(HitResult.ImpactPoint, 50.f, 12, FLinearColor::Yellow, 10.f, 1.f);

            Log("ANeonScriptHomingArea:: HomingArea Hit Data : HitActor:" + HitResult.GetActor().GetName().ToString() + "HitComponent:" + HitResult.GetComponent().GetName().ToString());
        }
        if (bJumpBullet)
        {
            // 跳弹特效
            Niagara::SpawnSystemAtLocation(HomingAreaConfig.JumpBulletffect.Get(), HitResult.ImpactPoint);
            // 跳弹音效
            AkGameplay::PostEventAtLocation(HomingAreaConfig.JumpBulletAudio.Get(), HitResult.ImpactPoint, HitResult.ImpactNormal.Rotation());
        }
        else
        {
            bool CanSpawnHitEffect = true;
            ANeonCharacterBase Owner = Cast<ANeonCharacterBase>(GetOwner());
            if (IsValid(Owner))
            {
                FVector ForwwardDir = Owner.GetActorForwardVector();
                FVector HitPointDir = (HitResult.ImpactPoint - Owner.GetActorLocation()).GetSafeNormal();
                if(ForwwardDir.DotProduct(HitPointDir) < 0)
                {
                    CanSpawnHitEffect = false;
                }
                else
                {
                    if(Owner.GetActorLocation().Distance( HitResult.ImpactPoint) < 30.f)
                    {
                        CanSpawnHitEffect = false;
                    }
                }
            }
            if(CanSpawnHitEffect)
            {
                // 普通受击特效
                Niagara::SpawnSystemAtLocation(HomingAreaConfig.HitEffect.Get(), HitResult.ImpactPoint);
            }
            else
            {
                FString ActorString;
                if(IsValid(HitResult.GetActor()))
                {
                    ActorString =  HitResult.GetActor().GetName().ToString();
                }
                FString ComponentString;
                if(IsValid(HitResult.GetComponent()))
                {
                    ComponentString =  HitResult.GetComponent().GetName().ToString();
                }

                Log("ANeonScriptHomingArea:: HomingArea Hit Data : HitActor:" +ActorString+ "   HitComponent:" + ComponentString);
            }
       
            // 受击音效
            AkGameplay::PostEventAtLocation(HomingAreaConfig.HitAudio.Get(), HitResult.ImpactPoint, HitResult.ImpactNormal.Rotation());
        }
    }

    // 回收回调函数
    UFUNCTION()
    void OnRecycleCallback()
    {
        // 仅在权威端
        if (HasAuthority())
        {
            // 设置actor生命周期, 随后自动销毁
            SetLifeSpan(0.1f);

            ANeonStageMissileBase MissileInst = Cast<ANeonStageMissileBase>(AutoHomingMissile.Get());
            if (IsValid(MissileInst))
            {
                // 调用导弹的回收逻辑
                MissileInst.StartRecycleMissile();
            }
        }
        else
        {
            // 在客户端播放索敌区域结束音效
            ANeonCharacterBase Owner = Cast<ANeonCharacterBase>(GetOwner());
            if (IsValid(Owner) && Owner.IsLocallyControlled())
            {
                AkGameplay::PostEventAtLocation(HomingAreaConfig.AreaEndAudio.Get(), GetActorLocation(), FRotator::ZeroRotator);
            }
        }
    }

    // 延长射线检测
    FHitResult ExtendLineTrace(const FHitResult& HitResult, FHomingAreaTargetData& MonsterData)
    {
        // 入射方向
        FVector IncidentDire = (HitResult.TraceEnd-HitResult.TraceStart).GetSafeNormal();
        FVector StartPoint = HitResult.Location;
        FVector EndPoint = HitResult.Location + IncidentDire*HomingAreaConfig.ExtendLength;

        if (HomingAreaConfig.bDrawDebug || CanDrawDebug())
        {
            System::DrawDebugSphere(StartPoint, 50.f, 12, FLinearColor::Green, 100.f, 1.f);
            System::DrawDebugSphere(EndPoint, 50.f, 12, FLinearColor::Blue, 100.f, 1.f);
        }

        FHitResult OutHitResult;
        const auto DebugType = (HomingAreaConfig.bDrawDebug || CanDrawDebug()) ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None;
        TArray<AActor> ActorsToIgnore;
        
        ActorsToIgnore.Add(this);
        ActorsToIgnore.Add(GetOwner());
        // 获取子弹碰撞通道
        ECollisionChannel TraceChannel = Neon::GetBulletCollisionChannel();
        GlobalFunctionLibrary::CheckLineOfSight(nullptr, StartPoint, EndPoint, TraceChannel, DebugType, OutHitResult, ActorsToIgnore);
    

        // 命中结果
        MonsterData.IncidentPoint = StartPoint;
        if (OutHitResult.GetbBlockingHit())
        {
            MonsterData.MonsterPosition = OutHitResult.ImpactPoint;
            MonsterData.MonsterInst = OutHitResult.GetActor();
        }
        else
        {
            // 啥都没命中, 取反向延长的终点
            MonsterData.MonsterPosition = EndPoint;
        }
        return OutHitResult;
    }
}