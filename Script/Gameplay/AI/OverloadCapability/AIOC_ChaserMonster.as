UCLASS(Meta = (DisplayName = "Chaser Monster (追踪怪物)"))
class UAIOC_ChaserMonster_AS : UNeonAIOverloadCapabilityInstance
{
    UFUNCTION(BlueprintOverride)
    void OnEnableOverloadCapability(AActor InProcessAI) const
    {
        Log("OnProcessOverloadCapability::InProcessAI");
    }
}