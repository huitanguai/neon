
class USelectItem : USelectItemBase
{
    UPROPERTY(BindWidget)
    UCommonTextBlock Text;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtNum;

    UPROPERTY(BindWidget)
    UImage ImgIcon;

    UPROPERTY(BindWidget)
    UHorizontalBox HBoxTickets;

    private bool bEnoughMoney = true;
    private bool bHorver = false;

    private FTimerHandle ClearTipsHandle;

    private TArray<UNeonCommonTxtTips_Lv3> TxtTipsArr;

    UPROPERTY(Transient,Category = "Config",meta = (DisplayName = "金币足够颜色"))
    FLinearColor EnoughColor;

    UPROPERTY(Transient, Category = "Config",meta = (DisplayName = "金币不足颜色"))
    FLinearColor DeficiencyColor;

    UPROPERTY(Transient,Category = "Config",meta = (DisplayName = "Hover金币足够颜色"))
    FLinearColor HoverEnoughColor;

    UPROPERTY(Transient, Category = "Config",meta = (DisplayName = "Hover金币不足颜色"))
    FLinearColor HoverDeficiencyColor;

    UPROPERTY(Transient, Category = "Config",meta = (DisplayName = "Hover状态满足字体颜色"))
    FLinearColor HoveredSatisfyColor;

    UPROPERTY(Transient, Category = "Config",meta = (DisplayName = "UnHover状态满足字体颜色"))
    FLinearColor UnHoveredSatisfyColor;

    UPROPERTY(Transient, Category = "Config",meta = (DisplayName = "Hover状态不满足字体颜色"))
    FLinearColor HoveredDissatisfyColor;

    UPROPERTY(Transient, Category = "Config",meta = (DisplayName = "UnHover状态不满足字体颜色"))
    FLinearColor UnHoveredDissatisfyColor;

    void OnHoveredHandle() override
    {
        Text.SetColorAndOpacity(bEnoughMoney ? HoveredSatisfyColor : HoveredDissatisfyColor);
        OnItemHovered.Broadcast(this, Index);
        bHorver = true;
        SetIsEnoughMoney(bEnoughMoney);
    }

    void OnUnHoveredHandle() override
    {
        Text.SetColorAndOpacity(bEnoughMoney ? UnHoveredSatisfyColor : UnHoveredDissatisfyColor);
        OnItemUnHovered.Broadcast(this, Index);
        bHorver = false;
        SetIsEnoughMoney(bEnoughMoney);
    }

    void Select() override
    {
        if(bEnoughMoney)
        {
            bIsSelected = true;
            OnItemSelected.Broadcast(this, Index);
            //OnItemUpdate.Broadcast(this, Index);
        }
        else
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Room_Ticket_NotEnough"));
        }
    }

    UFUNCTION()
    void ClearAllTips()
    {
        ViewUtil::HideWnd(GameMainWndName::CommonTips);
    }

    void UnSelect() override
    {
        bIsSelected = false;
        //OnItemUpdate.Broadcast(this, Index);
    }

    UFUNCTION()
    bool GetIsEnoughMoney()
    {
        return bEnoughMoney;
    }

    UFUNCTION()
    void SetIsEnoughMoney(bool InEnough)
    {
        bEnoughMoney = InEnough;
        if(bEnoughMoney)
        {
            TxtNum.SetColorAndOpacity(bHorver ? HoverEnoughColor : EnoughColor);
        }
        else
        {
            TxtNum.SetColorAndOpacity(bHorver ? HoverDeficiencyColor : DeficiencyColor);
        }
    }
    
}