// Pair of widgets used to represent a single entry in list + map.

class UResurrectionWidget : UUMGExtUserWidget
{
    UPROPERTY(BindWidget)
	UCommonTextBlock TxtTimeTitle;

    UPROPERTY(BindWidget)
	UCommonTextBlock TxtTimeTitle_1;

    UPROPERTY(BindWidget)
	UNeonCountdownTimerWidget CountdownTimer;
    
    UPROPERTY(BindWidget)
    UCanvasPanel ResurrectionMap;

    // Unified entry list (players + command centers).
    UPROPERTY(BindWidget)
    UNeonButtonList TeammateButtonList;

    // Map markers for players.
    UPROPERTY(EditAnywhere)
    TSubclassOf<UCommonButtonBase> TeammateMapButtonClass;

    // Map markers for command centers.
    UPROPERTY(EditAnywhere)
    TSubclassOf<UCommonButtonBase> CCMapButtonClass;

    // Optional specialized button for CC list entries.
    UPROPERTY(EditAnywhere)
    TSubclassOf<UCommonButtonBase> CommandCenterEntryButtonClass;


}