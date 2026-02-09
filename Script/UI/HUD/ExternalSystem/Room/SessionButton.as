class USessionButton : UCommonButtonBase
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtName;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtIP;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtDiff;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtMember;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtMap;
    

    FBlueprintSessionResult_AS SearchRes;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
    }

    UFUNCTION()
    void SetData(FBlueprintSessionResult_AS InSearchRes)
    {
        SearchRes = InSearchRes;
        //SearchRes.GetStringSetting(n"CREATERPLAYERUID", CreaterUID, bFoundValue);

        TxtMap.SetText(FText::FromString(SearchRes.WarMapName));
        TxtIP.SetText(FText::FromString(SearchRes.ServerIP));
        TxtDiff.SetText(FText::FromString(SearchRes.DifficultyLevel));
        TxtName.SetText(FText::FromString(SearchRes.WarName));
        TxtMember.SetText(FText::FromString("" + SearchRes.CurrentPlayers + "/" + SearchRes.MaxPlayers));

        SetIsEnabled(SearchRes.CurrentPlayers < SearchRes.MaxPlayers);
    }

    UFUNCTION()
    FBlueprintSessionResult_AS GetSearchRes()
    {
        return SearchRes;
    }
    
}