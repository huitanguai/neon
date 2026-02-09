UCLASS(Abstract)
class ULaunchPolicy_ElecTower_Script : UNeonUltimateLaunchPolicyBase
{	
    default bIsReplicate = true;

    // 电网导弹蓝图实例
	UPROPERTY(Category = "ElecTower|Config|")
	TSubclassOf<AActor> ElecMissileBPClass;

	// 电网本体蓝图实例
	UPROPERTY(Category = "ElecTower|Config")
	TSubclassOf<AActor> ElecFenceBPClass;

	// 信标蓝图类, 用于设置导航转向点
	UPROPERTY(Category = "ElecTower|Config")
	TSubclassOf<AActor> BeaconBPClass;

	/** 电网发射偏移 */
	UPROPERTY(Category = "ElecTower|Config")
	FVector LaunchOffset = FVector(0.f, 0.f, 100.0f);

	/** 电网发射间隔 */
	UPROPERTY(Category = "ElecTower|Config")
	float LaunchDelay = 1.0f;

    UPROPERTY(Category = "ElecTower|Runtime")
    ANeonSkillElectricFence ElecFenceInstance;

    UPROPERTY(Category = "ElecTower|Runtime")
    FTimerHandle SpawnInstanceTimerHandle;
    UPROPERTY(Category = "ElecTower|Runtime")
    int32 CurrentIndex = -1;

    UPROPERTY(Category = "ElecTower|Runtime")
    int32 CurrentCompeletNum = 0;

    UFUNCTION(BlueprintOverride)
    void OnReadyToLaunch()
    {
        if(GetLaunchTargetPoint().Num() <= 0)
        {
            return;
        }
        if(HasAuthority())
        {
            AActor FenceInstance = SpawnActor(ElecFenceBPClass,(Neon::CalculateCentroid(GetLaunchTargetPoint()) + FVector(0.0f, 0.0f, 200.0f)),FRotator::ZeroRotator,NAME_None,true);
            if (IsValid(FenceInstance))
            {
                ElecFenceInstance = Cast<ANeonSkillElectricFence>(FenceInstance);
                ElecFenceInstance.SetOwner(GetCurrentUserCharacter());
            }
            SpawnInstanceTimerHandle = System::SetTimer(this,"LaunchInstance",LaunchDelay,true);
            FinishSpawningActor(FenceInstance);
            PushNewPolicyState(EUltimateLaunchPolicyStateType::OnLaunch);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnPolicyEnd()
    {
        ElecFenceInstance = nullptr;
        System::ClearAndInvalidateTimerHandle(SpawnInstanceTimerHandle);
        CurrentIndex = -1;
        CurrentCompeletNum = 0;
    }


    UFUNCTION()
    void LaunchInstance()
    {
        CurrentIndex++;
        if(GetLaunchTargetPoint().IsValidIndex(CurrentIndex))
        {
            FTransform StartTransform = GetLaunchTransform(CurrentIndex);
            // Spawn Beacon
			AActor BeaconInst = SpawnActor(BeaconBPClass, StartTransform.GetLocation(), StartTransform.GetRotation().Rotator());
            bool bIsLastOne = CurrentIndex == GetLaunchTargetPoint().Num();
            ANeonStageMissileBase NeonMissile = Cast<ANeonStageMissileBase>(SpawnActor(ElecMissileBPClass, StartTransform.GetLocation(), StartTransform.GetRotation().Rotator(),NAME_None,true));
            if(IsValid(NeonMissile))
            {
                NeonMissile.SetOwner(GetTrainBase());
                ElecFenceInstance.CacheMissileInst(NeonMissile,CurrentIndex);
                
                NeonMissile.InitInstanceData(GetPolicyInstanceHandle(),CurrentIndex);
                NeonMissile.LaunchMissile(BeaconInst, GetLaunchTargetPoint()[CurrentIndex]);

            
                NeonMissile.OnUltimateInstanceComplete.AddUFunction(this,n"OnLaucnhInstacneComplete");
            
                FinishSpawningActor(NeonMissile);
                CacheLaunchInstance(NeonMissile,CurrentIndex);
            }
        }
        else
        {
            System::ClearAndInvalidateTimerHandle(SpawnInstanceTimerHandle);
        }
    }

    UFUNCTION()
    void OnLaucnhInstacneComplete(AActor Instance)
    {
         CurrentCompeletNum++;
        if(CurrentCompeletNum == GetLaunchTargetPoint().Num())
        {
            CallEndPolicy();
        }
    }


}