// 武器网格列表项
event void FOnWeaponGridItemSelectEvent(int32 GridIndex);

class UWeaponGridItem : UWeaponItemBase
{
    UPROPERTY(BindWidget)
    private UCanvasPanel FrameSelected; // 选中状态框

    UPROPERTY(BindWidget)
    private UImage ImgIcon; // 武器图标

    UPROPERTY(BindWidget)
    private UProgressBar BarDurability; // 耐久度

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameInstalled; // 已装备状态框

    // 事件声明
    FOnWeaponGridItemSelectEvent OnItemSelectEvent;

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        _InitBaseData();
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
        // Log(f"WeaponGridItem OnBtnItemClick Index:{ItemIndex}");
        OnItemSelectEvent.Broadcast(ItemIndex);
    }

    // 设置数据
    void SetData(FWeaponData WeaponData) override
    {
        // 调用基类方法设置基础数据
        CurrentWeaponData = WeaponData;
        CurrentItemData = WeaponData.ItemData;
        WeaponCfgID = WeaponData.ItemData.GetItemCfgId();
        SetInstalledState(WeaponData.ItemData.GetIsEquipped());
        
        // 如果 ItemData 为 null，表示未解锁
        bool bLocked = !IsValid(WeaponData.ItemData);
        
        if(bLocked)
        {
            // 未解锁状态：使用配置ID显示武器信息
            _ShowLockedWeaponItem();
        }
        else
        {
            // 已解锁状态：显示武器数据
            _ShowWeaponItem();
        }
    }

    // 显示武器数据（已解锁）
    private void _ShowWeaponItem()
    {
        if(!IsValid(CurrentItemData))
            return;

        ViewUtil::SetActive(BtnItem, true, true);

        // 设置武器图标
        _SetItemIcon();

        // 设置耐久度
        _SetDurability();

        // 更新选中状态
        _UpdateSelectState();
        
        // 更新已装备状态（从FWeaponData中获取）
        SetInstalledState(CurrentWeaponData.ItemData.GetIsEquipped());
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
        _SetItemIconFromConfig(ImgIcon, WeaponCfgID);

        // 未解锁时隐藏耐久度
        if(BarDurability.IsValid_())
        {
            ViewUtil::SetActive(BarDurability, false);
        }

        // 更新选中状态
        _UpdateSelectState();
    }

    // 设置武器图标
    private void _SetItemIcon()
    {
        _SetItemIcon(ImgIcon);
    }

    // 设置耐久度
    private void _SetDurability()
    {
        if(BarDurability.IsValid_())
        {
            // 使用 FWeaponData 中的耐久度信息
            if(CurrentWeaponData.MaxDurability > 0)
            {
                float Percent = float(CurrentWeaponData.ItemData.CurDurability) / float(CurrentWeaponData.MaxDurability);
                BarDurability.SetPercent(Percent);
                ViewUtil::SetActive(BarDurability, true);
            }
            else
            {
                ViewUtil::SetActive(BarDurability, false);
            }
        }
    }

    // 更新选中状态
    protected void _UpdateSelectState() override
    {
        if(FrameSelected.IsValid_())
        {
            ViewUtil::SetActive(FrameSelected, bIsSelected);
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
}
