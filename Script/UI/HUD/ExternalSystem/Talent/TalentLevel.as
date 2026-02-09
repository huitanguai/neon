
class UTalentLevel : UUserWidget
{

    UPROPERTY(BindWidget)
    private UNImage ImgStageLv;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {

    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {

    }

    void SetState(int32 State)
    {
        ImgStageLv.SetCurrentIndex(State);
    }
     
}