UCLASS(Abstract)
class ULaunchPolicy_GuidedStrike_Script : UNeonUltimateLaunchPolicyBase
{
    default bIsReplicate = true;

    UPROPERTY(BlueprintReadWrite,Category = "Config | GameplayEffect")
    TObjectPtr<UGuidedStrikeData> ConfigData;

    UFUNCTION(BlueprintOverride)
    void OnReadyToLaunch()
    {
        if(HasAuthority())
        {
            AUltimateLaunchInstanceBase LaunchInstance = Cast<AUltimateLaunchInstanceBase>(SpawnActor(ConfigData.Get().LaunchClass,GetLaunchTransform(0).GetLocation(),GetLaunchTransform(0).GetRotation().Rotator()));
            if(IsValid(LaunchInstance))
            {
                //LaunchInstance.InitInstanceData(GetPolicyInstanceHandle(),0);
                LaunchInstance.SetOwner(GetCurrentUserCharacter());
                CacheLaunchInstance(LaunchInstance,0);
                PushNewPolicyState(EUltimateLaunchPolicyStateType::OnLaunch);
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnLaunchInstance(AUltimateLaunchInstanceBase Instance, int Index)
    {
        ANeonScriptGuidedMissile GuidedMissile = Cast<ANeonScriptGuidedMissile>(Instance);
        if(IsValid(GuidedMissile))
        {
            if(HasAuthority())
            {
                GuidedMissile.Launch(GetCurrentUserCharacter());
                GuidedMissile.UpdateTargetLocation(GetLaunchTargetPoint()[0]);
            }
            //GuidedMissile.OnDestroyed.AddUFunction(this,n"OnInstanceDestroy");
            GuidedMissile.OnUltimateInstanceComplete.AddUFunction(this,n"OnInstanceComplete");
        }
    }

    UFUNCTION()
    void OnInstanceComplete(const AActor Instance)
    {
        ANeonScriptGuidedMissile GuidedMissile = Cast<ANeonScriptGuidedMissile>(Instance);
        if(!IsValid(GuidedMissile))
        {
            return;
        }
        if(HasAuthority())
        {
     

            TArray<AActor> IgnoreActors;
            IgnoreActors.Add(GetCurrentUserCharacter());

            TArray<AActor> PreTargetActors;
            System::SphereOverlapActors(GuidedMissile.TrackingTargetLocation,ConfigData.Get().DamageRadius,ConfigData.Get().DamageObjectType,nullptr,IgnoreActors,PreTargetActors);

            if(PreTargetActors.Num()>0)
            {
                FNeonDamageContext DamageContext;
                DamageContext.Instigator = GetCurrentUserCharacter();
                //DamageContext.DamageCauser = Instance;
                //DamageContext.DamageHitResult = HitResult;
                float DamageRatio = GuidedMissile.BlockByGround? ConfigData.Get().BlockByGorundDamageRatio : 1.f;
                DamageContext.Damage = ConfigData.Get().DamageValue * DamageRatio;
                DamageContext.DamageTypeTag = ConfigData.Get().DamageTypeTag;
                DamageContext.CommonDamageInfo = ConfigData.Get().CommonDamageConfig;
                
                for(AActor TargetItem : PreTargetActors)
                {
                    if(!NeonAI::IsHostile(GetCurrentUserCharacter(),TargetItem) || !System::DoesClassImplementInterface(TargetItem.GetClass(),UNeonDamageHandlerInterface))
                    {
                        continue;
                    }
                    // 施加伤害
                    UNeonHitCommon::ApplyDamage(TargetItem, DamageContext);
                }
            }
            CallEndPolicy();
        }
    }
}