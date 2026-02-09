

class UCommonCurrency : UUserWidget
{

    UPROPERTY(BindWidget) 
    private UCommonTextBlock TxtCurrency;
    
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        //玩家货币
        auto ClientSysMgr = UNeonClientSysMgr::Get();
		ClientSysMgr.UIDataObserveSys.AddListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this, n"OnMoneyDataChange");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        
    }

    UFUNCTION()
	private void OnMoneyDataChange(int32 IntMoneyType, int32 MoneyCount)
    {
        auto eMoneyType = EMoneyType(IntMoneyType);
        if(eMoneyType == EMoneyType::Common)
        {
            TxtCurrency.SetText(FText::AsNumber(MoneyCount, FNumberFormattingOptions())); 
        }
    }

}