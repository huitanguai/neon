struct FMarkWheelItemData
{
    FString Msg;
    FString UIResID;
    FMarkWheelItemData(FString InMsg, FString InUIResID)
    {
        Msg = InMsg;
        UIResID = InUIResID;
    }
}

class UMarkWheelItem : UUserWidget
{   
    UPROPERTY(BindWidget)
    UCanvasPanel FrameBgRing;
    UPROPERTY(BindWidget)
    UCanvasPanel FrameBgNormal;
    UPROPERTY(BindWidget)
    UCanvasPanel FrameBgSelect;
    UPROPERTY(BindWidget)
    UImage ImgIconShadow;
    UPROPERTY(BindWidget)
    UImage ImgIcon;

    UPROPERTY(EditDefaultsOnly)
    FLinearColor NormalColor;
    UPROPERTY(EditDefaultsOnly)
    FLinearColor SelectColor;


    private int32 _Index = 0;
    
    private FName _UIResID;
    private bool _bIsSelected = false;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        _bIsSelected = false;
        _UpdateOnSelectStateChanged();
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        
    }

    void SetData(int32 InIndex, FName UIResID)
    {
        _Index = InIndex;
        _UIResID = UIResID;


        FrameBgRing.SetRenderTransformAngle(72 * _Index);
        WidgetFunc::SetImageBrushByUIResID(ImgIcon, UIResID);
        WidgetFunc::SetImageBrushByUIResID(ImgIconShadow, UIResID);
    }

    void SetSelectState(bool bIsSelected)
    {
        if(_bIsSelected != bIsSelected)
        {
            _bIsSelected = bIsSelected;
            _UpdateOnSelectStateChanged();
        }
    }

    int32 GetIndex() const
    {
        return _Index;
    }

    bool IsSelected() const
    {
        return _bIsSelected;
    }

    private void _UpdateOnSelectStateChanged()
    {
        ViewUtil::SetActive(FrameBgNormal, !_bIsSelected);
        ViewUtil::SetActive(FrameBgSelect, _bIsSelected);
        ImgIcon.SetColorAndOpacity(_bIsSelected ? SelectColor : NormalColor);
        // ImgIconShadow.SetColorAndOpacity(_bIsSelected ? SelectColor : NormalColor);
    }
}