class UWeatherWeapons_DetectionMark_Item : UWeatherWeapons_WidgetBase
{
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;
    
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RegisterAnim(EWW_AnimType::Start, AnimStart);
        RegisterAnim(EWW_AnimType::Out, AnimOut);
    }
}