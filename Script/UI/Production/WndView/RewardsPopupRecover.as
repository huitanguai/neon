// 回收获得道具弹窗，对应 WBP_Common_RewardsPopup_Recover
class URewardsPopupRecover : UWndBase
{
    private ULoopScrollBox ListRewards;
    private UWidgetAnimation AnimStart;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        ListRewards = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"ListRewards"));
        AnimStart = UMGWidget.GetAnimationByName(n"AnimStart");
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        if(ListRewards.IsValid_())
        {
            ViewUtil::BindLoopScrollBox(ListRewards, this, n"_OnUpdateRewardItem");
        }
        _RefreshList();

        // 播放开始动画，动画结束后调用 Hide
        if(IsValid(AnimStart))
        {
            UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
            FWidgetAnimationDynamicEvent AnimFinishedDelegate;
            AnimFinishedDelegate.BindUFunction(this, FName("_OnAnimStartFinished"));
            UMGWidget.BindToAnimationFinished(AnimStart, AnimFinishedDelegate);
            UMGWidget.PlayAnimation(AnimStart);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        if(ListRewards.IsValid_())
        {
            ViewUtil::UnbindLoopScrollBox(ListRewards, this, n"_OnUpdateRewardItem");
        }
        if(IsValid(AnimStart))
        {
            UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
            UMGWidget.StopAnimation(AnimStart);
        }
    }

    UFUNCTION()
    void _OnAnimStartFinished()
    {
        if(IsValid(AnimStart))
        {
            UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
        }
        Hide();
    }

    void _RefreshList()
    {
        URecoverRewardsPopupWndData Data = Cast<URecoverRewardsPopupWndData>(WndData);
        if(!Data.IsValid_() || !ListRewards.IsValid_())
        {
            return;
        }
        ListRewards.SetItemCount(Data.GetRewardCount());
    }

    UFUNCTION()
    void _OnUpdateRewardItem(UWidget InItem, int32 InIndex)
    {
        URecoverRewardsPopupWndData Data = Cast<URecoverRewardsPopupWndData>(WndData);
        if(!Data.IsValid_())
        {
            return;
        }
        FProductionRewardEntry Entry = Data.GetRewardByIndex(InIndex);
        if(Entry.ItemCfgID <= 0 || Entry.Count <= 0)
        {
            return;
        }

        // 列表项是 UItemSlot，这里临时构建一个 BackpackEntry 传给格子
        UItemSlot ItemSlot = Cast<UItemSlot>(InItem);
        if(!ItemSlot.IsValid_())
        {
            return;
        }
        UBackpackItemEntry EntryObj = NewObject(this, UBackpackItemEntry);
        if(!EntryObj.IsValid_())
        {
            return;
        }
        EntryObj.SetItemID(Entry.ItemCfgID);
        EntryObj.SetItemNum(Entry.Count);
        ItemSlot.SetData(EntryObj, EItemFromtype::TYPE_OTHER, true);
    }

}
