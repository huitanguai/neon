
UCLASS()

class AAIChargeActor_AS : AAIChargeActor
{


    UPROPERTY(BlueprintReadWrite,Category = "Skill Config | DataAsset")
    TObjectPtr<UFlashDataAsset> FlashDataAsset;

    UPROPERTY(DefaultComponent,RootComponent)
    USceneComponent SceneRoot;

    UPROPERTY(DefaultComponent)
    USphereComponent SphereComp;
   
    // //蓄力特效
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | SystemTemplate ")
    // TObjectPtr<UNiagaraSystem> ChargeFX;

    // //爆炸特效
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | SystemTemplate ")
    // TSoftObjectPtr<UNiagaraSystem> ExplodeFX;

    // //照相特效
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | SystemTemplate ")
    // TSoftObjectPtr<UNiagaraSystem> FlashFX;

    UPROPERTY()
    TObjectPtr<UGA_MonsterAdvace> OwningGameplayAbility = nullptr;

    UPROPERTY()
    FTimerHandle DelayTimerHandle;


    UFUNCTION(BlueprintOverride)
    void ConstructionScript()
    {
      
        SphereComp.SphereRadius = 200.f;
        SphereComp.bHiddenInGame = true;
        SphereComp.SetCollisionProfileName(n"BlockAllDynamic");
        

        
    }
   

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        SphereComp.SetHiddenInGame(!FlashDataAsset.Get().bIsDrawCollision);
    }

    UFUNCTION(BlueprintOverride)
    void OnActorDestroyed()
    {
      
        
        if(IsValid(OwningGameplayAbility.Get()))
        {
            
            
            
            OwningGameplayAbility.Get().ExplodeCharge();

            OwningGameplayAbility.Get().ChargeActor = nullptr;  
            

        }
        
        DestroyActor();
        
    }



 


};