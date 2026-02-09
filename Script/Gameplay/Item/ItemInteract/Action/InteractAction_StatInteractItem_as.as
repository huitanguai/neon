UCLASS(meta = (DisplayName = "统计交互物件通过行为ID"))
class UInteractAction_StatInteractItem_as : UInteractActionBase
{   

    int32 ClientSpawnAmountForTheAction = 0;

    UFUNCTION(BlueprintOverride)
    void InitAs(ANeonItemInteractBase ItemInteract)
    {
        StartStatSpawnAmount(ItemInteract);
    }

    UFUNCTION(BlueprintOverride)
    void DoEndAs(ANeonItemInteractBase ItemInteract)
    {
        EndStatSpawnAmount(ItemInteract);
    }

    // 处理统计道具生成开始
    void StartStatSpawnAmount(ANeonItemInteractBase ItemInteract)
    {
        if(nullptr == ItemInteract)
        {
            return;
        }

        if(nullptr == ItemInteract.GetWorld())
        {
            return;
        }
        ENetMode NetMode = ItemInteract.GetWorld().GetNetMode();
        if(NetMode != ENetMode::NM_DedicatedServer)
        {
            return;
        }
        ++ClientSpawnAmountForTheAction;
    }

    // 处处理统计道具结束
    void EndStatSpawnAmount(ANeonItemInteractBase ItemInteract)
    {
        if(nullptr == ItemInteract)
        {
            return;
        }
        
        if(nullptr == ItemInteract.GetWorld())
        {
            return;
        }
        ENetMode NetMode = ItemInteract.GetWorld().GetNetMode();
       if(NetMode != ENetMode::NM_DedicatedServer)
        {
            return;
        }
        --ClientSpawnAmountForTheAction;
        if(ClientSpawnAmountForTheAction <= 0)
        {
            ClientSpawnAmountForTheAction = 0;
            auto _World = FAngelscriptGameThreadScopeWorldContext(ItemInteract.GetWorld());
            
            FNeonMessageWithBool InteractiveItemClear;
            InteractiveItemClear.bFlag = true;
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::MessageTag_InteractItem_EndStat, InteractiveItemClear);
        }
    }
};