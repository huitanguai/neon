// 玩家开启奖励箱时，接收消息
UCLASS()
class AOpenBoxBase_AS : ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent DefaultSceneRoot;

    UPROPERTY()
    FOpenBoxMessage OutMessageStruct;

    FGameplayMessageListenerHandle Handle;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Handle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::ItemTag_Box_Open, this, n"OnOpenBox", OutMessageStruct);
    }

    UFUNCTION()
    void OnOpenBox(FGameplayTag InGameplayTag, FOpenBoxMessage InMsg)
    {
        Log(n"LogStateTree", "AOpenBoxBase_AS::OnOpenBox");
        if (InMsg.IsBoxOpened)
        {
            OnOpenBoxImpl();
        }
    }

    UFUNCTION()
    void OnOpenBoxImpl()
    {
        // 在子类中按需重写此方法
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        UGameplayMessageSubsystem::Get().UnregisterListener(Handle);
    }
}
