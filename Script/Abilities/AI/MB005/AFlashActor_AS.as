

UCLASS()
class AFlash_AS : AActor
{


    UPROPERTY(EditDefaultsOnly,Category = "Skill Config | DataAsset")
    TObjectPtr<UFlashDataAsset> FlashDataAsset;

    UPROPERTY(DefaultComponent,RootComponent)
    USceneComponent SceneRoot;

    UPROPERTY(DefaultComponent)
    UPostProcessComponent PostProcessComp;
   
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | MaterialInst")
    // TSoftObjectPtr<UObject> MaterialInst;
    
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | Time")
    // float FlashDuration = 3.f;


    
    FTimerHandle FlashTimerHandle;
    
    float Time = 0.f;



















    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        
        FlashPlayers();

    }




    UFUNCTION()
    void FlashPlayers()
    {
        FlashTimerHandle = System::SetTimerByName(this, n"FlashCallBack", 0.01f, bLooping = true);

    }

    UFUNCTION()
    void FlashCallBack()
    {
        Time += 0.01f;
        if(Time >= FlashDataAsset.Get().FlashDuration)
        {
            System::ClearAndInvalidateTimerHandle(FlashTimerHandle);
            Time = 0.f;
        }
        else
        {
            if(FlashDataAsset.Get().MaterialInst.Get() == nullptr) return;
            if(!PostProcessComp.Settings.WeightedBlendables.Array.IsEmpty() )
            {
                PostProcessComp.Settings.WeightedBlendables.Array[0].Weight = (FlashDataAsset.Get().FlashDuration - Time);
            }
            else
            {
                FWeightedBlendable Value;
                Value.Weight = 1;
                Value.Object = FlashDataAsset.Get().MaterialInst.Get();
                PostProcessComp.Settings.WeightedBlendables.Array.Add(Value);
            }
        }


    }


};