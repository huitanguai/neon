struct FCommonHoverTipData
{   
    FName UIResID = FName();//图片名
    FText TxtContent = FText();//文本内容，后期支持富文本
    bool bIsRichText = false;
}

class UCommonHoverTips : UWndBase
{
    private UImage ImgIcon;
    private UCommonTextBlock TxtTips;
    private const FName _TickTag_UpdateWidgetPos = n"UpdateByMousePos";

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        ImgIcon = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgIcon"));
        TxtTips = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTips"));

        SetDefaultShowVisibility(ESlateVisibility::HitTestInvisible); // 此界面不可交互
        SetCanAutoActivateWidgetOnWndShow(false); // 此界面不需要交互。
    }


    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Log("UCommonHoverTips OnShow");

        auto ThisWndData = Cast<UHoverTipWndData>(WndData);
        if(ThisWndData != nullptr)
        {
            SetData(ThisWndData.HoverTipData);
        }

        auto TickMgr = GetOrCreateTickContainer();
        TickMgr.UnRegisterTick(_TickTag_UpdateWidgetPos);
        TickMgr.RegisterTick(_TickTag_UpdateWidgetPos, 0, FOnCommonTickFired(this, n"_UpdateWidgetPosByMouse"));

        //立即更新一次位置
        _UpdateWidgetPosByMouse(0);
      
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Log("UCommonHoverTips OnHide");

        GetOrCreateTickContainer().UnRegisterTick(_TickTag_UpdateWidgetPos);

    }

    UFUNCTION()
    private void _UpdateWidgetPosByMouse(float32 DeltaSec)
    {
        FVector2D MousePos = WidgetLayout::GetMousePositionOnViewport();
        // Log(f"OnParentWidgetMouseMove: CurPosition:{MousePos}");
        ViewUtil::SetPosition(UMGWidget, FVector2D(MousePos.X + 5, MousePos.Y - 70));
    }

    void SetData(FCommonHoverTipData TipData)
    {
        //图标
        if(ImgIcon !=nullptr && !TipData.UIResID.IsNone())
        {
            ViewUtil::SetActive(ImgIcon, true);
            WidgetFunc::SetImageBrushByUIResID(ImgIcon, TipData.UIResID);
        }
        else
        {
            ViewUtil::SetActive(ImgIcon, false);
        }

        //文本
        
        if(TxtTips != nullptr && !TipData.TxtContent.IsEmpty())
        {
            TxtTips.SetText(TipData.TxtContent);
        }

        //TODO富文本
    }
}