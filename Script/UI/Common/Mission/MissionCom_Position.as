struct FMO_PositionData
{
    UPROPERTY(EditAnywhere)
    FText TxtTitle;
    UPROPERTY(EditAnywhere)
    FText TxtProgress;

    int32 CurProgressNum = 0;
    int32 TotalProgressNum = 0;

    int32 CurTaskNum = 0;
    int32 TotalTaskNum = 0;

    EMO_ProgressAnimType AnimType = EMO_ProgressAnimType::None;
    UPROPERTY(EditAnywhere)
    TArray<FMO_Progress_ItemData> ProgressItemDataArr = TArray<FMO_Progress_ItemData>();
}

struct FMO_ProgressData
{
    UPROPERTY(EditAnywhere)
    FText TxtTitle;
    UPROPERTY(EditAnywhere)
    FText TxtProgress;
    UPROPERTY(EditAnywhere)
    FText TxtProgram;

    int32 CurProgressNum = 0;
    int32 TotalProgressNum = 0;
    int32 CurTaskNum = 0;
    int32 TotalTaskNum = 0;

    EMO_ProgressAnimType AnimType = EMO_ProgressAnimType::None;
    UPROPERTY(EditAnywhere)
    TArray<FMO_ProgramBtn_ItemData> ProgramBtnDataArr = TArray<FMO_ProgramBtn_ItemData>();
    UPROPERTY(EditAnywhere)
    TArray<FMO_Progress_ItemData> ProgressItemDataArr = TArray<FMO_Progress_ItemData>();


    bool HasInputTag(const FGameplayTag& InTag) const
    {
        for(const FMO_ProgramBtn_ItemData& ProgramBtnData : ProgramBtnDataArr)
        {
            if(ProgramBtnData.InputTag == InTag)
                return true;
        }
        return false;
    }
}

enum EMO_ProgressAnimType
{
    None,
    Start,
    Refresh,
    Press,
    Out,
}

class UMissionCom_Position : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtTitle;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtProgress;
    UPROPERTY(BindWidget)
    private URichTextBox TxtProgressNum;
    UPROPERTY(BindWidget)
    private URichTextBox TxtProgressTitle;
    UPROPERTY(BindWidget)
    private UHorizontalBox HBoxProgressNum;
    UPROPERTY(BindWidget)
    private UDynamicEntryBox ListProgress;
    
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    // UPROPERTY(BindWidgetAnim, Transient)
	// private UWidgetAnimation AnimRefresh;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;
    
    private FMO_PositionData Data;

    UPROPERTY(EditAnywhere, Category="Config")
	TObjectPtr<UAkAudioEvent> CorrectAudio;

    void SetData(const FMO_PositionData& InData)
    {
        Data = InData;

        ViewUtil::SetActive(TxtTitle, !InData.TxtTitle.IsEmpty());
        ViewUtil::SetActive(TxtProgress, !InData.TxtProgress.IsEmpty());
        ViewUtil::SetActive(HBoxProgressNum, InData.TotalProgressNum > 0);
        ViewUtil::SetActive(ListProgress, InData.ProgressItemDataArr.Num() > 0);

        TxtTitle.SetText(NeonL10N::GetCodeText(InData.TxtTitle.ToString()));
        TxtProgress.SetText(NeonL10N::GetCodeText(InData.TxtProgress.ToString()));

        SetProgressNumText(InData.CurProgressNum, InData.TotalProgressNum);
        //SetTaskNum(InData.CurTaskNum,InData.TotalTaskNum);
        ClearListProgress();
        CreateListProgress(InData.ProgressItemDataArr);
        
        PlayAnimBy(InData.AnimType);
    }

    void SetProgressData(const FMO_ProgressData& InData)
    {
        FMO_PositionData PData = FMO_PositionData();
        PData.AnimType = InData.AnimType;
        PData.CurProgressNum = InData.CurProgressNum;
        PData.TotalProgressNum = InData.TotalProgressNum;
        PData.CurTaskNum = InData.CurTaskNum;
        PData.TotalTaskNum = InData.TotalTaskNum;
        PData.ProgressItemDataArr = InData.ProgressItemDataArr;
        PData.TxtProgress = InData.TxtProgress;
        PData.TxtTitle = InData.TxtTitle;

        SetData(PData);
    }

    const FMO_PositionData& GetData()
    {
        return Data;
    } 

    void PlayAnimBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            PlayAnimation(AnimStart);
        // else if(InType == EMO_ProgressAnimType::Refresh)
        //     PlayAnimation(AnimRefresh);
        else if(InType == EMO_ProgressAnimType::Out)
            PlayAnimation(AnimOut);
        
    }

    void BindToAnimFinishedBy(const EMO_ProgressAnimType& InType,  FWidgetAnimationDynamicEvent InDelegate)
    {
        if(InType == EMO_ProgressAnimType::Start)
            BindToAnimationFinished(AnimStart, InDelegate);
        // else if(InType == EMO_ProgressAnimType::Refresh)
        //     BindToAnimationFinished(AnimRefresh, InDelegate);
        else if(InType == EMO_ProgressAnimType::Out)
            BindToAnimationFinished(AnimOut, InDelegate);
    }

    void UnbindAllFromAnimFinishedBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            UnbindAllFromAnimationFinished(AnimStart);
        // else if(InType == EMO_ProgressAnimType::Refresh)
        //     UnbindAllFromAnimationFinished(AnimRefresh);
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

    void SetTaskNum(int32 CurTaskNum,int32 TotalTaskNum)
    {
        FText ProgressNumText = FText::Format(
            NeonL10N::GetCodeText("ProgressNumRichFormat"), 
            FText::FromString("\"#F2F2F2FF\""),
            Text::Conv_StringToText(String::Conv_IntToString(CurTaskNum)),
            Text::Conv_StringToText(String::Conv_IntToString(TotalTaskNum)));
        TxtProgressTitle.SetText(ProgressNumText);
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

    UWidgetAnimation GetAnimationBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            return AnimStart;
        else if(InType == EMO_ProgressAnimType::Out)
            return AnimOut;
        return nullptr;
    }
}