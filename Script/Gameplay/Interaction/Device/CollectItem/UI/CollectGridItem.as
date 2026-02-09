UCLASS()
class UCollectGridItem:UUserWidget
{
    UPROPERTY(BindWidget)
    UOverlay Complete;

    void SetData(bool bHasGet)
    {
        ViewUtil::SetActive(Complete,bHasGet);
    }
}