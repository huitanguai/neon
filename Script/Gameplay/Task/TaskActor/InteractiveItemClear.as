// 玩家拾取完一组可拾取物时，接受消息，ActionID相同的可拾取物为同一组
UCLASS()
class AInteractiveItemClearBase_AS : ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent DefaultSceneRoot;

    UPROPERTY()
    FNeonMessageWithBool InteractiveItemClear;

    FGameplayMessageListenerHandle Handle;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Handle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::MessageTag_InteractItem_EndStat, this, n"OnInteractiveItemClear", InteractiveItemClear);
    }

    UFUNCTION()
    void OnInteractiveItemClear(FGameplayTag InGameplayTag, FNeonMessageWithBool InMsg)
    {
        Log(n"LogStateTree", "AInteractiveItemClearBase_AS::OnInteractiveItemClear");
        if (InMsg.bFlag)
        {
            OnInteractiveItemClearImpl();
        }
    }

    UFUNCTION()
    void OnInteractiveItemClearImpl()
    {
        // 在子类中按需重写此方法
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        UGameplayMessageSubsystem::Get().UnregisterListener(Handle);
    }
}