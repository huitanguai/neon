UCLASS()
class UNeonUltiSkilMonitorContentBase : UCommonActivatableWidget
{
    UPROPERTY()
    UNeonUltiSkillMonitorWidget OwnerContentWidget;

    UFUNCTION()
    void SetOwnerContentWidget(UNeonUltiSkillMonitorWidget NewContentWidgt)
    {
        OwnerContentWidget = NewContentWidgt;
    }

    UFUNCTION()
    void CallOwnerContentClose()
    {
        if(IsValid(OwnerContentWidget))
        {
            OwnerContentWidget.ContentChildCallEndWidget();
        }
    }

}