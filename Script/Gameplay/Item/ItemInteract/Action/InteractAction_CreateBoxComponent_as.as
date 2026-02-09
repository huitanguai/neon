UCLASS(meta = (DisplayName = "箱子创建数据组件"))
class UInteractAction_CreateBoxComponent_as : UInteractActionBase
{   
    UPROPERTY()
    TSubclassOf<UBoxLootComponent_as> ComponentClass;

    UFUNCTION(BlueprintOverride)
    void InitAs(ANeonItemInteractBase ItemInteract)
    {
        ENetMode NetMode = ItemInteract.GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_Client)
        {
            return;
        }
        if(nullptr == ItemInteract) return;
        ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(ItemInteract);
        if(nullptr == BoxContain) return;
        if(nullptr != BoxContain.GetComponentByClass(ComponentClass))
        {
            return;
        }
        UBoxLootComponent_as NewComponent = BoxContain.CreateComponent(ComponentClass);
        BoxContain.SetBoxLootComponent(NewComponent);
        NewComponent.SetOwnerBoxContain(BoxContain);
    }
};