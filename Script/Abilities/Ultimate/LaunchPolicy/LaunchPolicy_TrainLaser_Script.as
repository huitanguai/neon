UCLASS(Abstract)
class ULaunchPolicy_TrainLaser_Script : UNeonUltimateLaunchPolicyBase
{
    default bIsReplicate = true;
    // 列车激光蓝图实例
	UPROPERTY(Category = "TrainLaser|Config")
	TSubclassOf<AActor> TrainLaserBPClass;

    UFUNCTION(BlueprintOverride)
    void OnReadyToLaunch()
    {
        if(HasAuthority())
        {
            for(FVector Targetpoint : GetLaunchTargetPoint())
            {
                // 在权威端生成Actor
                ANeonSkillTrainLaser TrainLaser = Cast<ANeonSkillTrainLaser>(SpawnActor(TrainLaserBPClass, GetTrainBase().GetActorTransform().GetLocation(),FRotator::ZeroRotator,NAME_None,true));
                if(IsValid(TrainLaser))
                {
                    TrainLaser.SetOwner(GetTrainBase());
                    //TrainLaser.SetInstigator(Payload.CauseCharacter);
                    Neon::SetActorInstigator(TrainLaser,GetCurrentUserCharacter());
                    TrainLaser.InitInstanceData(GetPolicyInstanceHandle(),0);
                    TrainLaser.LaunchLaser(Targetpoint);

                    
                    TrainLaser.OnUltimateInstanceComplete.AddUFunction(this,n"OnLaunchComplete");
                    CacheLaunchInstance(TrainLaser,0);
                    FinishSpawningActor(TrainLaser);
                }
            }
            PushNewPolicyState(EUltimateLaunchPolicyStateType::OnLaunch);
        }
    }

    UFUNCTION()
    void OnLaunchComplete(AActor Instance)
    {
        CallEndPolicy();
    }
}