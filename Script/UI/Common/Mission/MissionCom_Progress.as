
class UMissionCom_Progress : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtTitle;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtProgress;
    UPROPERTY(BindWidget)
    private URichTextBox TxtProgressNum;
    UPROPERTY(BindWidget)
    private UHorizontalBox HBoxProgressNum;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtProgram;
    UPROPERTY(BindWidget)
    private UDynamicEntryBox ListProgress;
    UPROPERTY(BindWidget)
    private UDynamicEntryBox ListButton;
    
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimRefresh;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimPress;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;
    
    private FMO_ProgressData Data;

    UPROPERTY(EditAnywhere, Category="Config")
	TObjectPtr<UAkAudioEvent> CorrectAudio;

    void SetData(const FMO_ProgressData& InData)
    {
        Data = InData;

        ViewUtil::SetActive(TxtTitle, !InData.TxtTitle.IsEmpty());
        ViewUtil::SetActive(TxtProgress, !InData.TxtProgress.IsEmpty());
        ViewUtil::SetActive(TxtProgram, !InData.TxtProgram.IsEmpty());
        ViewUtil::SetActive(HBoxProgressNum, InData.TotalProgressNum > 0);
        ViewUtil::SetActive(ListButton, InData.ProgramBtnDataArr.Num() > 0);
        ViewUtil::SetActive(ListProgress, InData.ProgressItemDataArr.Num() > 0);

        TxtTitle.SetText(NeonL10N::GetCodeText(InData.TxtTitle.ToString()));
        TxtProgress.SetText(NeonL10N::GetCodeText(InData.TxtProgress.ToString()));
        TxtProgram.SetText(NeonL10N::GetCodeText(InData.TxtProgram.ToString()));

        SetProgressNumText(InData.CurProgressNum, InData.TotalProgressNum);

        ClearListButton();
        CreateListButton(InData.ProgramBtnDataArr);
        ClearListProgress();
        CreateListProgress(InData.ProgressItemDataArr);
        
        PlayAnimBy(InData.AnimType);
    }

    const FMO_ProgressData& GetData()
    {
        return Data;
    } 

    void PlayAnimBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            PlayAnimation(AnimStart);
        else if(InType == EMO_ProgressAnimType::Refresh)
            PlayAnimation(AnimRefresh);
        else if(InType == EMO_ProgressAnimType::Press)
            PlayAnimation(AnimPress);
        else if(InType == EMO_ProgressAnimType::Out)
            PlayAnimation(AnimOut);
        
    }

    void BindToAnimFinishedBy(const EMO_ProgressAnimType& InType,  FWidgetAnimationDynamicEvent InDelegate)
    {
        if(InType == EMO_ProgressAnimType::Start)
            BindToAnimationFinished(AnimStart, InDelegate);
        else if(InType == EMO_ProgressAnimType::Refresh)
            BindToAnimationFinished(AnimRefresh, InDelegate);
        else if(InType == EMO_ProgressAnimType::Press)
            BindToAnimationFinished(AnimPress, InDelegate);
        else if(InType == EMO_ProgressAnimType::Out)
            BindToAnimationFinished(AnimOut, InDelegate);
    }

    void UnbindAllFromAnimFinishedBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            UnbindAllFromAnimationFinished(AnimStart);
        else if(InType == EMO_ProgressAnimType::Refresh)
            UnbindAllFromAnimationFinished(AnimRefresh);
        else if(InType == EMO_ProgressAnimType::Press)
            UnbindAllFromAnimationFinished(AnimPress);
        else if(InType == EMO_ProgressAnimType::Out)
            UnbindAllFromAnimationFinished(AnimOut);
    }

    void SetProgressNumText(int32 Cur, int32 Total)
    {
        FText ProgressNumText = FText::Format(
            NeonL10N::GetCodeText("ProgressNumRichFormat"), 
            FText::FromString("\"#F2F2F2FF\""),
            Text::Conv_StringToText(String::Conv_IntToString(Cur)),
            Text::Conv_StringToText(String::Conv_IntToString(Total)));
        TxtProgressNum.SetText(ProgressNumText);
    }

    /** 有按键按下 */
    bool KeyPress(const FGameplayTag& InputTag)
    {
        if(Data.HasInputTag(InputTag))
        {
            if(IsValid(CorrectAudio.Get()))
                AkGameplay::PostEvent(CorrectAudio.Get(), nullptr, 0);
            PlayAnimBy(EMO_ProgressAnimType::Press);
            PlayAnimPress(InputTag);
            return true;
        }
        return false;
    }

    /** 播放某个键的动画 */
    private void PlayAnimPress(const FGameplayTag& InputTag)
    {
        TArray<UUserWidget> UserWidgetArr = ListButton.GetAllEntries();
        for(auto& TmpItem : UserWidgetArr)
        {
            UMissionCom_ProgramBtn_Item Item = Cast<UMissionCom_ProgramBtn_Item>(TmpItem);
            if(Item.GetData().InputTag == InputTag)
            {
                Item.PlayAnimPress();
            }
        }
    }

    private void ClearListButton()
    {
        TArray<UUserWidget> UserWidgetArr = ListButton.GetAllEntries();
        for(auto& Item : UserWidgetArr)
        {
            ListButton.RemoveEntry(Item);
            ListButton.Reset();
        } 
    }

    private void CreateListButton(const TArray<FMO_ProgramBtn_ItemData>& InArr)
    {
        for(const FMO_ProgramBtn_ItemData& ProgramBtnData : InArr)
        {
            //创建子项
            UUserWidget TmpItem = ListButton.CreateEntry();
            UMissionCom_ProgramBtn_Item Item = Cast<UMissionCom_ProgramBtn_Item>(TmpItem);
            Item.SetData(ProgramBtnData);
        }
    }

    private void ClearListProgress()
    {
        TArray<UUserWidget> UserWidgetArr = ListProgress.GetAllEntries();
        for(auto& Item : UserWidgetArr)
        {
            ListProgress.RemoveEntry(Item);
            ListProgress.Reset();
        } 
    }

    private void CreateListProgress(const TArray<FMO_Progress_ItemData>& InArr)
    {
        for(const FMO_Progress_ItemData& ProgressData : InArr)
        {
            //创建子项
            UUserWidget TmpItem = ListProgress.CreateEntry();
            UMissionCom_Progress_Item Item = Cast<UMissionCom_Progress_Item>(TmpItem);
            Item.SetData(ProgressData);
        }
    }
}