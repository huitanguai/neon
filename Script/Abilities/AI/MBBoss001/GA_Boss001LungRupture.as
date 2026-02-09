UCLASS(Meta = (DisplayName = "Boss001肺部破坏效果"))
class UGA_Boss001LungRupture_AS : UNeonAIAbilityMontageBase
{
    // 肺部名字
    UPROPERTY(Category = "Config")
    TArray<FName> LungPartNames;
        
    // default bAutoPlayMontageWhenAbilityActivated = false;

    // 肺部被破坏成功了
    bool bLungPartDestroyedSucceed = false;

    UPROPERTY(NotEditable)
    private TObjectPtr<UNeonAIMBBoss001Component> MBBoss001Component;

    UFUNCTION(BlueprintOverride)
    void OnAbilityAdded()
    {
        MBBoss001Component = GetOwningActorFromActorInfo().GetComponentByClass(UNeonAIMBBoss001Component);
        if (IsValid(MBBoss001Component.Get()))
        {
            MBBoss001Component.Get().PartStateChangeDelegate.AddUFunction(this, n"OnPartDestroyed");
        }
    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {   
    }

    UFUNCTION(BlueprintOverride)
    void OnAbilityRemoved()
    {
        MBBoss001Component.Get().PartStateChangeDelegate.UnbindObject(this);
    }

    // 当怪物的某个部位破坏了
    UFUNCTION()
    private void OnPartDestroyed(FName PartName, bool bLive)
    {   
        bool bPartDestroyed = true;
        for (FName TempName : LungPartNames)
        {
            if (MBBoss001Component.Get().GetPartIsValid(TempName))
            {
                bPartDestroyed = false;
                break;
            }
        }

        if (bPartDestroyed)
        {
            bLungPartDestroyedSucceed = true;
            MBBoss001Component.Get().PartStateChangeDelegate.UnbindObject(this);
            GetLyraAbilitySystemComponentFromActorInfo().TryActivateAbilityByClass(GetClass());
        }
    }
}