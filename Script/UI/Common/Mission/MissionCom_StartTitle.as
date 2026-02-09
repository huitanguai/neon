class UMissionCom_StartTitle : UUserWidget
{
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimRefresh;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;

    UPROPERTY(BindWidgetOptional)
    UTextBlock TxtTitle;

    UPROPERTY(BindWidgetOptional)
    UTextBlock TxtTask;

    UPROPERTY(BindWidgetOptional)
    URichTextBox TxtProgressNum;//默认样式:<span color="#F2F2F2FF">1</>/2

    UFUNCTION(BlueprintCallable)
    void SetTitle(FString Title,FString Task,FString ProgressNum)
    {
        if(IsValid(TxtTitle))
            TxtTitle.SetText(FText::FromString(Title));
        if(IsValid(TxtTask))
            TxtTask.SetText(FText::FromString(Task));
        if(IsValid(TxtProgressNum))
            TxtProgressNum.SetText(FText::FromString(ProgressNum));
    }

    UFUNCTION(BlueprintCallable)
    void SetTitleByTextId(FString TitleTextID, FString TaskTextID, FString ProgressRaw)
    {
        if(IsValid(TxtTitle))
            TxtTitle.SetText(NeonL10N::GetCodeText(TitleTextID));
        if(IsValid(TxtTask))
            TxtTask.SetText(NeonL10N::GetCodeText(TaskTextID));
        SetProgressNumRaw(ProgressRaw);
    }

    UFUNCTION(BlueprintCallable)
    void SetProgressNumRaw(FString ProgressRaw)
    {
        if(!IsValid(TxtProgressNum))
            return;

        TxtProgressNum.SetText(FText::FromString(BuildProgressNumRichText_Internal(ProgressRaw)));
    }

    private FString BuildProgressNumRichText_Internal(const FString& ProgressRaw) const
    {
        if(ProgressRaw.IsEmpty())
            return "";

        int32 SlashIndex = ProgressRaw.Find("/");
        if(SlashIndex > 0)
        {
            FString Left = ProgressRaw.Left(SlashIndex);
            FString Right = ProgressRaw.Mid(SlashIndex + 1);
            return "<span color=\"#F2F2F2FF\">" + Left + "</>/" + Right;
        }

        return "<span color=\"#F2F2F2FF\">" + ProgressRaw + "</>";
    }
}
