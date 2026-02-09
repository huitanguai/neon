// 武器获得弹窗
class UWeaponAcquirePopup : UWndBase
{
    // UI组件
    private UImage ImgIcon;                    // 武器图标
    private UCommonTextBlock TxtName;          // 武器名称
    private UButton BtnClose;                  // 关闭界面按钮
    private UWidgetAnimation AnimStart;        // 开始动画

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        // 绑定UI组件
        ImgIcon = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgIcon"));
        TxtName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtName"));
        BtnClose = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnClose"));
        AnimStart = UMGWidget.GetAnimationByName(n"AnimStart");
        
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        // 绑定关闭按钮事件
        if (IsValid(BtnClose))
        {
            BtnClose.OnClicked.AddUFunction(this, n"OnBtnCloseClick");
        }

        // 从队列中获取并显示第一个武器
        RefreshWeaponDisplay();

        // 播放开始动画并绑定完成事件
        if (IsValid(AnimStart))
        {
            // 解绑之前的动画完成事件（如果有）
            UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
            
            // 绑定动画完成事件
            FWidgetAnimationDynamicEvent AnimFinishedDelegate;
            AnimFinishedDelegate.BindUFunction(this, FName("OnAnimStartFinished"));
            UMGWidget.BindToAnimationFinished(AnimStart, AnimFinishedDelegate);
            
            // 播放动画
            UMGWidget.PlayAnimation(AnimStart);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        // 解绑关闭按钮事件
        if (IsValid(BtnClose))
        {
            BtnClose.OnClicked.Unbind(this, n"OnBtnCloseClick");
        }

        // 解绑动画完成事件
        if (IsValid(AnimStart))
        {
            UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
            UMGWidget.StopAnimation(AnimStart);
        }
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if (InputTag == GameplayTags::UI_Action_Escape)
        {
            // ESC 键等同于点击关闭按钮，显示下一个武器或关闭弹窗
            OnBtnCloseClick();
        }
    }

    // 设置武器数据
    void SetWeaponData(int32 WeaponCfgID)
    {
        if (WeaponCfgID <= 0)
        {
            Warning(f"UWeaponAcquirePopup::SetWeaponData invalid WeaponCfgID: {WeaponCfgID}");
            return;
        }

        // 获取武器数据子系统
        auto WeaponDataSys = UNeonClientSysMgr::Get().NeonWeaponDataSys;
        if (!IsValid(WeaponDataSys))
        {
            Warning("UWeaponAcquirePopup::SetWeaponData WeaponDataSys is null");
            return;
        }

        // 获取武器数据
        TArray<FWeaponData> AllWeaponDataList = WeaponDataSys.GetAllWeaponDataList();
        FWeaponData WeaponData;
        bool bFound = false;
        
        for (auto Data : AllWeaponDataList)
        {
            if (Data.WeaponCfgID == WeaponCfgID)
            {
                WeaponData = Data;
                bFound = true;
                break;
            }
        }

        if (!bFound)
        {
            Warning(f"UWeaponAcquirePopup::SetWeaponData weapon not found, WeaponCfgID: {WeaponCfgID}");
            return;
        }

        // 更新武器图标
        if (IsValid(ImgIcon))
        {
            if (IsValid(WeaponData.ItemData))
            {
                // 已拥有：从ItemData获取图标
                FName UIResID = WeaponData.ItemData.GetItemSmallIcon();
                WidgetFunc::SetImageBrushByUIResID(ImgIcon, UIResID, true);
            }
            else if (WeaponData.WeaponCfgID > 0)
            {
                // 未拥有：从配置表获取图标
                FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(WeaponData.WeaponCfgID);
                if (ItemCfg.ID > 0)
                {
                    WidgetFunc::SetImageBrushByUIResID(ImgIcon, ItemCfg.SmallIcon, true);
                }
            }
        }

        // 更新武器名称
        if (IsValid(TxtName))
        {
            if (IsValid(WeaponData.ItemData))
            {
                TxtName.SetText(WeaponData.ItemData.GetItemName());
            }
            else if (WeaponData.WeaponCfgID > 0)
            {
                FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(WeaponData.WeaponCfgID);
                if (ItemCfg.ID > 0)
                {
                    TxtName.SetText(ItemCfg.Name);
                }
            }
        }
    }

    // 刷新武器显示（从队列中获取下一个武器）
    void RefreshWeaponDisplay()
    {
        auto ThisWndData = Cast<UWeaponAcquirePopupWndData>(WndData);
        if (ThisWndData == nullptr)
        {
            Warning("UWeaponAcquirePopup::RefreshWeaponDisplay WndData is null");
            Hide();
            return;
        }

        // 从队列中获取第一个武器
        int32 WeaponCfgID = ThisWndData.PeekFirstWeaponCfgID();
        if (WeaponCfgID > 0)
        {
            SetWeaponData(WeaponCfgID);
        }
        else
        {
            // 队列为空，关闭弹窗
            Log("UWeaponAcquirePopup::RefreshWeaponDisplay queue is empty, closing popup");
            Hide();
        }
    }

    // 动画播放完成事件（自动显示下一个武器或关闭弹窗）
    UFUNCTION()
    void OnAnimStartFinished()
    {
        // 解绑动画完成事件
        if (IsValid(AnimStart))
        {
            UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
        }

        // 执行和关闭按钮相同的逻辑
        ProcessNextWeaponOrClose();
    }

    // 处理下一个武器或关闭弹窗（公共方法，供按钮和动画完成事件调用）
    private void ProcessNextWeaponOrClose()
    {
        auto ThisWndData = Cast<UWeaponAcquirePopupWndData>(WndData);
        if (ThisWndData == nullptr)
        {
            Hide();
            return;
        }

        // 移除当前显示的武器
        int32 CurrentWeaponCfgID = ThisWndData.PopFirstWeaponCfgID();
        
        // 检查队列中是否还有武器
        if (!ThisWndData.IsEmpty())
        {
            // 还有武器，显示下一个
            Log(f"UWeaponAcquirePopup::ProcessNextWeaponOrClose showing next weapon, remaining: {ThisWndData.WeaponCfgIDList.Num()}");
            RefreshWeaponDisplay();
            
            // 重新播放动画
            if (IsValid(AnimStart))
            {
                FWidgetAnimationDynamicEvent AnimFinishedDelegate;
                AnimFinishedDelegate.BindUFunction(this, FName("OnAnimStartFinished"));
                UMGWidget.BindToAnimationFinished(AnimStart, AnimFinishedDelegate);
                UMGWidget.PlayAnimation(AnimStart);
            }
        }
        else
        {
            // 队列为空，关闭弹窗
            Log("UWeaponAcquirePopup::ProcessNextWeaponOrClose queue is empty, closing popup");
            Hide();
        }
    }

    // 关闭按钮点击事件（显示下一个武器或关闭弹窗）
    UFUNCTION()
    void OnBtnCloseClick()
    {
        // 停止动画（如果正在播放）
        if (IsValid(AnimStart))
        {
            UMGWidget.StopAnimation(AnimStart);
            UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
        }

        // 执行下一个武器或关闭逻辑
        ProcessNextWeaponOrClose();
    }
}
