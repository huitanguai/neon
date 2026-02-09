enum EHudTipType
{
    None,
    StatusBar           UMETA(DisplayName = "状态栏"),//屏幕位置：上  最大容量：1
    NormalTipBarUp        UMETA(DisplayName = "普通提示上"),//屏幕位置：上  最大容量：2
    NormalTipBarDown        UMETA(DisplayName = "普通提示下"),//屏幕位置：上  最大容量：2
    TaskBanner          UMETA(DisplayName = "任务Banner"),//屏幕位置：下  最大容量：1
    HighTipBar          UMETA(DisplayName = "高级提示"),//屏幕位置：？  最大容量：1

    Max = 99,
}

USTRUCT()
struct FNeonHudTipLocation
{
    UPROPERTY()
    EHudTipType TipType;

    UPROPERTY()
    FVector2D Pos = FVector2D::ZeroVector;

    UPROPERTY(DisplayName = "备注")
    FString Desc;
}

//窗口列表
struct FNeonGameMainHudTipData
{
    TArray<FName> WndNames;
}

event void FCallHudFuncDelegate();

//窗口配置
struct FHudUIConfig
{
    UPROPERTY()
	UObject ListenerObject = nullptr;
    UPROPERTY()
    UWndData WndData = nullptr;
    UPROPERTY()
    FName Id = NAME_None;
    UPROPERTY()
    int Priority = 0;
    UPROPERTY()
    FName ShowFuncName = NAME_None;
    UPROPERTY()
    FName HideFuncName = NAME_None;
    UPROPERTY()
    FCallHudFuncDelegate CallShowFunc;//显示
    UPROPERTY()
    FCallHudFuncDelegate CallHideFunc;//隐藏
}

class UNeonGameMainHudTipMgr : UScriptSystemBase
{
    //注册提示类型
    private TMap<EHudTipType, FNeonGameMainHudTipData> _HudType2WndNameList;
    private TMap<FName, EHudTipType> _WndName2HudTipType;

    //中断UI栈结构
    private TMap<EHudTipType, FNeonGameMainHudTipData> InterruptUIStack;

    //UI配置注册表
    private TMap<FName, FHudUIConfig> UIRegistry;

    //唯一标识
    private TMap<int32, FName> _InstanceId2WndName;//WndName 唯一Id
    private int32 InstanceId = 100;

    //当前显示UI
    private TMap<EHudTipType, FName> CurActiveWndNameMap;

    UFUNCTION(BlueprintOverride)
    private void OnPostInit()
    {
        //走配置表 DT_HudTipLocation 设置提示类型和位置
        //1.状态栏(顶部位置)
        //2.普通提示(中间位置)-提示类型分上下两块
        //3.任务Banner(底部位置)
        //4.高级提示(位置不详，层级需要高于前面类型)
        TArray<FName> WndNames = DTConfigUtil::GetAllRowNames(n"HudTipLocation");
        for(auto KeyName : WndNames)
        {
            FNeonHudTipLocation LocationConfig = DTConfigUtil::GetHudTipLocationConfig(KeyName);
            if(_HudType2WndNameList.Contains(LocationConfig.TipType))
            {
                _HudType2WndNameList[LocationConfig.TipType].WndNames.Add(KeyName);
            }
            else
            {
                FNeonGameMainHudTipData TipBarData;
                TipBarData.WndNames.Add(KeyName);
                _HudType2WndNameList.Add(LocationConfig.TipType, TipBarData);
            }
        }

        //窗口名-提示类型映射
        for(auto KV : _HudType2WndNameList)
        {
            for(auto WndName : KV.GetValue().WndNames)
            {
                _WndName2HudTipType.Add(WndName, KV.GetKey());
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    private void OnPreDestroy()
    {
        _HudType2WndNameList.Empty();
        _WndName2HudTipType.Empty();
    }

    UFUNCTION(BlueprintOverride)
    private void OnTick(float DeltaTimeSec)
    {
        
    }

    //注册UI配置
    void RegisterUI(FName WndName, FHudUIConfig& InUIConfig)
    {
        InUIConfig.Id = WndName;
        UIRegistry.Add(WndName, InUIConfig);
    }

    //显示
    void ShowHudTip(FName WndName, FHudUIConfig& TargetUIConfig)
    {
        //检查UI是否已注册
        if(!_WndName2HudTipType.Contains(WndName))
        {
            ViewUtil::ShowWnd(WndName);
            Error(f"UNeonGameMainHudTipMgr OnPostInit WndName:{WndName} Should be Added! UI未注册");
            return;
        }

        //TODO
        RegisterUI(WndName, TargetUIConfig);
        
        EHudTipType TargetTipType = _WndName2HudTipType[WndName];
        
        // ===== 步骤1：中断当前激活的UI（如果有）=====
        if(CurActiveWndNameMap.Contains(TargetTipType) && !CurActiveWndNameMap[TargetTipType].IsNone() && CurActiveWndNameMap[TargetTipType] != WndName)
        {
            FName CurActiveWndName = CurActiveWndNameMap[TargetTipType];
            FHudUIConfig CurUIConfig = UIRegistry[CurActiveWndName];

            if(TargetUIConfig.Priority < CurUIConfig.Priority)
            {
                Log(f"UI:{WndName} 优先级低于当前UI:{CurUIConfig.Id}，触发失败");
                return;
            }

            if(!CurUIConfig.HideFuncName.IsNone() && CurUIConfig.ListenerObject !=nullptr)
            {
                _CallHideFuncBy(CurUIConfig);
            }
            else
            {
                ViewUtil::HideWnd(CurActiveWndNameMap[TargetTipType]);
            }
            Log(f"UI:{CurUIConfig.Id}被中断，已隐藏");

            // 将当前UI压入中断栈
            InStack(TargetTipType, CurActiveWndNameMap[TargetTipType]);
        }

        //引用计数
        InstanceId ++;

        // ===== 步骤2：显示目标UI =====
        if(!TargetUIConfig.ShowFuncName.IsNone() && TargetUIConfig.ListenerObject !=nullptr)
        {
            _CallShowFuncBy(TargetUIConfig);
        }
        else
        {
            ViewUtil::ShowWnd(WndName);
        }
        CurActiveWndNameMap.Add(TargetTipType,WndName);
        Log(f"UI:{WndName}已显示");
    }

    void HideHudTip(FName WndName)
    {
        //检查UI是否已注册
        if(!_WndName2HudTipType.Contains(WndName))
        {
            ViewUtil::HideWnd(WndName, false, true);
            Error(f"UNeonGameMainHudTipMgr OnPostInit WndName:{WndName} Should be Added! UI未注册");
            return;
        }
        
        if(!UIRegistry.Contains(WndName))
        {
            if(ViewUtil::IsShowWnd(WndName))
            {
                ViewUtil::HideWnd(WndName, false, true);
                Error(f"UNeonGameMainHudTipMgr OnPostInit WndName:{WndName} Should be Added! UI未注册 In UIRegistry");
            }
            
            return;
        }
        
        FHudUIConfig UIConfig = UIRegistry[WndName];
        EHudTipType TargetTipType = _WndName2HudTipType[WndName];
        // 将当前UI弹出中断栈，如果有
        OutStack(TargetTipType, WndName);
        if(!UIConfig.HideFuncName.IsNone() && UIConfig.ListenerObject !=nullptr)
        {
            _CallHideFuncBy(UIConfig);
        }
        else
        {
            ViewUtil::HideWnd(WndName);
        }

        // 重置当前激活UI
        if(CurActiveWndNameMap.Contains(TargetTipType) && CurActiveWndNameMap[TargetTipType] == WndName)
        {
            CurActiveWndNameMap[TargetTipType] = NAME_None;
        }

        // ===== 步骤3：尝试恢复上一个被中断的UI =====
        RecoverLastInterruptedUI(TargetTipType);
    }

    void RecoverLastInterruptedUI(EHudTipType TipType)
    {
        if(!InterruptUIStack.Contains(TipType))
        {
            return;
        }

        if(InterruptUIStack[TipType].WndNames.IsEmpty())
        {
            return;
        }

        int32 StackSize = InterruptUIStack[TipType].WndNames.Num();
        FName LastWndName = InterruptUIStack[TipType].WndNames[StackSize - 1];
        // 将上一个UI弹出中断栈
        OutStack(TipType, LastWndName);
        FHudUIConfig LastUIConfig = UIRegistry[LastWndName];

        // 满足条件则恢复显示
        if(CurActiveWndNameMap.Contains(TipType))
        {
            CurActiveWndNameMap[TipType] = LastWndName;
        }
        else
        {
            CurActiveWndNameMap.Add(TipType, LastWndName);
        }

        if(!LastUIConfig.ShowFuncName.IsNone() && LastUIConfig.ListenerObject !=nullptr)
        {
            _CallShowFuncBy(LastUIConfig);
        }
        else
        {
            ViewUtil::ShowWnd(LastWndName);
        }
    }

    //入栈
    void InStack(EHudTipType InType, FName WndName)
    {
        if(InterruptUIStack.Contains(InType))
        {
            InterruptUIStack[InType].WndNames.Add(WndName);
        }
        else
        {
            FNeonGameMainHudTipData TipData;
            TipData.WndNames.Add(WndName);
            InterruptUIStack.Add(InType, TipData);
        }
    }

    //出栈
    void OutStack(EHudTipType InType, FName WndName)
    {
        if(!InterruptUIStack.Contains(InType))
        {
            return;
        }

        if(InterruptUIStack[InType].WndNames.IsEmpty())
        {
            return;
        }
        
        int32 Size = InterruptUIStack[InType].WndNames.Num();
        for(int32 i=0; i < Size; i++)
        {
            if(WndName == InterruptUIStack[InType].WndNames[i])
            {

                InterruptUIStack[InType].WndNames.RemoveAt(i);
                break;
            }
        }
    }

    private void _CallShowFuncBy(FHudUIConfig& Config)
    {
        if(Config.ShowFuncName.IsNone() || Config.ListenerObject == nullptr)
        {
            Error(f"UI:{Config.Id} _CallShowFuncBy ShowFuncName Is None or ListenerObject Is Null");
            return;
        }
        Config.CallShowFunc.AddUFunction(Config.ListenerObject, Config.ShowFuncName);
        Config.CallShowFunc.Broadcast();
        Config.CallShowFunc.Clear();
    }

    private void _CallHideFuncBy(FHudUIConfig& Config)
    {
        if(Config.HideFuncName.IsNone() || Config.ListenerObject == nullptr)
        {
            Error(f"UI:{Config.Id} _CallHideFuncBy HideFuncName Is None or ListenerObject Is Null");
            return;
        }
        Config.CallHideFunc.AddUFunction(Config.ListenerObject, Config.HideFuncName); 
        Config.CallHideFunc.Broadcast();
        Config.CallHideFunc.Clear();
    }


}