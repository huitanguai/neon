class UHomingLockingFrame : ULockingFrame
{
    UPROPERTY(BindWidget)
    protected UUserWidget CenterLock;

    UPROPERTY(BindWidget)
    protected UUserWidget SocketLock;

    // UFUNCTION(BlueprintOverride)
    // void Construct()
    // {
    //     SocketLock.SetVisibility(ESlateVisibility::Hidden);
    // }

    // UFUNCTION(BlueprintOverride, Meta = (NoSuperCall))
    // void UpdateLockPosition(const FVector2D& SocketScreenPos, const FVector2D& CenterPositionOffset, bool bUseSocket)
    // {
    //     // if (bUseSocket != bCurrentUseSocket)
    //     // {
    //     //     bCurrentUseSocket = bUseSocket;
    //     //     SetLockMode(bUseSocket);
    //     //     if (bUseSocket)
    //     //     {
    //     //         SocketLock.SetVisibility(ESlateVisibility::Visible);
    //     //         CenterLock.SetVisibility(ESlateVisibility::Hidden);      
    //     //     }
    //     //     else 
    //     //     {
    //     //         SocketLock.SetVisibility(ESlateVisibility::Hidden);
    //     //         CenterLock.SetVisibility(ESlateVisibility::Visible);
    //     //     }
    //     // }

    //     // if (!bUseSocket)
    //     // {
    //     //     CenterLock.SetRenderTranslation(CenterPositionOffset);
    //     // }
    // }

    // UFUNCTION(BlueprintOverride)
    // void SetLockMode(bool bUseSocket)
    // {
    //     if (bUseSocket)
    //     {
    //         PlayIntro(SocketLock);
    //         PlayOutro(CenterLock);
    //     }
    //     else
    //     {
    //         PlayOutro(SocketLock);
    //         PlayIntro(CenterLock);
    //     }
    // }
    

}