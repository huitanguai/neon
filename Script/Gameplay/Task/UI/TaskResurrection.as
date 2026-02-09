
class UTaskResurrection : UUserWidget
{
    UPROPERTY(BindWidget)
    URichTextBox TxtItemNum;

    UPROPERTY(EditAnywhere, Category = "Config | TxtColor")
    FLinearColor NotEnoughColor;

    UPROPERTY(EditAnywhere, Category = "Config | TxtColor")
    FLinearColor EnoughColor;

    UPROPERTY(EditAnywhere, Category = "Config | TxtColor")
    FLinearColor ShadownColor;

    UPROPERTY(EditAnywhere, Category = "Config | TxtColor")
    FVector2D ShadowOffset;

    const int32 UseItemID = 50501101;//
    const int32 UseItemID_Free = 50501102;//免费复活券
    private TSet<int32> _TargetItemArr;

    FGameplayMessageListenerHandle InventoryStackEventHandle;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Log("UTaskResurrection Construct");

        System::SetTimerByName(this, n"_DelayUpdateResurrectionCount", 2.0f, false);

        _TargetItemArr.Add(UseItemID);
        _TargetItemArr.Add(UseItemID_Free);
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        Log("UTaskResurrection Destruct");
        UGameplayMessageSubsystem::Get().UnregisterListener(InventoryStackEventHandle);
    }

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        Log("UTaskResurrection OnInitialized");
        InventoryStackEventHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::MessageTag_Backpack_ItemChanged, this, n"_OnItemChanged", FBackpackItemChangeMessage());
    }

    UFUNCTION()
    private void _DelayUpdateResurrectionCount()
    {
        if(!IsValid(_GetPlayerState())) return;
        
        ALyraPlayerState SLPS = Cast<ALyraPlayerState>(_GetPlayerState());
        ULyraInventoryManagerComponent IMC =  SLPS.GetComponentByClass(ULyraInventoryManagerComponent);
	    if (!IsValid(IMC)) return;

        int64 PlayerUID = SLPS.GetPlayerUID();
        FString PlayerName = SLPS.GetPlayerName();
        int32 Count = IMC.GetTotalItemCountByConfigID(UseItemID);
        int32 Count_Free = IMC.GetTotalItemCountByConfigID(UseItemID_Free);
        
        _SetItemNum(Count_Free, Count);
        Log(f"_DelayUpdateResurrectionCount PlayerUID:{PlayerUID} PlayerName:{PlayerName} ItemId:{UseItemID} Count:{Count} ItemId_Free:{UseItemID_Free} Count_Free:{Count_Free}");
    }

    UFUNCTION()
    private void _OnItemChanged(FGameplayTag Channel, FBackpackItemChangeMessage& Payload)
    {
        Log(f"UTaskResurrection _OnItemChanged Channel:{Channel.GetTagName()} ItemID:{Payload.ItemID}");
        if(Payload.BackpackComponent.GetOwner() == _GetPlayerState() && _TargetItemArr.Contains(Payload.ItemID))
        {
            int32 TotalCount_Person = Payload.BackpackComponent.GetTotalQuantityByItemID(UseItemID, EItemSourceType::Type_Bag);
            int32 TotalCount_Shared = Payload.BackpackComponent.GetTotalQuantityByItemID(UseItemID, EItemSourceType::Type_SharedBag);
            int32 TotalCount = TotalCount_Person + TotalCount_Shared;
            int32 TotalCount_Free = Payload.BackpackComponent.GetTotalQuantityByItemID(UseItemID_Free, EItemSourceType::None);
            _SetItemNum(TotalCount_Free, TotalCount);
            Log(f"UTaskResurrection _OnItemChanged InventoryOwner.GetOwner() == PlayerState TotalCount:{TotalCount} TotalCountFree:{TotalCount_Free}");
        };
    }

    private APlayerState _GetPlayerState()
    {
        APlayerController Controller =  GetOwningPlayer();
        if (!IsValid(Controller) || !IsValid(Controller.PlayerState)) return nullptr;

        return Controller.PlayerState;
    }

    /**设置显示复活次数 */
    private void _SetItemNum(int32 FreeCount, int32 CostCount)
    {
        ViewUtil::SetActive(TxtItemNum, true);
        if(CostCount > 0)
        {
            FString Str = f"<span color=\"#ffffffff\" shadow=\"-1;1;#0000004D\">{FreeCount}</><span color=\"#74FFE0FF\" shadow=\"-1;1;#74FFE04D\">+{CostCount}</>";
            TxtItemNum.SetText(FText::FromString(Str));
        }
        else
        {
            FString Str = f"<span color=\"#ffffffff\" shadow=\"-1;1;#0000004D\">{FreeCount}</>";
            TxtItemNum.SetText(FText::FromString(Str));
        }
    }
}