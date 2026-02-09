namespace ViewUtil
{
    UWndBase GetWnd(const FName& GameMainWndName)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        if(WndMgr != nullptr)
        {
            return WndMgr.GetWnd(GameMainWndName);
        }else
        {
            Error(f"ShowWnd error GameMainWndMgr is NULL{GameMainWndName} ");
            return nullptr;
        }
        
    }

    void ShowWnd(const FName& GameMainWndName)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        if(WndMgr != nullptr)
        {
            WndMgr.ShowWndAsync(GameMainWndName);
        }else
        {
            Error(f"ShowWnd error GameMainWndMgr is NULL{GameMainWndName} ");
        }
        
    }

    void ShowWndBack(const FName& GameMainWndName,FOnFinishAsyncCreateAndShowGameMainWnd BackCreate)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        if(WndMgr != nullptr)
        {
            WndMgr.ShowWndAsyncEx(GameMainWndName,BackCreate);
        }else
        {
            Error(f"ShowWndBack error GameMainWndMgr is NULL{GameMainWndName} ");
        }
        
    }

    UWndBase CreateWnd(TSubclassOf<UWndBase> WndBaseClass,UUMGExtUserWidget& ChildWidget)
    {
        auto NeonUIMgr = UNeonUIMgr::Get();
        if(NeonUIMgr != nullptr)
        {
            return NeonUIMgr.CreateWndFromChildUserWidget(WndBaseClass,ChildWidget);
        }else
        {
            Error(f"CreateWnd error NeonUIMgr is NULL");
            return nullptr;
        }
        
    }

    bool IsShowWnd(const FName& GameMainWndName)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        if(WndMgr != nullptr)
        {
            return WndMgr.IsWndCreateAndShow(GameMainWndName);
        }else
        {
            Error(f"IsShowWnd error GameMainWndMgr is NULL{GameMainWndName} ");
            return false;
        }
        
    }

    void HideWnd(const FName& GameMainWndName, bool bDestroyAfterHide=false, bool bSkipFadeoutAni=false)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        if(WndMgr != nullptr)
        {
            WndMgr.HideWnd(GameMainWndName, bDestroyAfterHide, bSkipFadeoutAni);
        }else
        {
            Error(f"HideWnd error GameMainWndMgr is NULL{GameMainWndName} ");
        }
    }

    UFUNCTION()
    bool IsShow(FString ViewName)
    {
        UScriptNeonUIManagerSubsystem UIManagerSubsystem = UScriptNeonUIManagerSubsystem::Get();
        if(UIManagerSubsystem != nullptr)
        {
            UUserWidget Widget = UIManagerSubsystem.GetWidget(FName(ViewName));
            return Widget != nullptr && GetActive(Widget);
        }
        return false;
    }

    UFUNCTION()
    void AddChild(UCanvasPanel Parent,UUserWidget Child)
    {
        if(Parent != nullptr && Child != nullptr)
        {
            Parent.AddChild(Child);
            UCanvasPanelSlot  CanvasSlot = WidgetLayout::SlotAsCanvasSlot(Child);
            if(CanvasSlot != nullptr)
            {
                FAnchors Anchor = CanvasSlot.GetAnchors();
                Anchor.Minimum = FVector2D(0, 0);
                Anchor.Maximum = FVector2D(1, 1);
                CanvasSlot.SetAnchors(Anchor);
                
                FMargin Offset = CanvasSlot.GetOffsets();
                Offset.Left = 0;
                Offset.Right = 0;
                Offset.Top = 0;
                Offset.Bottom = 0;
                CanvasSlot.SetOffsets(Offset);
            }
        }
    }

    UFUNCTION()
    bool GetActive(UWidget Object)
    {
        bool bBackData = false;
        if(Object != nullptr)
        {
            ESlateVisibility Visibility = Object.GetVisibility();
            if(Visibility == ESlateVisibility::Visible || Visibility == ESlateVisibility::HitTestInvisible 
            || Visibility == ESlateVisibility::SelfHitTestInvisible)
            {
                bBackData = true;
            }
        }
        return bBackData;
    }

    UFUNCTION()
    void SetActive(UWidget Object,bool bValue,bool bClickable = false)
    {
        if(Object != nullptr)
        {
            if(bClickable)
            {
                if(bValue)
                {
                    Object.SetVisibility(ESlateVisibility::Visible);
                }else
                {
                    Object.SetVisibility(ESlateVisibility::Hidden);
                }
            }else
            {
                if(bValue)
                {
                    Object.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                }else
                {
                    Object.SetVisibility(ESlateVisibility::Collapsed);
                }
            }
        }
    }

    UFUNCTION()
    FVector2D GetPosition(UWidget Object)
    {
        FVector2D BackData;
        if(Object != nullptr)
        {
            UCanvasPanelSlot CanvasSlot = WidgetLayout::SlotAsCanvasSlot(Object);
            if(CanvasSlot != nullptr)
            {
                BackData = CanvasSlot.GetPosition();
            }
        }
        return BackData;
    }

    UFUNCTION()
    void SetPosition(UWidget Object,FVector2D Position)
    {
        if(Object != nullptr)
        {
            UCanvasPanelSlot CanvasSlot = WidgetLayout::SlotAsCanvasSlot(Object);
            if(CanvasSlot != nullptr)
            {
                CanvasSlot.SetPosition(Position);
            }
        }
    }

    UFUNCTION()
    FText GetCodeText(FString StrName)
    {
        return NeonL10N::GetCodeText(StrName);
    }

    UFUNCTION()
    FVector2D GetSize(UWidget Object)
    {
        FVector2D BackData;
        if(Object != nullptr)
        {
            UCanvasPanelSlot CanvasSlot = WidgetLayout::SlotAsCanvasSlot(Object);
            if(CanvasSlot != nullptr)
            {
                BackData = CanvasSlot.GetSize();
            }
        }
        return BackData;
    }

    UFUNCTION()
    void SetSize(UWidget Object,FVector2D Size)
    {
        if(Object != nullptr)
        {
            UCanvasPanelSlot CanvasSlot = WidgetLayout::SlotAsCanvasSlot(Object);
            if(CanvasSlot != nullptr)
            {
                CanvasSlot.SetSize(Size);
            }
        }
    }

    UFUNCTION()
    FVector2D GetWidgetScale(UWidget Object)
    {
        FVector2D BackData;
        if(Object != nullptr)
        {
            BackData = Object.GetRenderTransform().Scale;
        }
        return BackData;
    }

    UFUNCTION()
    UUserWidget GetWidget(FString ViewName)
    {
        Log(f"ViewUtil::GetWidget:{ViewName}");
        UUserWidget BackData;
        UScriptNeonUIManagerSubsystem UIManagerSubsystem = UScriptNeonUIManagerSubsystem::Get();
        if(UIManagerSubsystem != nullptr)
        {
            BackData = UIManagerSubsystem.GetWidget(FName(ViewName));
        }
        return BackData;
    }

    UFUNCTION()
    FVector2D GetClampedWidgetPosition(const FVector2D& Boundary, const FVector2D& WidgetSize, const FVector2D& MousePos)
    {
        FVector2D ClampedPosition = MousePos;

        // 确保水平方向不超出边界
        if (MousePos.X + WidgetSize.X > Boundary.X)
        {
            ClampedPosition.X = Boundary.X - WidgetSize.X;
        }
        if (MousePos.X < 0.f)
        {
            ClampedPosition.X = 0.f;
        }

        // 确保垂直方向不超出边界
        if (MousePos.Y + WidgetSize.Y > Boundary.Y)
        {
            ClampedPosition.Y = Boundary.Y - WidgetSize.Y;
        }
        if (MousePos.Y < 0.f)
        {
            ClampedPosition.Y = 0.f;
        }

        return ClampedPosition;
    }

    UFUNCTION()
    void FindBoundaryPosition(FVector CurPosition,bool& bOutHasABoundaryPosition ,FVector& OutPosition)
    {
        bOutHasABoundaryPosition = false;
        ABoundaryLine BoundaryActor = Gameplay::GetActorOfClass(ABoundaryLine);
        if(BoundaryActor != nullptr)
        {
            FVector NewtPosition = BoundaryActor.FindLocationClosestToWorldLocation(CurPosition);
            UNavigationSystemV1::ProjectPointToNavigation(NewtPosition,OutPosition,nullptr,nullptr);
            bOutHasABoundaryPosition = true;
        }
    }

    UFUNCTION()
    void ShowCommonHoverTips(FString TipKey)
    {
        FCommonHoverTipData TipData;
        TipData.TxtContent = NeonL10N::GetCodeText(TipKey);
        ClientGameUitls::ShowCommonHoverTips(TipData);
    }

    UFUNCTION()
    void HideCommonHoverTips()
    {
        HideWnd(GameMainWndName::CommonHoverTip);
    }

    // UFUNCTION()
    // void BindBtnClickExt(UNButton Button, UObject Obj, FName FuncName, int32 ExtraParam)
    // {
    //     if(IsValid(Button))
    //     {
    //         Button.BindBtnClickExt(Obj, FuncName, ExtraParam);
    //     }
    //     else
    //     {
    //         Warning(f"ViewUtil::BindBtnClickExt failed, Button is invalid. Button:{Button}");
    //     }
    // }

    void BindBtnClick(UButton Button, UObject Obj, FName FuncName)
    {
        if(IsValid(Button) && IsValid(Obj))
        {
            Button.OnClicked.AddUFunction(Obj, FuncName);
        }
        else
        {
            Warning(f"ViewUtil::BindButtonClick failed, Button or Obj is invalid. Button:{Button}, Obj:{Obj}");
        }
    }

    void UnbindBtnClick(UButton Button, UObject Obj, FName FuncName)
    {
        if(IsValid(Button) && IsValid(Obj))
        {
            Button.OnClicked.Unbind(Obj, FuncName);
        }
        else
        {
            Warning(f"ViewUtil::UnbindButtonClick failed, Button or Obj is invalid. Button:{Button}, Obj:{Obj}");
        }
    }

    void BindBtnClick(UCommonBackBtn Button, UObject Obj, FName FuncName)
    {
        if(IsValid(Button) && IsValid(Obj))
        {
            Button.Button.OnClicked.AddUFunction(Obj, FuncName);
            Button.SetIsEnabled(true);
        }
        else
        {
            Warning(f"ViewUtil::BindButtonClick failed, Button or Obj is invalid. Button:{Button}, Obj:{Obj}");
        }
    }

    void UnbindBtnClick(UCommonBackBtn Button, UObject Obj, FName FuncName)
    {
        if(IsValid(Button) && IsValid(Obj))
        {
            Button.Button.OnClicked.Unbind(Obj, FuncName);
        }
        else
        {
            Warning(f"ViewUtil::UnbindButtonClick failed, Button or Obj is invalid. Button:{Button}, Obj:{Obj}");
        }
    }

    /**
     * void XXX(EHoveredState State)
     */
    UFUNCTION()
    void BindBtnHoverStateExt(UNButton Button, UObject Obj, FName FuncName)
    {
        if(IsValid(Button) && IsValid(Obj))
        {
            Button.OnHoverExt.AddUFunction(Obj, FuncName);
        }
        else
        {
            Warning(f"ViewUtil::BindBtnHoverStateExt failed, Button or Obj is invalid. Button:{Button}, Obj:{Obj}");
        }
    }

    UFUNCTION()
    void BindBtnHovered(UButton Button, UObject Obj, FName FuncName)
    {
        if(IsValid(Button) && IsValid(Obj))
        {
            Button.OnHovered.AddUFunction(Obj, FuncName);
        }
        else
        {
            Warning(f"ViewUtil::BindBtnOnHovered failed, Button or Obj is invalid. Button:{Button}, Obj:{Obj}");
        }
    }

    UFUNCTION()
    void UnbindBtnHovered(UButton Button, UObject Obj, FName FuncName)
    {
        if(IsValid(Button) && IsValid(Obj))
        {
            Button.OnHovered.Unbind(Obj, FuncName);
        }
        else
        {
            Warning(f"ViewUtil::UnbindBtnOnHovered failed, Button or Obj is invalid. Button:{Button}, Obj:{Obj}");
        }
    }

    UFUNCTION()
    void BindBtnUnhovered(UButton Button, UObject Obj, FName FuncName)
    {
        if(IsValid(Button) && IsValid(Obj))
        {
            Button.OnUnhovered.AddUFunction(Obj, FuncName);
        }
        else
        {
            Warning(f"ViewUtil::BindBtnOnUnhovered failed, Button or Obj is invalid. Button:{Button}, Obj:{Obj}");
        }
    }

    UFUNCTION()
    void UnbindBtnUnhovered(UButton Button, UObject Obj, FName FuncName)
    {
        if(IsValid(Button) && IsValid(Obj))
        {
            Button.OnUnhovered.Unbind(Obj, FuncName);
        }
        else
        {
            Warning(f"ViewUtil::UnbindBtnOnUnhovered failed, Button or Obj is invalid. Button:{Button}, Obj:{Obj}");
        }
    }

    UFUNCTION()
    void BindCheckStateChange(UCheckBox CheckBox, UObject Obj, FName FuncName)
    {
        if(IsValid(CheckBox) && IsValid(Obj))
        {
            CheckBox.OnCheckStateChanged.AddUFunction(Obj, FuncName);
        }
        else
        {
            Warning(f"ViewUtil::BindCheckStateChange failed, CheckBox or Obj is invalid. CheckBox:{CheckBox}, Obj:{Obj}");
        }
    }

    UFUNCTION()
    void UnbindCheckStateChange(UCheckBox CheckBox, UObject Obj, FName FuncName)
    {
        if(IsValid(CheckBox) && IsValid(Obj))
        {
            CheckBox.OnCheckStateChanged.Unbind(Obj, FuncName);
        }
        else
        {
            Warning(f"ViewUtil::BindCheckStateChange failed, CheckBox or Obj is invalid. CheckBox:{CheckBox}, Obj:{Obj}");
        }
    }
    
    void BindLoopScrollBox(ULoopScrollBox ScrollBox, UObject Obj, FName FuncName)
    {
        if(IsValid(ScrollBox) && IsValid(Obj))
        {
            if(ScrollBox.bDelayRefresh)
            {
                ScrollBox.OnRefreshItemByStep.AddUFunction(Obj, FuncName);
            }
            else
            {
                ScrollBox.OnRefreshItem.AddUFunction(Obj, FuncName);
            }
        }
        else
        {
            Warning(f"ViewUtil::BindULoopAutoSizeScrollBox failed, ScrollBox or Obj is invalid. ScrollBox:{ScrollBox}, Obj:{Obj}");
        }
    }

    void UnbindLoopScrollBox(ULoopScrollBox ScrollBox, UObject Obj, FName FuncName)
    {
        if(IsValid(ScrollBox) && IsValid(Obj))
        {
            if(ScrollBox.bDelayRefresh)
            {
                ScrollBox.OnRefreshItemByStep.Unbind(Obj, FuncName);
            }
            else
            {
                ScrollBox.OnRefreshItem.Unbind(Obj, FuncName);
            }
        }
        else
        {
            Warning(f"ViewUtil::UnbindULoopAutoSizeScrollBox failed, ScrollBox or Obj is invalid. ScrollBox:{ScrollBox}, Obj:{Obj}");
        }
    }

    void BindLoopScrollBox(ULoopScrollGrid ScrollBox, UObject Obj, FName FuncName)
    {
        if(IsValid(ScrollBox) && IsValid(Obj))
        {
            if(ScrollBox.bDelayRefresh)
            {
                ScrollBox.OnRefreshItemByStep.AddUFunction(Obj, FuncName);
            }
            else
            {
                ScrollBox.OnRefreshItem.AddUFunction(Obj, FuncName);
            }
        }
        else
        {
            Warning(f"ViewUtil::BindULoopAutoSizeScrollBox failed, ScrollBox or Obj is invalid. ScrollBox:{ScrollBox}, Obj:{Obj}");
        }
    }

    void UnbindLoopScrollBox(ULoopScrollGrid ScrollBox, UObject Obj, FName FuncName)
    {
        if(IsValid(ScrollBox) && IsValid(Obj))
        {
            if(ScrollBox.bDelayRefresh)
            {
                ScrollBox.OnRefreshItemByStep.Unbind(Obj, FuncName);
            }
            else
            {
                ScrollBox.OnRefreshItem.Unbind(Obj, FuncName);
            }
        }
        else
        {
            Warning(f"ViewUtil::UnbindULoopAutoSizeScrollBox failed, ScrollBox or Obj is invalid. ScrollBox:{ScrollBox}, Obj:{Obj}");
        }
    }

    UFUNCTION()
    void ShowCommonPopupItemList(FShowCommonPopupItemListData InShowData)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        auto CommonTipWnd = Cast<UCommonItemListPopup>(WndMgr.GetWnd(GameMainWndName::CommonPopupItemList));
        // 把数据暂存到数据对象上
        auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::CommonPopupItemList);
        auto WndData = Cast<UCommonPopupItemListData>(CreatedWndData);
        WndData.SetShowData(InShowData);
        if(CommonTipWnd != nullptr)
        {
            CommonTipWnd.Show();
        }
        else
        {
            WndMgr.ShowWndAsync(GameMainWndName::CommonPopupItemList);
        }
    }

    UFUNCTION()
    UWndData GetOrCreateWndData(FName WndName)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        auto CreatedWndData = WndMgr.GetOrCreateWndData(WndName);
        return CreatedWndData;
    }

    UFUNCTION()
    UWndBase GetWndBaseByWndName(FName WndName)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        return WndMgr.GetWnd(WndName);
    }

    void ShowHudTipWnd(const FName& GameMainWndName, FHudUIConfig& TargetUIConfig = FHudUIConfig())
    {
        auto HudTipMgr = UNeonClientSysMgr::Get().HudTipMgr;
        if(HudTipMgr !=nullptr)
        {
            HudTipMgr.ShowHudTip(GameMainWndName, TargetUIConfig);
        }
    }

    void HideHudTipWnd(const FName& GameMainWndName)
    {
        auto HudTipMgr = UNeonClientSysMgr::Get().HudTipMgr;
        if(HudTipMgr !=nullptr)
        {
            HudTipMgr.HideHudTip(GameMainWndName);
        }
    }

    //后面拓展参数
    void ShowSkillTips(FText InTxtStr=FText(), TSoftObjectPtr<UTexture2D> InTexIcon=nullptr, FName InUIResID=NAME_None)
    {
        USkillTipsWndData TipData = Cast<USkillTipsWndData>(GetOrCreateWndData(GameMainWndName::SkillTips));
        TipData.TxtStr = InTxtStr;
        TipData.TexIcon = InTexIcon;
        TipData.UIResID = InUIResID;
        
        FHudUIConfig TargetUIConfig;
        ShowHudTipWnd(GameMainWndName::SkillTips, TargetUIConfig);
    }
}