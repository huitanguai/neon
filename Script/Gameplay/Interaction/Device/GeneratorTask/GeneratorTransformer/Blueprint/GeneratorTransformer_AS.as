UCLASS()
class AGeneratorTransformer_AS : AInteractDeviceBase_AS
{
	//#region REGION Component
	UPROPERTY(DefaultComponent, EditAnywhere, Attach = SceneRoot)
    USkeletalMeshComponent AnimMesh;
	UPROPERTY(DefaultComponent, EditAnywhere, Attach = SceneRoot)
    USkeletalMeshComponent UIAnimMesh;
    UPROPERTY(DefaultComponent)
    UBoxComponent Box;
    UPROPERTY(DefaultComponent, Attach=MeshScene)
    UStaticMeshComponent MeshComp1;
    UPROPERTY(DefaultComponent, Attach=MeshScene)
    UStaticMeshComponent MeshComp2;
    /** 交互UI组件 */
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent DeviceWidget;
	UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent GameWidget;
	UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent TipsWidget;
	UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent KeyWidget;
	//#endregion REGION Component

	UPROPERTY(BlueprintReadOnly, Replicated, ReplicatedUsing = OnRep_SelectIndexs)
	TArray<int32> SelectIndexs;
	UPROPERTY(BlueprintReadOnly, Replicated, ReplicatedUsing = OnRep_PointerStartPos)
	int32 PointerStartPos;
	UPROPERTY(BlueprintReadOnly, Replicated, ReplicatedUsing = OnRep_bIsRandomFinish)
	bool bIsRandomFinish = false;

	UGeneratorTransformerConfig DeviceCfg;
	UMissionCom_ProgramBtn_Item UITriPanel = nullptr;
	URepairPowerStation_Transformer UIGamePanel = nullptr;
    UMissionCom_Progress UIDevicePanel = nullptr;
    UMissionCom_Tips UITipsPanel = nullptr;
	int32 DeviceTaskStep;
	UGeneratorTransformer_ABP DeviceAninInstance;
	UGeneratorTransformer_ABP UIAninInstance;

	//计时器
	float ActiveTimer;
	bool bIsInTask = false;
	bool bInFullActive = false;
	bool bReset = false;
    bool bIsFirst = false;

	TaskStateTreeType::UTaskTarget_ST TaskNode_ST;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Super::BeginPlay();
		//设备UI数据初始化
        InitUI();
        InitData();
        InitAnimEvent();
		if(HasAuthority())return;
		DeviceAninInstance = Cast<UGeneratorTransformer_ABP>(AnimMesh.GetAnimInstance());
		UIAninInstance = Cast<UGeneratorTransformer_ABP>(UIAnimMesh.GetAnimInstance());
	}

	UFUNCTION()
	void OnRep_SelectIndexs()
	{
		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::OnRep_SelectIndexs Net:{GetWorld().GetNetMode()}");
		UIGamePanel.SetCorrectIndex(SelectIndexs);
	}

	UFUNCTION()
	void OnRep_PointerStartPos()
	{
		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::OnRep_PointerStartPos Net:{GetWorld().GetNetMode()}");
		UIGamePanel.SetCorrectAngle(PointerStartPos);
	}

	UFUNCTION()
	void OnRep_bIsRandomFinish()
	{
	}

	UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
		Super::OnStateChanged();
		switch(GetTaskItemState())
		{
			case ETaskItemState::State1:
			{

			}
			break;
			case ETaskItemState::State2:
			{
				ResetUI();
				TaskStateTreeType::UTaskTarget_ST CurrentStepTaskData = GetActiveSubTask();
				DeviceCfg.UIData[0].StepData.CurProgressNum = 0;
				DeviceCfg.UIData[0].StepData.TotalProgressNum = 0;
				UIDevicePanel.SetData(DeviceCfg.UIData[0].StepData);
			}
			break;
			case ETaskItemState::State3:
			{
			}
			break;
			case ETaskItemState::State4:
			{//充能
				//开启倒计时[仅表现]
				if(HasAuthority() || bInFullActive) return;
				ActiveTimer = DeviceCfg.ActiveTime;
				UIGamePanel.GoFull();
				bInFullActive = true;
			}
			break;
			case ETaskItemState::State5:
			{
				if(Neon::IsClientOrStandalone(this))
				{
					bReset = true;
					//UIGamePanel.GoFull();
					auto TimerHandle = System::SetTimer(this, "OnTaskGameFinish", 3, false);
				}
			}
			break;
			case ETaskItemState::State6:
			break;
			case ETaskItemState::State7:
			break;
			case ETaskItemState::State8:
			break;
			default:
			break;
		}
	}


	UFUNCTION(BlueprintOverride)
	void BindEvent()
	{
		Super::BindEvent();
        FGameplayMessageListenerHandle InteractEvent3 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Task_TaskInfoChange,this,n"OnReciveTaskInfoChangeTag",FTaskMessageStruct());
        HandleList.Add(InteractEvent3);
	}

	UFUNCTION()
    void OnReciveTaskInfoChangeTag(FGameplayTag GameTag,FTaskMessageStruct InStruct)
	{
		if(!bIsInTask) return;
	}



	//UI游戏成功
	void GameSuccess()
	{
		UIGamePanel.PlayAnimBy(EMO_ProgressAnimType::Refresh);
		if(!bInFullActive)
		{
			UIGamePanel.GoFull();
		}
		TipsWidget.SetHiddenInGame(false);
		ViewUtil::SetActive(UITipsPanel, true);
		UITipsPanel.PlayAnimBy(EMO_ProgressAnimType::Start, true, "Device_Transform_TipsT");
		DeactiveDevice(true, false);
		AkGameplay::PostEvent(DeviceCfg.RightSound, this, 0);
		DeviceAninInstance.bIsGameSuccess = true;
		System::SetTimer(this, "PlayDeviceActive", 2,false);
	}

	UFUNCTION()
	void PlayDeviceActive()
	{
		AkGameplay::PostEvent(DeviceCfg.ActiveSound, this, 0);
		DeactiveDevice(false, true);
	}

	//UI游戏失败
	void GameFail()
	{
		UIGamePanel.PlayAnimBy(EMO_ProgressAnimType::Press);
		TipsWidget.SetHiddenInGame(false);
		ViewUtil::SetActive(UITipsPanel, true);
		UITipsPanel.PlayAnimBy(EMO_ProgressAnimType::Start, false, "Device_Transform_TipsF");
		AkGameplay::PostEvent(DeviceCfg.ErrorSound, this, 0);
		//DeviceAninInstance.bIsGameSuccess = true;
	}

	//重置
	void ResetUI()
	{
		bInFullActive = false;
		bIsInTask = true;
		bReset = true;
		ActiveTimer = -1;
		UIGamePanel.GoEmpty();
		UIGamePanel.ResetGame();
		UITipsPanel.PlayAnimEnd(true);
		if(!HasAuthority() && DeviceAninInstance.bIsGameSuccess)
		{
			DeviceAninInstance.bIsGameSuccess = false;
		}
	}

	UFUNCTION()
	void OnTaskGameFinish()
	{
		UIGamePanel.PlayAnimBy(EMO_ProgressAnimType::Out);
		UIDevicePanel.PlayAnimBy(EMO_ProgressAnimType::Out);
		TipsWidget.SetHiddenInGame(true);
		UIAninInstance.bIsGameSuccess = false;
	}
	/************************************蒙太奇GA************************************/
	UPROPERTY(BlueprintReadWrite)
    TSubclassOf<UGameplayAbility> MontageAbility;
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_TestAbilityHandle)
    FGameplayAbilitySpecHandle MontageAbilityHandle;
	UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_bIsUse)
    bool bIsUse = false;

    UFUNCTION()
    void OnRep_TestAbilityHandle()
    {

    }

	UFUNCTION()
	void OnRep_bIsUse()
	{
		if(Neon::IsDedicatedServerOrStandalone(this)) return;
		if(bIsUse)
		{
			UIGamePanel.bPlayerActive = true;
			DeviceAninInstance.CurrentPlayer = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(TriggerData.InteractPlayerUID);
			DeviceAninInstance.bNeedAdd = true;
			if(DeviceTaskStep == 0)
        	{
				if(bIsFirst) return;
				bIsFirst = true;
				UIAninInstance.bIsGameSuccess = true;
				auto TimerHandle = System::SetTimer(this, "OnGameOpenAnimFinish", 1.0f, false);
        	}
		}
	}

	FVector GetIdleMontageWorldLocation(FVector MontagePosition)
	{
		FVector SocketWorldLocation  = AnimMesh.GetSocketLocation(n"HoldSocket");
		//System::DrawDebugSphere(SocketWorldLocation,20,24,FLinearColor::Green, 60);
		FTransform ActorTransform = this.GetActorTransform();
		FVector SocketLocalLocation = ActorTransform.InverseTransformPosition(SocketWorldLocation);
		SocketLocalLocation.Z = 100;

		//System::DrawDebugSphere(ActorTransform.TransformPosition(SocketLocalLocation + MontagePosition),20,24,FLinearColor::Green, 60);

		return ActorTransform.TransformPosition(SocketLocalLocation + MontagePosition);
	}

	UFUNCTION(BlueprintCallable)
	void StartDeviceInteract()
	{
		if(Neon::IsDedicatedServerOrStandalone(this))
		{
			if(!bIsUse && (GetTaskItemState()==ETaskItemState::State2 || GetTaskItemState()==ETaskItemState::State4))
			{
				bIsUse = true;
				OnRep_bIsUse();
			}
			return;
		}
	}

	UFUNCTION(BlueprintCallable)
	void OnResetDeciveAnimFinish()
	{
		bIsInTask = true;
	}

	UFUNCTION(BlueprintCallable)
	void OnDeciveIKEnd()
	{
		if(HasAuthority())return;
		DeviceAninInstance.bIsGameSuccess = true;
		DeviceAninInstance.bNeedAdd = false;
	}
	

	/************************************小游戏************************************/
	void OnDeviceBeginInteract() override
    {
        Super::OnDeviceBeginInteract();
        if(HasAuthority())
		{//给角色赋予对于的蒙太奇GA
			ALyraCharacter Player = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(TriggerData.InteractPlayerUID);
            if(!IsValid(Player)) return;
            UAbilitySystemComponent ASC = UAbilitySystemComponent::Get(Player);
            if (!IsValid(ASC)) return;
            FGameplayAbilitySpec SlashSpec = FGameplayAbilitySpec(MontageAbility, 1, -1, this);
            MontageAbilityHandle = ASC.GiveAbility(SlashSpec);
			return;
		}
		// UIGamePanel.bPlayerActive = true;
		// if(DeviceTaskStep == 0)
        // {
		// 	if(bIsFirst) return;
		// 	bIsFirst = true;
		// 	UIAninInstance.bIsGameSuccess = true;
		// 	auto TimerHandle = System::SetTimer(this, "OnGameOpenAnimFinish", 1.0f, false);
        // }
    }

	void OnDeviceEndInteract() override
	{
		Super::OnDeviceEndInteract();
		if(HasAuthority())
		{
			bIsUse = false;
			ALyraCharacter Player = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(TriggerData.InteractPlayerUID);
            if(!IsValid(Player)) return;
            UAbilitySystemComponent ASC = UAbilitySystemComponent::Get(Player);
            if (!IsValid(ASC)) return;
            ASC.ClearAbility(MontageAbilityHandle);
			return;
		}
		UIGamePanel.bPlayerActive = false;
		DeviceAninInstance.bNeedAdd = false;
		ALyraCharacter Player = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(TriggerData.InteractPlayerUID);
	}

	UFUNCTION()
	void OnGameOpenAnimFinish()
	{
		UIDevicePanel.PlayAnimBy(EMO_ProgressAnimType::Start);
		UIGamePanel.PlayAnimBy(EMO_ProgressAnimType::Start);
		DeviceWidget.SetHiddenInGame(false);
		ViewUtil::SetActive(UIDevicePanel, true);
		GameWidget.SetHiddenInGame(false);
		ViewUtil::SetActive(UIGamePanel, true);
	}

	void Input_InteractDevicePressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
	{
		Super::Input_InteractDevicePressed(InputActionInstance, InputTag);
		if(!bIsInTask) return;
		FInteractDeviceData SendData;
		SendData.IntArr.Add(0);
		SendData.IntArr.Add(0);
		SendData.IntArr.Add(0);
		if(InputTag == DeviceCfg.PlayTag)
		{
			int32 OutPut = UIGamePanel.KeyPress(InputTag);
			if(OutPut == 1)
			{//正确
				GameSuccess();
				UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
				if(IsValid(InteractComp) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
				{
					InteractComp.GetPlayerInputEvent_Client(TriggerData.InteractPlayerUID,GameplayTags::InputTag_Interact_Device_A,this);
				}
			}
			else if(OutPut == 0)
			{//错误
				GameFail();
				UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
				if(IsValid(InteractComp) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
				{
					InteractComp.GetPlayerInputEvent_Client(TriggerData.InteractPlayerUID,GameplayTags::InputTag_Interact_Device_S,this);
				}
			}
			bIsInTask = false;
			SendData.IntArr[0] = OutPut;
			SendData.IntArr[1] = Math::FloorToInt(UIGamePanel.GetCurAngle());
			SendData.IntArr[2] = UIGamePanel.GetCurDir() ? 1 : 0;
		}
		else if(InputTag == DeviceCfg.ResetTag)
		{//重置逻辑
			ResetUI();
		}
        SendData.TagArr.Add(InputTag);
        InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);
	}

	void ReceiveData(FInteractDeviceData InData) override
	{
		Super::ReceiveData(InData);
		if(HasAuthority()) return;
		if(!InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
		{
			if(InData.TagArr[0] == DeviceCfg.PlayTag)
			{
				int32 OutPut = InData.IntArr[0];
				if(OutPut == 1)
				{//正确
					UIGamePanel.StopRun(true, InData.IntArr[1], InData.IntArr[2] == 1 ? true : false);
					GameSuccess();
				}
				else if(OutPut == 0)
				{//错误
					UIGamePanel.StopRun(true, InData.IntArr[1], InData.IntArr[2] == 1 ? true : false);
					GameFail();
				}
			}
			else if(InData.TagArr[0] == DeviceCfg.ResetTag)
			{//重置逻辑
				ResetUI();
			}
		}
	}

	UFUNCTION()
	void OnGameSuccess()
	{
		ActiveTimer = ActiveTimer - 0.5f;
		if(ActiveTimer >= 0 && (!bReset))
		{
			UIGamePanel.UpdataProgressBar(ActiveTimer / DeviceCfg.ActiveTime);
			UIGamePanel.UpdateColor();
			auto TimerHandle = System::SetTimer(this, "OnGameSuccess", 0.5f, false);
		}
	}

	//获取目前激活的子任务
    TaskStateTreeType::UTaskTarget_ST GetActiveSubTask()
    {
        for(auto st: GetStTaskData().TargetDatas)
        {
            if(st.TargetState == TaskStateTreeType::ETaskTargetState::Active)
            {
                return st;
            }
        }
        return nullptr;
    }

    void InitUI()
    {
        GameWidget.SetHiddenInGame(true);
        DeviceWidget.SetHiddenInGame(true);
        TipsWidget.SetHiddenInGame(true);
		KeyWidget.SetHiddenInGame(true);
        ViewUtil::SetActive(GameWidget.GetWidget(), true);
        ViewUtil::SetActive(DeviceWidget.GetWidget(), true);
        ViewUtil::SetActive(TipsWidget.GetWidget(), true);
		ViewUtil::SetActive(KeyWidget.GetWidget(), true);
        //设备显示初始化
		UITriPanel = Cast<UMissionCom_ProgramBtn_Item>(KeyWidget.GetWidget());
        UIGamePanel = Cast<URepairPowerStation_Transformer>(GameWidget.GetWidget());
        UIDevicePanel = Cast<UMissionCom_Progress>(DeviceWidget.GetWidget());
        UITipsPanel = Cast<UMissionCom_Tips>(TipsWidget.GetWidget());
    }

    void InitData()
    {
		DeviceTaskStep = 0;
        //设备配置初始化
        FInteractDeviceConfig Cfg = InteractDeviceUtil::GetDeviceConfig(InteractDeviceConfigID);
        if(!Cfg.DeviceConfig.IsNull() && Cfg.DeviceConfig.IsPending())
        {
            Cfg.DeviceConfig.LoadAsync(FOnSoftObjectLoaded(this, n"OnDataAssetCfgLoaded"));
        }
        else if(!Cfg.DeviceConfig.IsNull() && !Cfg.DeviceConfig.IsPending())
        {
            OnDataAssetCfgLoaded(Cfg.DeviceConfig.Get());
        }
    }

    UFUNCTION()
    void OnDataAssetCfgLoaded(UObject LoadedObject)
    {
		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::OnDataAssetCfgLoaded Net:{GetWorld().GetNetMode()}");
        DeviceCfg = Cast<UGeneratorTransformerConfig>(LoadedObject);
		//随机逻辑
		if(HasAuthority())
		{//随机初始化
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::OnDataAssetCfgLoaded-Random Net:{GetWorld().GetNetMode()}");
			TArray<int32> array;
			for(int32 i = 0; i < DeviceCfg.IconCount; i++)
			{
				int32 res = Math::RandRange(1,9);
				if(!array.Contains(res))
				{
					array.Add(res);
				}
			}
			SelectIndexs = array;
			//bIsRandomFinish = true;
			if(DeviceCfg.PtrPoisition >= 0)
			{
				PointerStartPos = DeviceCfg.PtrPoisition;
			}
			else
			{
				PointerStartPos = Math::RandRange(0,322);
			}
		}
		else
		{
			UIGamePanel.DeviceCfg = DeviceCfg;
			UITriPanel.SetKeyIcon(DeviceCfg.PlayTag);
		}
    }

    void InitAnimEvent()
    {
        //设备代理绑定
        ////运行界面
        FWidgetAnimationDynamicEvent DevicePanelStartAnim;
        DevicePanelStartAnim.BindUFunction(this, n"OnDevicePanelStartAnimFinish");
        FWidgetAnimationDynamicEvent DevicePanelRefreshAnim;
        DevicePanelRefreshAnim.BindUFunction(this, n"OnDevicePanelRefreshAnimFinish");
        FWidgetAnimationDynamicEvent DevicePanelPressAnim;
        DevicePanelPressAnim.BindUFunction(this, n"OnDevicePanelPressAnimFinish");
        FWidgetAnimationDynamicEvent DevicePanelOutAnim;
        DevicePanelOutAnim.BindUFunction(this, n"OnDevicePanelOutAnimFinish");
		if(IsValid(UIDevicePanel))
		{
			UIDevicePanel.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, DevicePanelStartAnim);
			UIDevicePanel.BindToAnimFinishedBy(EMO_ProgressAnimType::Refresh, DevicePanelRefreshAnim);
			UIDevicePanel.BindToAnimFinishedBy(EMO_ProgressAnimType::Press, DevicePanelPressAnim);
			UIDevicePanel.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, DevicePanelOutAnim);
		}
        ////游戏界面
		if(IsValid(UIGamePanel))
		{
			UIGamePanel.OnBarFinish.BindUFunction(this,n"OnBarFinish");
			UIGamePanel.GoEmpty();
		}
		//UIGamePanel.DeviceCfg = DeviceCfg;
		FWidgetAnimationDynamicEvent ErrorAnimFinish;
        ErrorAnimFinish.BindUFunction(this, n"OnErrorAnimFinish");
		if(IsValid(UITipsPanel))
		{
			UITipsPanel.BindToAnimFinishedBy(EMO_ProgressAnimType::Refresh, ErrorAnimFinish);
		}
		//UIGamePanel.BindToAnimFinishedBy(EMO_ProgressAnimType::Press, ErrorAnimFinish);
    }

	UFUNCTION()
	void OnBarFinish(bool bIsFull)
	{
		if(bIsFull)
		{
			bReset = false;
			auto TimerHandle = System::SetTimer(this, "OnGameSuccess", 0.05f, false);
			// 通知服务器结束交互
			// if(!InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld())) return;
			// UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
			// if(IsValid(InteractComp) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
			// {
			// 	InteractComp.TryEndInteract_Server(this, TriggerData.InteractPlayerUID);
			// }
		}
	}

	UFUNCTION()
	void OnErrorAnimFinish()
	{
		DeviceAninInstance.bIsGameSuccess = false;
		UIGamePanel.OnErrorAnimFinish();
		UITipsPanel.PlayAnimEnd();
	}

	UFUNCTION()
	void OnDevicePanelStartAnimFinish()
	{
		bIsInTask = true;
	}

	UFUNCTION()
	void OnDevicePanelRefreshAnimFinish()
	{
		
	}

	UFUNCTION()
	void OnDevicePanelPressAnimFinish()
	{
		
	}

	UFUNCTION()
	void OnDevicePanelOutAnimFinish()
	{
		
	}

	void StartInteract() override
	{
		Super::StartInteract();
		if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
		{
			KeyWidget.SetHiddenInGame(false);
		}
	}

	void EndInteract() override
	{
		Super::EndInteract();
		if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
		{
			KeyWidget.SetHiddenInGame(true);
		}
	}
}