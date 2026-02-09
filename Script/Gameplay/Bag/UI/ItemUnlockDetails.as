enum EItemUnlockDetailsType
{
    None,
    Currency,   // 货币
}

struct FItemUnlockDetailsData
{
    EItemUnlockDetailsType DetailsType = EItemUnlockDetailsType::None;
    FText DetailsTitle;
    FName IconResID;
}

class UItemUnlockDetails : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCanvasPanel ContentPanel;

    UPROPERTY(BindWidget)
    private UImage ImgIcon;

    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtDetailsTitle;

    void SetData(FItemUnlockDetailsData InData)
    {
        if(!IsValid(ImgIcon) || !IsValid(TxtDetailsTitle))
        {
            return;
        }

        FItemUnlockDetailsData Data = InData;

        ViewUtil::SetActive(ImgIcon, Data.DetailsType == EItemUnlockDetailsType::Currency); // ImgIcon默认折叠；条件为货币解锁时显示
        if(Data.DetailsType != EItemUnlockDetailsType::None && Data.DetailsType != EItemUnlockDetailsType::Currency)
        {
            WidgetFunc::SetImageBrushByUIResID(ImgIcon, Data.IconResID);
        }
        TxtDetailsTitle.SetText(Data.DetailsTitle);
    }
}