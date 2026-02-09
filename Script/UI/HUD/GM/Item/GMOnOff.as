class UGMOnOff : UGMItemBase
{
    UPROPERTY(BindWidget)
    UButton onoffbtn;

    UPROPERTY(BindWidget)
    USizeBox tipClip;

    UPROPERTY(BindWidget)
    UCommonTextBlock BtnStr;

    UPROPERTY(BindWidget)
    UImage Image;

    UPROPERTY(BindWidget)
    UImage dian;
    

    UPROPERTY()
    FLinearColor OnColor = FLinearColor(0.064398, 0.552083, 0.006114, 1);
    UPROPERTY()
    FLinearColor OffColor = FLinearColor(0.552083, 0.552083, 0.552083, 1);
    UPROPERTY()
    FLinearColor BeginColor = FLinearColor(0.552083, 0.552083, 0.552083, 1);
    UPROPERTY()
    FLinearColor EndColor = FLinearColor(0.064398, 0.552083, 0.006114, 1);

    UPROPERTY()
    FVector2D OnLocation = FVector2D(30, 0);
    UPROPERTY()
    FVector2D OffLocation = FVector2D(2, 0);
    UPROPERTY()
    FVector2D BeginLocation = FVector2D(2, 0);
    UPROPERTY()
    FVector2D EndLocation = FVector2D(30, 0);

    UPROPERTY()
    FSubTabInfo_Item ItemCfg;

    UPROPERTY()
    bool OnOffValue;
    UPROPERTY()
    bool MoveFlag;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        onoffbtn.OnClicked.AddUFunction(this, FName("SelectItem"));
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        onoffbtn.OnClicked.Unbind(this, FName("SelectItem"));
    }

    void SetData(FSubTabInfo_Item InData) override
    {
        ItemCfg = InData;
        if(!ItemCfg.ToolTip.IsEmpty())
        {
            ViewUtil::SetActive(tipClip,true,true);
            tipClip.SetToolTipText(FText::FromString(ItemCfg.ToolTip));
        }
        else
        {
            ViewUtil::SetActive(tipClip,false);
        }

        BtnStr.SetText(FText::FromString(ItemCfg.NameStr));

        OnOffValue = false;
        if(!ItemCfg.InputFuncName.IsNone())
        {
            CallFuncBy(ItemCfg.InputFuncName, OnOffValue);
            // ViewUtil.PrintString(string.format("%s :%s", gmFuc,tostring(self.onOffValue)))
        }

        ShowButtonState(false);
    }

    UFUNCTION()
    void SelectItem()
    {
        if(!ItemCfg.DoFuncName.IsNone())
        {
            OnOffValue = !OnOffValue;
            CallFuncBy(ItemCfg.DoFuncName, OnOffValue);
            //ViewUtil.PrintString(string.format("%s :%s", gmFuc,tostring(self.onOffValue)))
            ShowButtonState(false);
        }
    }

    UFUNCTION()
    void ShowButtonState(bool InDoAnimation)
    {
        if(InDoAnimation)
        {
            /**TODO: 
             * 
             * if self.onOffValue then
                    self.beginTable = { R = self.offColor.R , G = self.offColor.G ,B = self.offColor.B ,X = self.offloction.X ,Y = self.offloction.Y }
                    self.endTable = { R = self.onColor.R , G = self.onColor.G ,B = self.onColor.B ,X = self.onloction.X ,Y = self.onloction.Y }
                    self.moveTween = tween.new(0.2, self.beginTable, self.endTable, tween.easing.outBack)
                else
                    self.beginTable = { R = self.onColor.R , G = self.onColor.G ,B = self.onColor.B ,X = self.onloction.X ,Y = self.onloction.Y }
                    self.endTable = { R = self.offColor.R , G = self.offColor.G ,B = self.offColor.B ,X = self.offloction.X ,Y = self.offloction.Y }
                    self.moveTween = tween.new(0.2, self.beginTable, self.endTable, tween.easing.outBack)
                end
                self.moveFlag = true
             * 
             */
        }
        else
        {
            if(OnOffValue)
            {
                Image.SetColorAndOpacity(OnColor);
                UCanvasPanelSlot CanvasSlot = WidgetLayout::SlotAsCanvasSlot(dian);
                CanvasSlot.SetPosition(OnLocation);
            }
            else
            {
                Image.SetColorAndOpacity(OffColor);
                UCanvasPanelSlot CanvasSlot = WidgetLayout::SlotAsCanvasSlot(dian);
                CanvasSlot.SetPosition(OffLocation);
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float DeltaTime)
    {
        if(MoveFlag)
        {
            //TODO:
            // if self.moveTween:update(InDeltaTime) then
			//     self.moveFlag = false
		    // end
            Image.SetColorAndOpacity(BeginColor);
            UCanvasPanelSlot CanvasSlot = WidgetLayout::SlotAsCanvasSlot(dian);
            CanvasSlot.SetPosition(BeginLocation);
        }
    }
}