UCLASS(Abstract)
class ULaunchPolicy_AutoHoming_Script : UNeonUltimateLaunchPolicyBase
{
    default bIsReplicate = true;

    // 超导脉冲领域蓝图类
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoHoming|Config")
	TSubclassOf<AActor> AutoHomingBPClass;

	// 信标蓝图类, 用于设置导航转向点
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoHoming|Config")
	TSubclassOf<AActor> AutoHomingBeacon;

	// 自动索敌区域蓝图类
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoHoming|Config")
	TSubclassOf<AActor> HomingAreaBPClass;

	/** 领域装置悬停高度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoHoming|Config")
	float HoveringHeight = 1000.0f;


    UFUNCTION(BlueprintOverride)
    void OnReadyToLaunch()
    {
        if(!HasAuthority())
        {
            return;
        }

        // Modify spawn location
        FTransform StartTransform = GetLaunchTransform(0);

        // Spawn AutoHomingArea
        FTransform SpawnTransform(Neon::CalculateCentroid(GetLaunchTargetPoint()));

        // Spawn Beacon
        AActor BeaconInst = SpawnActor(AutoHomingBeacon, StartTransform.GetLocation(),StartTransform.GetRotation().Rotator(),NAME_None,true);
        Neon::SetActorInstigator(BeaconInst,GetCurrentUserCharacter());
        FinishSpawningActor(BeaconInst);

            // Spawn the Missile
        ANeonStageMissileBase NeonMissile = Cast<ANeonStageMissileBase>(SpawnActor(AutoHomingBPClass, StartTransform.GetLocation(),StartTransform.GetRotation().Rotator(),NAME_None,true));
        if(IsValid(NeonMissile))
        {
            Neon::SetActorInstigator(NeonMissile,GetCurrentUserCharacter());
            NeonMissile.SetOwner(GetTrainBase());
            FinishSpawningActor(NeonMissile);

            // 领域装置悬停在空中
            FVector EndPoint = GetLaunchTargetPoint()[0] + FVector(0.0f, 0.0f, HoveringHeight);
    

            NeonMissile.InitInstanceData(GetPolicyInstanceHandle(),0);
            NeonMissile.LaunchMissile(BeaconInst, EndPoint);
            CacheLaunchInstance(NeonMissile,0);
            NeonMissile.OnUltimateInstanceComplete.AddUFunction(this,n"OnLaunchComplete");
        }

        TArray<ALyraCharacter> AllPlayerCharacter;
        AGameStateBase GameStateBase = Gameplay::GetGameState();
        if(IsValid(GameStateBase))
        {
            for(APlayerState PlayerState : GameStateBase.PlayerArray)
            {
                if(IsValid(PlayerState.GetPawn()))
                {
                    AllPlayerCharacter.Add(Cast<ALyraCharacter>(PlayerState.GetPawn()));
                }
            }
        }
        for(ALyraCharacter Character : AllPlayerCharacter)
        {
            if(!IsValid(Character))
            {
                continue;
            }
            ANeonSkillHomingArea HomingArea = Cast<ANeonSkillHomingArea>(SpawnActor(HomingAreaBPClass, SpawnTransform.GetLocation(),SpawnTransform.GetRotation().Rotator(),NAME_None,true));
            if(IsValid(HomingArea))
            {
                HomingArea.SetOwner(Character);
                Neon::SetActorInstigator(HomingArea,Character);
                FinishSpawningActor(HomingArea);
                // 缓存导弹指针
                HomingArea.CacheMissileInst(NeonMissile);
            }
        }
        PushNewPolicyState(EUltimateLaunchPolicyStateType::OnLaunch);
    }

    UFUNCTION()
    void OnLaunchComplete(AActor Instance)
    {
        CallEndPolicy();
    }
}