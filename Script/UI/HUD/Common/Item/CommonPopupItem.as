struct FCommonPopupItemData
{
    FText Value1;
    FText Value2;
    FText Value3;

    FCommonPopupItemData(FText TxtValue1, FText TxtValue2, FText TxtValue3)
    {
        Value1 = TxtValue1;
        Value2 = TxtValue2;
        Value3 = TxtValue3;
    }
}

class UCommonPopupItem : UUserWidget
{

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        
    }

    UFUNCTION(BlueprintOverride)
void Destruct()
    {
        
    }

    void SetData(FCommonPopupItemData ItemData)
    {
        TArray<FText> TxtArr;
        TxtArr.Add(ItemData.Value1);
        TxtArr.Add(ItemData.Value2);
        TxtArr.Add(ItemData.Value3);

        for(int32 i= 0; i < TxtArr.Num(); ++i)
        {
            FName WidgetName = FName("TxtListTitle0" + String::Conv_IntToString(i + 1));
            auto TextWidget = Cast<UCommonTextBlock>(FindChildWidget(WidgetName));
            TextWidget.SetText(TxtArr[i]);
        }
    }
}