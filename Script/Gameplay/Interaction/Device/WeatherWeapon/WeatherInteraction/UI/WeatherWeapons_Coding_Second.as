
struct FWW_CodingSecondData
{
    TArray<uint64> ActiveWeatherCodes;
    uint64 CurrentWeatherCode;
    TArray<FWeatherSocketData> SocketDatas;
    TMap<int32, FSocketPinTypeDesc> TypeToDescDic;

    bool bCodingItemOnly = false;
}

struct FCodeSecondWidgetGroup
{
    TWeakObjectPtr<UWeatherWeapons_Coding_Mistake_Item> CodingMistakeItem = nullptr;
    TWeakObjectPtr<UCanvasPanel> Frame = nullptr;
    TWeakObjectPtr<UCommonBorder> FrameColor = nullptr;
    TWeakObjectPtr<UWeatherWeapons_Coding_Second_Item> CodingSecondItem = nullptr;
    TWeakObjectPtr<UCommonTextBlock> TxtNumber;
}

class UWeatherWeapons_Coding_Second : UWeatherWeapons_WidgetBase
{
    UPROPERTY(BindWidget)
    private UCommonBorder BorColor;
    UPROPERTY(BindWidget)
    private UCommonBorder CodedMarkColor;
    UPROPERTY(BindWidget)
    private UWeatherWeapons_Coding_Mistake_Item CodeLeftUp;
    UPROPERTY(BindWidget)
    private UWeatherWeapons_Coding_Mistake_Item CodeRigtUp;
    UPROPERTY(BindWidget)
    private UWeatherWeapons_Coding_Mistake_Item CodeLeftDown;
    UPROPERTY(BindWidget)
    private UWeatherWeapons_Coding_Mistake_Item CodeRightDown;
    UPROPERTY(BindWidget)
    private UCanvasPanel FrameInstruct;
    UPROPERTY(BindWidget)
    private UCanvasPanel Frame1;
    UPROPERTY(BindWidget)
    private UCanvasPanel Frame2;
    UPROPERTY(BindWidget)
    private UCanvasPanel Frame3;
    UPROPERTY(BindWidget)
    private UCanvasPanel Frame4;
    UPROPERTY(BindWidget)
    private UCommonBorder ColorLeftUp;
    UPROPERTY(BindWidget)
    private UCommonBorder ColorLeftDown;
    UPROPERTY(BindWidget)
    private UCommonBorder ColorRightUp;
    UPROPERTY(BindWidget)
    private UCommonBorder ColorRightDown;
    UPROPERTY(BindWidget)
    private UWeatherWeapons_Coding_Second_Item SecondLeftUp;
    UPROPERTY(BindWidget)
    private UWeatherWeapons_Coding_Second_Item SecondLeftDown;
    UPROPERTY(BindWidget)
    private UWeatherWeapons_Coding_Second_Item SecondRightUp;
    UPROPERTY(BindWidget)
    private UWeatherWeapons_Coding_Second_Item SecondRightDown;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtNumberLeftUp;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtPasswordLeftDown;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtPasswordRightUp;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtPasswordRightDown;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtTitle;
    UPROPERTY(BindWidget)
    private UWeatherWeapons_Coding_Item WBP_WeatherWeapons_Coding_Item;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimIncorrect;

    private FWW_CodingSecondData Data;

    UPROPERTY(EditAnywhere, Category = "Config|BorColor", meta=(DisplayName="BorColor常态颜色"))
    private FLinearColor NormalBorColor;
    UPROPERTY(EditAnywhere, Category = "Config|BorColor", meta=(DisplayName="BorColor正确颜色"))
    private FLinearColor CorrectBorColor;
    UPROPERTY(EditAnywhere, Category = "Config|BorColor", meta=(DisplayName="BorColor错误颜色"))
    private FLinearColor IncorrectBorColor;
    UPROPERTY(EditAnywhere, Category = "Config|CodedMarkColor", meta=(DisplayName="CodedMarkColor正确颜色"))
    private FLinearColor CorrectCodedMarkColor;
    UPROPERTY(EditAnywhere, Category = "Config|CodedMarkColor", meta=(DisplayName="CodedMarkColor错误颜色"))
    private FLinearColor IncorrectCodedMarkColor;
    UPROPERTY(EditAnywhere, Category = "Config|Frame", meta=(DisplayName="Frame正确颜色"))
    private FLinearColor CorrectFrameColor;
    UPROPERTY(EditAnywhere, Category = "Config|Frame", meta=(DisplayName="Frame错误颜色"))
    private FLinearColor IncorrectFrameColor;
    UPROPERTY(EditAnywhere, Category = "Config|Frame", meta=(DisplayName="Frame插座空透明度"))
    private float EmptyOpacity;
    UPROPERTY(EditAnywhere, Category = "Config|Frame", meta=(DisplayName="Frame普通透明度"))
    private float NormalOpacity;
    UPROPERTY(EditAnywhere, Category = "Config|TxtNumber", meta=(DisplayName="编码编号正确颜色"))
    private FLinearColor CorrectTxtNumberColor;
    UPROPERTY(EditAnywhere, Category = "Config|TxtNumber", meta=(DisplayName="编码编号错误颜色"))
    private FLinearColor IncorrectTxtNumberColor;
    UPROPERTY(EditAnywhere, Category = "Config|TxtNumber", meta=(DisplayName="编码编号文本(0:LeftUp  1:LeftDown 2:RightUp 3:RightDown)"))
    private TArray<FText> NumberTextArr;   //0:LeftUp  1:LeftDown 2:RightUp 3:RightDown

    /** 0:LeftUp  1:LeftDown 2:RightUp 3:RightDown */
    private TArray<FCodeSecondWidgetGroup> WidgetGroupArr; 
    
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RegisterAnim(EWW_AnimType::Start, AnimStart);
        RegisterAnim(EWW_AnimType::Out, AnimOut);
        RegisterAnim(EWW_AnimType::Incorrect, AnimIncorrect);

        //根据对应插槽方位把Widget分为四组
        FCodeSecondWidgetGroup LeftUpGroup;
        LeftUpGroup.CodingMistakeItem = CodeLeftUp;
        LeftUpGroup.Frame = Frame1;
        LeftUpGroup.FrameColor = ColorLeftUp;
        LeftUpGroup.CodingSecondItem = SecondLeftUp;
        LeftUpGroup.TxtNumber = TxtNumberLeftUp;
        WidgetGroupArr.Add(LeftUpGroup);

        FCodeSecondWidgetGroup LeftDownGroup;
        LeftDownGroup.CodingMistakeItem = CodeLeftDown;
        LeftDownGroup.Frame = Frame2;
        LeftDownGroup.FrameColor = ColorLeftDown;
        LeftDownGroup.CodingSecondItem = SecondLeftDown;
        LeftDownGroup.TxtNumber = TxtPasswordLeftDown;
        WidgetGroupArr.Add(LeftDownGroup);

        FCodeSecondWidgetGroup RightUpGroup;
        RightUpGroup.CodingMistakeItem = CodeRigtUp;
        RightUpGroup.Frame = Frame3;
        RightUpGroup.FrameColor = ColorRightUp;
        RightUpGroup.CodingSecondItem = SecondRightUp;
        RightUpGroup.TxtNumber = TxtPasswordRightUp;
        WidgetGroupArr.Add(RightUpGroup);

        FCodeSecondWidgetGroup RightDownGroup;
        RightDownGroup.CodingMistakeItem = CodeRightDown;
        RightDownGroup.Frame = Frame4;
        RightDownGroup.FrameColor = ColorRightDown;
        RightDownGroup.CodingSecondItem = SecondRightDown;
        RightDownGroup.TxtNumber = TxtPasswordRightDown;
        WidgetGroupArr.Add(RightDownGroup);
    }

    void SetData(const FWW_CodingSecondData& InData)
    {
        if(!InData.bCodingItemOnly)
        {
            uint64 CurrentWeatherCode = InData.CurrentWeatherCode;
            bool bIsValidCode = WeatherWeaponUtil::IsHasWeatherCode(InData.ActiveWeatherCodes, CurrentWeatherCode);
            TArray<bool> CheckRes = WeatherWeaponUtil::CheckResultByWeatherCode(InData.ActiveWeatherCodes[0], CurrentWeatherCode);

            bool bHasEmpty = false;

            FrameInstruct.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            //设置四个方位编码显示
            for(int32 i = 0; i < WidgetGroupArr.Num(); i++)
            {
                //收集信息
                bool bIsCorrect = CheckRes.IsValidIndex(i) ? CheckRes[i] : false;       //插销是否正确，插座空时值无效
                bool bIsLeft = i <= 1 ? true : false;                                   //索引0和1是左边两个
                EWeatherSocketState SocketState = InData.SocketDatas[i].State;          //插座状态
                int32 PinType = InData.SocketDatas[i].GetPinType();                     //有插销时，插销类型
                FCodeSecondWidgetGroup WidgetGroup = WidgetGroupArr[i];           

                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"UWeatherWeapons_Coding_Second::SetData bIsCorrect:{bIsCorrect} bIsLeft:{bIsLeft} SocketState:{SocketState} PinType:{PinType}");

                if(WidgetGroup.CodingMistakeItem.IsValid())
                {
                    UWeatherWeapons_Coding_Mistake_Item MistakeItem = WidgetGroup.CodingMistakeItem.Get();
                    FWW_CodingMistakeItemData CMIData;

                    CMIData.State = EWW_MistakeItemState::Correct;
                    if(SocketState == EWeatherSocketState::HasPin && !bIsCorrect)
                        CMIData.State = bIsLeft ? EWW_MistakeItemState::LeftIncorrect : EWW_MistakeItemState::RightIncorrect;
                    
                    MistakeItem.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                    MistakeItem.SetData(CMIData);
                }

                if(WidgetGroup.Frame.IsValid() && WidgetGroup.FrameColor.IsValid())
                {
                    UCanvasPanel Frame = WidgetGroup.Frame.Get();
                    UCommonBorder FrameColor = WidgetGroup.FrameColor.Get();
                    Frame.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                    Frame.SetRenderOpacity(SocketState == EWeatherSocketState::Empty ? EmptyOpacity : NormalOpacity);

                    FLinearColor FrameFinalColor = CorrectFrameColor;
                    if(SocketState == EWeatherSocketState::HasPin && !bIsCorrect)
                        FrameFinalColor = IncorrectFrameColor;
                    FrameColor.SetContentColorAndOpacity(FrameFinalColor);
                }

                if(WidgetGroup.CodingSecondItem.IsValid() && InData.TypeToDescDic.Contains(PinType))
                {
                    UWeatherWeapons_Coding_Second_Item CodingSecondItem = WidgetGroup.CodingSecondItem.Get();
                    FWW_CodingSecondItemData CodingSecondItemData;
                    CodingSecondItemData.PasswordTextKey = SocketState == EWeatherSocketState::HasPin ? InData.TypeToDescDic[PinType].TextKey : "";
                    CodingSecondItem.SetData(CodingSecondItemData);
                }

                if(WidgetGroup.TxtNumber.IsValid())
                {
                    UCommonTextBlock TxtNumber = WidgetGroup.TxtNumber.Get();
                    FLinearColor TxtFinalColor = CorrectTxtNumberColor;
                    if(SocketState == EWeatherSocketState::HasPin && !bIsCorrect)
                        TxtFinalColor = IncorrectTxtNumberColor;
                    TxtNumber.SetColorAndOpacity(TxtFinalColor);
                    if(NumberTextArr.IsValidIndex(i))
                        TxtNumber.SetText(NumberTextArr[i]);
                }

                bHasEmpty = SocketState == EWeatherSocketState::Empty ? true : bHasEmpty;
            }

            BorColor.SetContentColorAndOpacity(bHasEmpty ? NormalBorColor : (bIsValidCode ? CorrectBorColor : IncorrectBorColor));
            CodedMarkColor.SetContentColorAndOpacity(bHasEmpty || bIsValidCode ? CorrectCodedMarkColor : IncorrectCodedMarkColor);
        }
        
        //中间显示的有效的编码和标题
        TxtTitle.SetText(NeonL10N::GetCodeText("Device_Weather_SetWeatherPin"));
        FWW_CodingItemData CodingItemData;
        CodingItemData.TypeToDescDic = InData.TypeToDescDic;
        CodingItemData.ActiveWeatherCode = InData.ActiveWeatherCodes[0];
        CodingItemData.TypeTextKey = "Device_Weather_ThunderStorm";
        WBP_WeatherWeapons_Coding_Item.SetData(CodingItemData);
    }

}