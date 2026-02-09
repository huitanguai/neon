// 武器获得弹窗数据类
class UWeaponAcquirePopupWndData : UWndData
{
    UPROPERTY()
    TArray<int32> WeaponCfgIDList;  // 武器配置ID列表（队列）

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        Log("UWeaponAcquirePopupWndData.OnCreated");
        WeaponCfgIDList.Empty();
    }

    UFUNCTION(BlueprintOverride)
    private void OnBindToWnd(UWndBase NewOwnerWnd)
    {
        Log(f"UWeaponAcquirePopupWndData.OnBindToWnd, Wnd:{NewOwnerWnd.WndLogTag}, WeaponCount:{WeaponCfgIDList.Num()}");
    }

    UFUNCTION(BlueprintOverride)
    private void OnUnBindFromWnd(UWndBase OldOwnerWnd)
    {
        Log(f"UWeaponAcquirePopupWndData.OnUnBindFromWnd, Wnd:{OldOwnerWnd.WndLogTag}");
    }

    UFUNCTION(BlueprintOverride)
    private void OnPreDestroy()
    {
        Log("UWeaponAcquirePopupWndData.OnPreDestroy");
        WeaponCfgIDList.Empty();
    }

    // 添加武器到队列（追加到数组后面）
    void AddWeaponCfgIDs(TArray<int32> NewWeaponCfgIDs)
    {
        for (auto WeaponCfgID : NewWeaponCfgIDs)
        {
            if (WeaponCfgID > 0)
            {
                WeaponCfgIDList.Add(WeaponCfgID);
            }
        }
    }

    // 获取并移除队列中的第一个武器
    int32 PopFirstWeaponCfgID()
    {
        if (WeaponCfgIDList.Num() > 0)
        {
            int32 FirstID = WeaponCfgIDList[0];
            WeaponCfgIDList.RemoveAt(0);
            return FirstID;
        }
        return 0;
    }

    // 获取队列中的第一个武器（不移除）
    int32 PeekFirstWeaponCfgID() const
    {
        if (WeaponCfgIDList.Num() > 0)
        {
            return WeaponCfgIDList[0];
        }
        return 0;
    }

    // 检查队列是否为空
    bool IsEmpty() const
    {
        return WeaponCfgIDList.Num() == 0;
    }
}
