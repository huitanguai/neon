class UBagShareDetailsItem : UUserWidget
{
    UPROPERTY(BindWidget)
    UCanvasPanel FrameMember;//有数据

    UPROPERTY(BindWidget)
    UCanvasPanel FrameNull;//无数据

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtName;

    UPROPERTY(BindWidget)
    ULoopScrollGrid LoopScrollGrid;

    UPROPERTY(BindWidget)
    UBorder BorderColor;

    int32 MemberIndex = -1;
    int64 PlayerUID = 0;
    int32 SelectIndex = -1;


    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        LoopScrollGrid.OnRefreshItemByStep.AddUFunction(this, FName("UpdateBagItem"));
        ResetPlayerDataShow();
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        LoopScrollGrid.OnRefreshItemByStep.Unbind(this, FName("UpdateBagItem"));
    }

    void SetData(int32 M_Index, int64 M_PlayerUid)
    {
        MemberIndex = M_Index;
        PlayerUID = M_PlayerUid;
        _SetPlayerDataShow(PlayerUID > 0);
        _SetItemCount();
        _SetPlayerNameAndColor();
    }

    private void _SetItemCount()
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponentByPlayerUID(PlayerUID);
        if(BackpackComponent != nullptr)
        {
            LoopScrollGrid.SetItemCount(BackpackComponent.Bags[EItemSourceType::Type_SharedBag].BagCapacity);
        }
    }

    private void _SetPlayerNameAndColor()
    {
        if(PlayerUID <=0) return;

        ALyraPlayerState LPS = BagUtil::GetPlayerStateByPlayerUID(PlayerUID);
        if(!IsValid(LPS)) return;

        FString PlayerName = LPS.GetPlayerName();
        TxtName.SetText(FText::FromString(PlayerName));

        FLinearColor PlayerColor = LPS.GetPlayerNameColor();
        BorderColor.SetContentColorAndOpacity(PlayerColor);
    }

    private void ResetPlayerDataShow()
    {
        ViewUtil::SetActive(FrameMember,false);
        ViewUtil::SetActive(FrameNull,false);
    }

    private void _SetPlayerDataShow(bool bHasMemberData = true)
    {
        ViewUtil::SetActive(FrameMember, bHasMemberData);
        ViewUtil::SetActive(FrameNull, !bHasMemberData);
    }

    UFUNCTION()
    void UpdateBagItem(UWidget Item, int32 Index)
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponentByPlayerUID(PlayerUID);
        if(BackpackComponent != nullptr)
        {
            UBagItem BagItem = Cast<UBagItem>(Item);
            if(BagItem != nullptr)
            {
                if(BackpackComponent.Bags[EItemSourceType::Type_SharedBag].BagMap.Contains(Index))
                {
                    BagItem.SetData(BackpackComponent.Bags[EItemSourceType::Type_SharedBag].BagMap[Index], Index, SelectIndex, EItemFromtype::TYPE_SHAREDBAG,0,0, PlayerUID);
                }else
                {
                    BagItem.SetData(nullptr, Index, SelectIndex, EItemFromtype::TYPE_SHAREDBAG, 0,0, PlayerUID);
                }
            }
        }
    }

    int32 GetIndex()
    {
        return MemberIndex;
    }
}