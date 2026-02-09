// 玩家拾取物
class UTaskItemComponent:UActorComponent
{
    //服务端数据 当前拾取物品
    AActor HandleActor;

    UPROPERTY(BlueprintReadOnly,Replicated)
    bool bHasGet = false;

     UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        this.SetIsReplicated(true);
    }

    void Server_SetPlayerTaskItem(AActor InActor)
    {
        HandleActor = InActor;
        if(InActor != nullptr)
        {
            bHasGet = true;
        }else
        {
            bHasGet = false;
        }
    }

    UFUNCTION(Server)
    void SendPickItem_Server(int64 M_PlayerUID,FVector CharacterLoc,int32 ActorId,int64 InstanceId)
    {
        UPickItemMgr::Get().ServerPickItem(M_PlayerUID,CharacterLoc,ActorId,InstanceId);

    }

    UFUNCTION(Server)
    void SendSubmitPickItem_Server(int64 M_PlayerUID,APickItemBase PickItem)
    {
        PickItem.SetPickItemPick(true,M_PlayerUID);
        PickItem.RpcShowPickItemDetail_NetMulticast(M_PlayerUID,PickItem.ActorId,PickItem.GetActorLocationInstanceId(),true,true);
    }

    UFUNCTION(Server)
    void PlayerDeathStarted_Server(int64 M_PlayerUID,FVector CharacterLoc,int32 M_ActorId,int64 InstanceId)
    {
        UPickItemMgr::Get().ServerPlayerDeathStarted(M_PlayerUID,CharacterLoc,M_ActorId,InstanceId);
    }

    UFUNCTION(Server)
    void SendSubmitCannonBase_Server(int64 M_PlayerUID,ACannonBase UpItem)
    {
        UpItem.SetTaskItemState(ETaskItemState::State3);
        FTaskMessageStruct SendStruct;
        SendStruct.ItemActorId = UpItem.ActorId;
        SendStruct.TaskActorId = UpItem.GetOuterLevelInstanceOwnerTaskActorGuid();
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(UpItem,GameplayTags::Event_StateTree_Task_FinishActorInteraction, SendStruct);
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(UpItem,GameplayTags::Event_StateTree_Item_CannonUpdate,SendStruct);
    }


    //带有动作的拾取


    //服务端数据 当前拾取物品
    APickMontageItemBase PlayerPickItem;

    void OnPlayerDropItem(int32 Dir = 1)
    {
        if(IsValid(PlayerPickItem))
        {
            PlayerPickItem.OnPlayerPutDownItem();
            PlayerPickItem.DetachFromActor();
            FVector NewLocation, StartLocation, EndLocation;
            FRotator NewRotator;
            FHitResult Hits;

            APlayerController PC = Cast<APlayerController>(GetOwner());
            if(!IsValid(PC)) return;
            APawn Player = Cast<APawn>(PC.GetControlledPawn());
            if(!IsValid(Player)) return;

            StartLocation = Player.GetActorForwardVector() * 100 * Dir + Player.GetActorLocation() + FVector(0,0,200);
            EndLocation = StartLocation + FVector(0,0,-2000);

            System::LineTraceSingleByChannel(Hits, StartLocation, EndLocation, ECollisionChannel::ECC_Visibility);
            //System::DrawDebugSphere(Hits.Location, 100, 12, FLinearColor::Black, 10);
            //System::DrawDebugSphere(StartLocation,  10, 12, FLinearColor::Red, 10);

            NewRotator = Player.GetActorRotation();
            NewLocation = Hits.Location;
            if(Neon::IsDedicatedServerOrStandalone(this))
            {
                PlayerPickItem.OnDropSetLocation(NewLocation, NewRotator);
                PlayerPickItem.SetPickItemPick(false, 0);
            }
            else
            {
                PlayerPickItem.SetActorLocation(NewLocation);
                PlayerPickItem.SetActorRotation(NewRotator);
            }

            PlayerPickItem = nullptr;
        }
    }

    UFUNCTION(Server)
    void SendSubmitGACannonBase_Server(int64 M_PlayerUID,ACannonBase UpItem)
    {
        UDeviceGiveAbilityComponent_AS DGAC = UpItem.GetComponentByClass(UDeviceGiveAbilityComponent_AS);
        if(!IsValid(DGAC)) return;
        DGAC.GiveAbility(M_PlayerUID, UpItem);
    }
}