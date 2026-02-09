// 玩家按M键打开大地图时，接收消息
UCLASS()
class AOpenLargeMapBase_AS : ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent DefaultSceneRoot;

    UPROPERTY()
    FOpenLargeMapParam OutMessageStruct;

    FGameplayMessageListenerHandle Handle;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        //Handle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Ability_Map_LargeMap, this, n"OnOpenLargeMap", OutMessageStruct);
    }

    UFUNCTION()
    void OnOpenLargeMap(FGameplayTag InGameplayTag, FOpenLargeMapParam InMsg)
    {
        Log(n"LogStateTree", "AOpenLargeMapBase_AS::OnOpenLargeMap");
        if (InMsg.IsOpenLargeMap)
        {
            OnOpenLargeMapImpl();
        }
    }

    UFUNCTION()
    void OnOpenLargeMapImpl()
    {
        // 在子类中按需重写此方法
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        UGameplayMessageSubsystem::Get().UnregisterListener(Handle);
    }
}