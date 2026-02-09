
UCLASS()

class ADecal_1005 : AAIChargeActor
{

    UPROPERTY(EditAnywhere,Category = "DataConfig")
    USlashDataAsset SlashData;

    
    UPROPERTY(BlueprintReadWrite)
    FVector CurrentLocation;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        CurrentLocation = GetActorLocation();
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(SlashData == nullptr)
        {
            Log("SlashData 未配置");
        }
        else
        {
            SetActorLocation(Math::VInterpTo(GetActorLocation(),CurrentLocation,DeltaSeconds,SlashData.Smooth));
        }

    }

 


};