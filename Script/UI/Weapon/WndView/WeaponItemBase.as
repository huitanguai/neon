// 武器列表项基类
// 提供公共的状态管理、索引管理、事件处理等基础功能

class UWeaponItemBase : UUserWidget
{
    UPROPERTY(BindWidget)
    protected UButton BtnItem;

    // 缓存数据
    protected UItem CurrentItemData = nullptr;
    protected int32 WeaponCfgID = 0; // 武器配置ID（用于未解锁时显示）
    protected FWeaponData CurrentWeaponData; // 当前武器数据
    protected int32 ItemIndex = -1;
    protected bool bIsSelected = false;
    protected bool bIsInstalled = false;

    // 初始化基类数据（子类在Construct中调用）
    protected void _InitBaseData()
    {
        if(BtnItem.IsValid_())
        {
            BtnItem.OnClicked.AddUFunction(this, n"_OnBtnItemClick");
        }

        bIsSelected = false;
        bIsInstalled = false;
        _UpdateSelectState();
        _UpdateInstalledState();
    }

    // 清理基类数据（子类在Destruct中调用）
    protected void _CleanupBaseData()
    {
        if(BtnItem.IsValid_())
        {
            BtnItem.OnClicked.Unbind(this, n"_OnBtnItemClick");
        }
    }

    // 按钮点击处理（子类需要重写以广播特定事件）
    UFUNCTION()
    protected void _OnBtnItemClick()
    {
        // 子类实现具体的事件广播
    }

    // 设置数据（基础逻辑，子类可重写扩展）
    void SetData(FWeaponData WeaponData)
    {
        CurrentWeaponData = WeaponData;
        CurrentItemData = WeaponData.ItemData;
        WeaponCfgID = WeaponData.WeaponCfgID;
        
        // 设置装备状态（从FWeaponData中获取）
        if(CurrentItemData.IsValid_())
        {
            SetInstalledState(CurrentItemData.GetIsEquipped());
        }
        else
        {
            SetInstalledState(false);
        }
    }

    // 设置选中状态
    void SetSelectState(bool bSelected)
    {
        if(bIsSelected != bSelected)
        {
            bIsSelected = bSelected;
            _UpdateSelectState();
        }
    }

    // 获取当前武器数据
    UItem GetCurrentItemData() const
    {
        return CurrentItemData;
    }

    // 获取索引
    int32 GetItemIndex() const
    {
        return ItemIndex;
    }

    // 设置索引
    void SetItemIndex(int32 InIndex)
    {
        ItemIndex = InIndex;
    }

    // 是否选中
    bool IsSelected() const
    {
        return bIsSelected;
    }

    // 设置已装备状态
    void SetInstalledState(bool bInstalled)
    {
        if(bIsInstalled != bInstalled)
        {
            bIsInstalled = bInstalled;
            _UpdateInstalledState();
        }
    }

    // 是否已装备
    bool IsInstalled() const
    {
        return bIsInstalled;
    }

    // 获取武器配置ID
    int32 GetWeaponCfgID() const
    {
        return WeaponCfgID;
    }

    // 获取当前武器数据
    FWeaponData GetCurrentWeaponData() const
    {
        return CurrentWeaponData;
    }

    // 更新选中状态（子类需要实现以更新对应的UI组件）
    protected void _UpdateSelectState()
    {
        // 子类实现
    }

    // 更新已装备状态（子类需要实现以更新对应的UI组件）
    protected void _UpdateInstalledState()
    {
        // 子类实现
    }

    // 设置武器图标（公共方法，子类可调用）
    protected void _SetItemIcon(UImage InImageIcon)
    {
        if(CurrentItemData != nullptr && InImageIcon.IsValid_())
        {
            FName UIResID = CurrentItemData.GetItemSmallIcon();
            WidgetFunc::SetImageBrushByUIResID(InImageIcon, UIResID, true);
        }
    }

    // 从配置表设置武器图标（公共方法，子类可调用）
    protected void _SetItemIconFromConfig(UImage InImageIcon, int32 InWeaponCfgID)
    {
        if(InWeaponCfgID <= 0 || !InImageIcon.IsValid_())
            return;

        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(InWeaponCfgID);
        if(ItemCfg.ID > 0)
        {
            WidgetFunc::SetImageBrushByUIResID(InImageIcon, ItemCfg.SmallIcon, true);
        }
    }
}
