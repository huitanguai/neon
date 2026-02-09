class UNeonLargeMapPanel : UUMGExtUserWidget
{
    UPROPERTY(BindWidget)
    UNeonLargeMapWidget_Details WBP_Map_MapDetails;

    UPROPERTY(BindWidget)
    UResurrectionWidget WBP_HUD_Resurrection;

}

struct FOpenLargeMapParam
{
    UPROPERTY()
    bool IsOpenLargeMap;

    FOpenLargeMapParam(bool InIsOpenLargeMap)
    {
        IsOpenLargeMap = InIsOpenLargeMap;
    }
}
