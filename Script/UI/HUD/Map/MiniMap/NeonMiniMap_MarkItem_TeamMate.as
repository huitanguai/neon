class UNeonMiniMap_MarkItem_TeamMate : UUserWidget
{
    UPROPERTY(BindWidget)
    UImage Icon_TeamMate;

    UPROPERTY(BindWidget)
    UImage Icon_TeamMate_shadow;

    UPROPERTY(BindWidget)
    UOverlay FrameTeammate;

    FLinearColor TempTeamMateColor;
    UTexture2D   TempTeamMateTexture;

    //设置队友方向
    UFUNCTION()
    void UpdateTeamMateDirection(float inAngle)
    {
        if (IsValid(FrameTeammate))
        {
            FrameTeammate.SetRenderTransformAngle(inAngle);
        }
    }

    //设置队友图标颜色
    UFUNCTION()
    void SetTeamMateIconColor(FLinearColor inColor)
    {
        if (IsValid(Icon_TeamMate))
        {
            Icon_TeamMate.SetColorAndOpacity(inColor);
        }
        else
        {
            TempTeamMateColor = inColor;
            System::SetTimerByName(this, n"RetrySetTeamMateIconColor", 0.1f, false);
        }
    }

    UFUNCTION()
    void RetrySetTeamMateIconColor()
    {
        if (IsValid(Icon_TeamMate))
        {
            Icon_TeamMate.SetColorAndOpacity(TempTeamMateColor);
        }
    }

    //设置队友图标
    UFUNCTION()
    void SetTeamMateIconBrush(UTexture2D Img)
    {
        if (IsValid(Icon_TeamMate) && IsValid(Icon_TeamMate_shadow))
        {
            Icon_TeamMate.SetBrushFromTexture(Img);
            Icon_TeamMate_shadow.SetBrushFromTexture(Img);
        }
        else
        {
            TempTeamMateTexture = Img;
            System::SetTimerByName(this, n"RetrySetTeamMateIconBrush", 0.1f, false);
        }
    }
    
    UFUNCTION()
    void RetrySetTeamMateIconBrush()
    {
        if (IsValid(Icon_TeamMate) && IsValid(Icon_TeamMate_shadow))
        {
            Icon_TeamMate.SetBrushFromTexture(TempTeamMateTexture);
            Icon_TeamMate_shadow.SetBrushFromTexture(TempTeamMateTexture);
        }
    }

}