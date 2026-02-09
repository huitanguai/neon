UCLASS()
class AEvacInteraction_AS : AInteractDeviceCompatibleBase_AS
{
    private bool bCheckPlayerNum = true;
    private UEvacInteractionPanel EvacUIPanel;

    UPROPERTY(Category = "Evac")
	private FText ChackActiveText;

    UPROPERTY(Category = "Evac")
	private int32 ChackActivePlayerNum = 4;

    FGameplayMessageListenerHandle ActivePlayerHandle;

    UPROPERTY(EditAnywhere,DisplayName = "雷达点亮范围",Meta = (ToolTip = "单位：米"))
    double RadarRadius = 100.f;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();

        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/Ambient/SpotSound/se_ss_machineloop_2.se_ss_machineloop_2"));
        AkGameplay::PostEvent(Event, this, 0);

        ActivePlayerHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_GetActivePlayer,this,n"BackActivePlayer",FTaskActivePlayerData());
    }

    UFUNCTION(BlueprintOverride, Meta = (NoSuperCall))
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        UGameplayMessageSubsystem::Get().UnregisterListener(ActivePlayerHandle);
    }

    void OnDataAssetCfgLoaded(UObject LoadedObject) override
    {
        Super::OnDataAssetCfgLoaded(LoadedObject);
        UEvacInteractDeviceConfig Cfg = Cast<UEvacInteractDeviceConfig>(LoadedObject);
        if(IsValid(Cfg))
        {
            bCheckPlayerNum = Cfg.bCheckPlayerNum;
            EvacUIPanel = Cast<UEvacInteractionPanel>(UIPanel);
            if(IsValid(EvacUIPanel))
            {
                EvacUIPanel.SetVisibility(ESlateVisibility::Collapsed);
                ViewUtil::SetActive(EvacUIPanel.CheckPlayerClip,false);
                EvacUIPanel.EvacRowName = Cfg.EvacRowName;
            }
                
        }
    }

    UFUNCTION()
    void BackActivePlayer(FGameplayTag GameTag,FTaskActivePlayerData TaskActivePlayerData)
    {
        Log(f"EvacInteractionST::BackActivePlayer{TaskActivePlayerData.CurNum}/{TaskActivePlayerData.TotalNum}");

        int32 TotalNum = Math::Min(TaskActivePlayerData.TotalNum,ChackActivePlayerNum);
        int32 CurNum = TaskActivePlayerData.CurNum;

        //TODO: ZLY 
		TaskStateTreeType::UTaskData_ST TaskDataTemp_ST = UTaskDataProvider::Get().GetTaskData(GetOuterLevelInstanceOwnerTaskActorGuid());
        if(!IsValid(TaskDataTemp_ST) || TaskDataTemp_ST.TaskId != TaskActivePlayerData.TaskId)
            return;


        if(bCheckPlayerNum && TaskDataTemp_ST.TaskId == 1004 && CurNum < TotalNum)
        {//人数不足
            UIPanel.StartBy(0);
            ViewUtil::SetActive(EvacUIPanel.CheckPlayerClip,true);
            FText Msg = FText::Format(ChackActiveText,FText::FromString(String::Conv_IntToString(CurNum)),FText::FromString(String::Conv_IntToString(TotalNum)));
            EvacUIPanel.SetMsgText(Msg);
        }else
        {//人数充足
            if(UIPanel.CurrentStep != 1)
            {
                UIPanel.StartBy(1);
            }
        }

        
    }



    void ReceiveMessage(FName Message) override
    {
        Super::ReceiveMessage(Message);
        if(Message == InteractDeviceMessage::OpenUIMsg)
        {
            ViewUtil::SetActive(EvacUIPanel.CheckPlayerClip,false);
			//TODO:ZLY
            TaskStateTreeType::UTaskData_ST TaskDataTemp_ST = UTaskDataProvider::Get().GetTaskDataRef(GetOuterLevelInstanceOwnerTaskActorGuid());
			UGameTaskComponent_ST TaskComponentST = TaskUtil_ST::GetTaskComponent();
            if(UGameTaskComponent_ST != nullptr && TaskDataTemp_ST != nullptr)
            {
                TaskComponentST.GetPlayerNum_Server(this.GetActorLocation(),60,TaskDataTemp_ST.TaskId);
            }
            else
            {
                Error("EvacInteractionST::DeviceReceiveMessage TaskComponentST or TaskData is null");
            }
        }
    }

	void OnInteractStepChange(FGameplayTag InTag, FStepChangeParam InData) override
	{
		Super::OnInteractStepChange(InTag, InData);
		
		if(InData.Step == 1)
		{
		}
	}

   UFUNCTION(BlueprintOverride)
   void ResetDeviceToState1()
   {
        Super::ResetDeviceToState1();
        ResetControl();
        SetUIActive(false);
        ResetInteractState();
   }

}