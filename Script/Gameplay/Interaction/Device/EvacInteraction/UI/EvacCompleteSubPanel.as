

class UEvacCompleteSubPanel : UInteractionSubPanelBase_AS
{
    void Start() override
    {
        Super::Start();
        
        PlayCompleteUIAnim();
    }

    UFUNCTION(BlueprintEvent)
    void PlayCompleteUIAnim()
    {

    }
}