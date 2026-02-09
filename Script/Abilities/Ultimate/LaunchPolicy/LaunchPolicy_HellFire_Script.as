UCLASS(Abstract)
class ULaunchPolicy_HellFire_Script : UNeonUltimateLaunchPolicyBase
{	
    default bIsReplicate = true;


    // 信标蓝图类, 用于设置导航转向点
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HellFire|Config")
	TSubclassOf<AActor> BeaconBPClass;

    // 地狱火蓝图实例, 用于挂载地狱火组件, 管理导弹生命周期
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HellFire|Config")
	TSubclassOf<ANeonSkillHellFireManager> HellFireMgrClass;

	// 地狱火母弹实例
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HellFire|Config")
	TSubclassOf<AActor> HellFireBPClass;

	/** 地狱第一轮火母弹发射延迟 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HellFire|Config", meta=(ClampMin=0.1f, ClampMax=5.f, UIMin=0.1f, UIMax=5.f))
	float HellFireLaunchDelay = 1.0f;

	/** 地狱后续轮次火母弹发射间隔 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HellFire|Config")
	float HellFireLaunchInterval = 1.0f;

	/** 地狱火母弹轮数 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HellFire|Config")
	int32 HellFireLaunchRounds = 8;

    protected FTimerHandle SpawnInstanceTimerHandle;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HellFire|Runtime")
    protected int32 CurrentIndex = -1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HellFire|Runtime")
    protected ANeonSkillHellFireManager HellFireMgrActor = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HellFire|Runtime")
    protected int32 CurrentCompeletNum = 0;

    UFUNCTION(BlueprintOverride)
    void OnReadyToLaunch()
    {
        if(HasAuthority())
        {
            AActor OwnerActor = GetCurrentUserCharacter().GetLyraPlayerController();
            FTransform SpawnTransform = GetCurrentUserCharacter().GetActorTransform();
            // 生成地狱火管理器Actor
            HellFireMgrActor = Cast<ANeonSkillHellFireManager>(SpawnActor(HellFireMgrClass, SpawnTransform.GetLocation(),SpawnTransform.Rotator(),NAME_None,true));
            if(IsValid(HellFireMgrActor))
            {
                HellFireMgrActor.SetOwner(OwnerActor);
                Neon::SetActorInstigator(HellFireMgrActor,GetCurrentUserCharacter());
                
                FinishSpawningActor(HellFireMgrActor);
                PushNewPolicyState(EUltimateLaunchPolicyStateType::OnLaunch);
            }
            SpawnInstanceTimerHandle = System::SetTimer(this,"DoLaunchInstance",HellFireLaunchDelay + HellFireLaunchInterval,true);
        }

    }

    UFUNCTION(BlueprintOverride)
    void OnPolicyEnd()
    {
        CurrentIndex = -1;
        CurrentCompeletNum = 0;
        System::ClearAndInvalidateTimerHandle(SpawnInstanceTimerHandle);
        HellFireMgrActor = nullptr;
    }

    UFUNCTION()
    void DoLaunchInstance()
    {
        CurrentIndex++;
        if(HasAuthority())
        {
            if(CurrentIndex < HellFireLaunchRounds)
            {
                // Modify spawn location
                FTransform LaunchTransform = GetLaunchTransform(CurrentIndex);

                // Spawn Beacon
                AActor BeaconInst = SpawnActor(BeaconBPClass, LaunchTransform.GetLocation(),LaunchTransform.Rotator());
                        
                bool bIsLastOne = CurrentIndex == HellFireLaunchRounds;

                // Spawn the Missile
                ANeonStageMissileBase NeonMissile = Cast<ANeonStageMissileBase>(SpawnActor(HellFireBPClass,LaunchTransform.GetLocation(),LaunchTransform.Rotator(),NAME_None,true));
                if (IsValid(NeonMissile))
                {
                    NeonMissile.OnStageMissileStateChange.AddUFunction(this,n"OnMissileStateChange");
                    NeonMissile.SetOwner(HellFireMgrActor);
                    NeonMissile.SetTrainBaseActor(GetTrainBase());
                    Neon::SetActorInstigator(NeonMissile,GetCurrentUserCharacter());
                    
                    NeonMissile.InitInstanceData(GetPolicyInstanceHandle(),CurrentIndex);
                    NeonMissile.LaunchMissile(BeaconInst, GetLaunchTargetPoint()[0]);

                    FinishSpawningActor(NeonMissile);
                    CacheLaunchInstance(NeonMissile,CurrentIndex);
                }
                HellFireMgrActor.MulticastPlayHellFireLaunchAudioEvent(LaunchTransform.GetLocation());
            }
            else
            {
                System::ClearAndInvalidateTimerHandle(SpawnInstanceTimerHandle);
            }
        }
    }

    UFUNCTION()
    void OnMissileStateChange(ANeonStageMissileBase MissileInstance,ENeonMissileStage NewState)
    {
        UNeonHellFireManagerComponent FireManagerComponent = MissileInstance.GetOwner().GetComponentByClass(UNeonHellFireManagerComponent);

        FMissileLaunchEvent EventData;
        EventData.MissileType = EEmitPayload::HellFire;
        EventData.MissilePtr = MissileInstance;
        EventData.PlayerUID = GetPlayerID();
        EventData.MissileStage = NewState;
        EventData.MissileIndex = MissileInstance.GetLaunchIndex();
        EventData.bIsLastOne = MissileInstance.GetLaunchIndex() == HellFireLaunchRounds-1;
        EventData.SpawnLocation = MissileInstance.GetActorLocation();
        EventData.HomingLocation =GetLaunchTargetPoint()[0];
        FGameplayTag Tag;
        FireManagerComponent.OnSpawnHellFire(Tag,EventData);


        if(NewState == ENeonMissileStage::ToComplete)
        {
            CurrentCompeletNum++;
            if(CurrentCompeletNum >= HellFireLaunchRounds)
            {
                CallEndPolicy();
            }
        }
    }


}