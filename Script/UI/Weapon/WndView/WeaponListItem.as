// 武器列表项
event void FOnWeaponListItemSelectEvent(int32 Index);

class UWeaponListItem : UWeaponItemBase
{
    UPROPERTY(BindWidget)
    private UImage ImgItemIcon; // 武器图标

    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtItemName; // 武器名称

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameSelect; // 选中状态框

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameInstalled; // 已装备状态框

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameLock; // 未解锁状态框

    // 锁定状态（ListItem特有）
    private bool bIsLocked = false;

    // 事件声明
    FOnWeaponListItemSelectEvent OnItemSelectEvent;

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        _InitBaseData();
        bIsLocked = false;
        _UpdateLockState();
        OnItemSelectEvent.Clear();
    }

    UFUNCTION(BlueprintOverride)
    private void Destruct()
    {
        _CleanupBaseData();
        OnItemSelectEvent.Clear();
    }

    protected void _OnBtnItemClick() override
    {
        // Log(f"WeaponListItem OnBtnItemClick Index:{ItemIndex}");
        OnItemSelectEvent.Broadcast(ItemIndex);
    }

    // 设置数据
    void SetData(FWeaponData WeaponData) override
    {
        // 调用基类方法设置基础数据
        CurrentWeaponData = WeaponData;
        CurrentItemData = WeaponData.ItemData;
        WeaponCfgID = WeaponData.WeaponCfgID;
        // 如果 ItemData 为 null，表示未解锁
        bool bLocked = !IsValid(WeaponData.ItemData);
        SetLockState(bLocked);
        if(bLocked)
        {
            // 未解锁状态：使用配置ID显示武器信息
            SetInstalledState(false);
            _ShowLockedWeaponItem();
        }
        else
        {
            // 已解锁状态：显示武器数据
            SetInstalledState(WeaponData.ItemData.GetIsEquipped());
             
            _ShowWeaponItem();
        }
    }

    // 设置未解锁状态
    void SetLockState(bool bLocked)
    {
        if(bIsLocked != bLocked)
        {
            bIsLocked = bLocked;
            _UpdateLockState();
        }
    }

    // 是否未解锁
    bool IsLocked() const
    {
        return bIsLocked;
    }

    // 显示武器数据（已解锁）
    private void _ShowWeaponItem()
    {
        if(!IsValid(CurrentItemData))
            return;

        ViewUtil::SetActive(BtnItem, true, true);

        // 设置武器图标
        _SetItemIcon();

        // 设置武器名称
        _SetItemName();

        // 更新选中状态
        _UpdateSelectState();
        
        // 已装备状态已在 SetData 中设置
    }

    // 显示未解锁武器数据
    private void _ShowLockedWeaponItem()
    {
        if(WeaponCfgID <= 0)
            return;

        ViewUtil::SetActive(BtnItem, true, true);

        // 从配置表获取武器信息
        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(WeaponCfgID);
        if(ItemCfg.ID <= 0)
            return;

        // 设置武器图标（从配置表）
        _SetItemIconFromConfig(ImgItemIcon, WeaponCfgID);

        // 设置武器名称（从配置表）
        if(TxtItemName.IsValid_())
        {
            TxtItemName.SetText(ItemCfg.Name);
        }

        // 更新选中状态
        _UpdateSelectState();
        
        // 未解锁状态已通过 SetLockState 设置
    }

    // 设置武器图标
    private void _SetItemIcon()
    {
        _SetItemIcon(ImgItemIcon);
    }   

    // 设置武器名称
    private void _SetItemName()
    {
        if(TxtItemName.IsValid_() && CurrentItemData != nullptr)
        {
            TxtItemName.SetText(CurrentItemData.GetItemName());
        }
    }


    // 更新选中状态
    protected void _UpdateSelectState() override
    {
        if(FrameSelect.IsValid_())
        {
            ViewUtil::SetActive(FrameSelect, bIsSelected);
        }
    }

    // 更新已装备状态
    protected void _UpdateInstalledState() override
    {
        if(FrameInstalled.IsValid_())
        {
            ViewUtil::SetActive(FrameInstalled, bIsInstalled);
        }
    }

    // 更新未解锁状态
    private void _UpdateLockState()
    {
        if(FrameLock.IsValid_())
        {
            ViewUtil::SetActive(FrameLock, bIsLocked);
        }
    }
}
