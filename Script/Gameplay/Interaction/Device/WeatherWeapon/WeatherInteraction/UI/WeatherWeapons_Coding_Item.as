
struct FWW_CodingItemData
{
    FString TypeTextKey;
    // FString CodeText1Key;
    // FString CodeText2Key;
    // FString CodeText3Key;
    // FString CodeText4Key;
    
    uint64 ActiveWeatherCode;
    TMap<int32, FSocketPinTypeDesc> TypeToDescDic;
}

class UWeatherWeapons_Coding_Item : UUserWidget
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtType;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtCoding_1;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtCoding_2;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtCoding_3;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtCoding_4;

    private TArray<TWeakObjectPtr<UCommonTextBlock>> CodeTextArr;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        CodeTextArr.Empty();
        CodeTextArr.Add(TxtCoding_1);
        CodeTextArr.Add(TxtCoding_3);
        CodeTextArr.Add(TxtCoding_2);
        CodeTextArr.Add(TxtCoding_4);
    }

    private FWW_CodingItemData Data;
    void SetData(const FWW_CodingItemData& InData)
    {
        Data = InData;

        if(!InData.TypeTextKey.IsEmpty())
            TxtType.SetText(NeonL10N::GetCodeText(InData.TypeTextKey));

        TArray<int32> TypeArr = WeatherWeaponUtil::SplitWeatherCodeToArray(InData.ActiveWeatherCode);
        for(int32 i = 0; i < TypeArr.Num(); i++)
        {
            if(CodeTextArr.IsValidIndex(i) 
            && CodeTextArr[i].IsValid()
            && InData.TypeToDescDic.Contains(TypeArr[i]))
            {
                FText Content = NeonL10N::GetCodeText(InData.TypeToDescDic[TypeArr[i]].TextKey);
                CodeTextArr[i].Get().SetText(Content);
            }
        }

        // if(!InData.CodeText1Key.IsEmpty())
        //     TxtCoding_1.SetText(NeonL10N::GetCodeText(InData.CodeText1Key));
        // if(!InData.CodeText2Key.IsEmpty())
        //     TxtCoding_2.SetText(NeonL10N::GetCodeText(InData.CodeText2Key));
        // if(!InData.CodeText3Key.IsEmpty())
        //     TxtCoding_3.SetText(NeonL10N::GetCodeText(InData.CodeText3Key));
        // if(!InData.CodeText4Key.IsEmpty())
        //     TxtCoding_4.SetText(NeonL10N::GetCodeText(InData.CodeText4Key));
    }
}