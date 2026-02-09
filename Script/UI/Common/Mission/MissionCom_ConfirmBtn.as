struct FMO_ConfirmBtnData
{
    UPROPERTY(EditAnywhere)
    FText TxtProgram;

    EMO_ProgressAnimType AnimType = EMO_ProgressAnimType::None;
    UPROPERTY(EditAnywhere)
    TArray<FMO_ProgramBtn_ItemData> ProgramBtnDataArr = TArray<FMO_ProgramBtn_ItemData>();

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

class UMissionCom_ConfirmBtn : UUserWidget
{
    UPROPERTY(BindWidget)
    private UDynamicEntryBox ListButton;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtProgram;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimPress;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;
    
    private FMO_ConfirmBtnData Data;

    UPROPERTY(EditAnywhere, Category="Config")
	TObjectPtr<UAkAudioEvent> CorrectAudio;

    void SetData(const FMO_ConfirmBtnData& InData)
    {
        Data = InData;

        ViewUtil::SetActive(TxtProgram, !InData.TxtProgram.IsEmpty());
        ViewUtil::SetActive(ListButton, InData.ProgramBtnDataArr.Num() > 0);

        TxtProgram.SetText(NeonL10N::GetCodeText(InData.TxtProgram.ToString()));
        
        ClearListButton();
        CreateListButton(InData.ProgramBtnDataArr);
        
        PlayAnimBy(InData.AnimType);
    }

    void SetProgressData(const FMO_ProgressData& InData)
    {
        FMO_ConfirmBtnData CBData = FMO_ConfirmBtnData();
        CBData.AnimType = InData.AnimType;
        CBData.ProgramBtnDataArr = InData.ProgramBtnDataArr;
        CBData.TxtProgram = InData.TxtProgram;

        SetData(CBData);
    }

    const FMO_ConfirmBtnData& GetData()
    {
        return Data;
    } 

    void PlayAnimBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            PlayAnimation(AnimStart);
        else if(InType == EMO_ProgressAnimType::Press)
            PlayAnimation(AnimPress);
        else if(InType == EMO_ProgressAnimType::Out)
            PlayAnimation(AnimOut);
        
    }

    void BindToAnimFinishedBy(const EMO_ProgressAnimType& InType,  FWidgetAnimationDynamicEvent InDelegate)
    {
        if(InType == EMO_ProgressAnimType::Start)
            BindToAnimationFinished(AnimStart, InDelegate);
        else if(InType == EMO_ProgressAnimType::Press)
            BindToAnimationFinished(AnimPress, InDelegate);
        else if(InType == EMO_ProgressAnimType::Out)
            BindToAnimationFinished(AnimOut, InDelegate);
    }

    void UnbindAllFromAnimFinishedBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            UnbindAllFromAnimationFinished(AnimStart);
        else if(InType == EMO_ProgressAnimType::Press)
            UnbindAllFromAnimationFinished(AnimPress);
        else if(InType == EMO_ProgressAnimType::Out)
            UnbindAllFromAnimationFinished(AnimOut);
    }

    /** 有按键按下 */
    bool KeyPress(const FGameplayTag& InputTag, bool InAutoOut = false)
    {
        if(Data.HasInputTag(InputTag))
        {
            if(IsValid(CorrectAudio.Get()))
                AkGameplay::PostEvent(CorrectAudio.Get(), nullptr, 0);
            
            if(InAutoOut)
            {
                FWidgetAnimationDynamicEvent Delegate;
                Delegate.BindUFunction(this, n"OnConfirmBtnPressFinishHandle");
                BindToAnimFinishedBy(EMO_ProgressAnimType::Press, Delegate);
            }
            PlayAnimBy(EMO_ProgressAnimType::Press);
            PlayAnimPress(InputTag);
            return true;
        }
        return false;
    }

    UFUNCTION()
    protected void OnConfirmBtnPressFinishHandle()
    {
        UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Press);
        PlayAnimBy(EMO_ProgressAnimType::Out);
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

    UWidgetAnimation GetAnimationBy(const EMO_ProgressAnimType& InType)
    {
        if(InType == EMO_ProgressAnimType::Start)
            return AnimStart;
        else if(InType == EMO_ProgressAnimType::Press)
            return AnimPress;
        else if(InType == EMO_ProgressAnimType::Out)
            return AnimOut;
        return nullptr;
    }
}