UCLASS()
class UNeonAIDeliverySpawner_Around : UNeonAIDeliveryScriptSpawnerBase
{
    UFUNCTION(BlueprintOverride)
    void Initialize(UNeonAISpawnerSubsystemBase DeliverySubsystem)
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void Reset()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    bool GenerateLocation_Sync(float DeltaTime)
    {
        if (!IsValid(CachedDeliverySubsystem))
        {
            return false;
        }

        //auto ViewerSubsystem = UNeonAIViewerSubsystem::Get();


        return true;
    }

    UFUNCTION(BlueprintOverride)
    void ProcessSpawning(float DeltaTime)
    {
        
    }

    UPROPERTY(EditAnywhere)
    int DeliveryNum = 10;

    UPROPERTY(EditAnywhere)
    int MaxSpawnNumPerFrame = 1;

    int TotalDeliveriedNum = 0;
}