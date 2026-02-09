/** 交互设备: 交付起爆器
  主流程:捡道具 => 靠近设备 => 提交交互 => 状态流转 => 视觉反馈
  1. 准备阶段：玩家在关卡中拾取特定道具
  2. 验证阶段：监听GameplayMessage, 当玩家拾取对应道具，设置bPlayerCanSubmit=true, CanStartInteract()可进入交互
  3. 交互阶段：玩家长按或点击交互，触发蒙太奇动画(Montage), 随后OnDeviceBeginInteract()执行
  4. 完成阶段：交互结束，通过状态机切换设备状态，并播放对应的特效和循环音效
*/
UCLASS()
class AGeneratorDelivery_AS : AInteractDeviceBase_AS
{
	UPROPERTY(DefaultComponent, EditAnywhere, Attach = SceneRoot)
    USkeletalMeshComponent AnimMesh;

	UPROPERTY(DefaultComponent,EditAnywhere,Attach = SceneRoot)
    UNiagaraComponent NSUnstableRun;

	UPROPERTY(DefaultComponent,EditAnywhere,Attach = SceneRoot)
    UNiagaraComponent NSStableRun;

	UPROPERTY(DefaultComponent,EditAnywhere)
	UDeviceGiveAbilityComponent_AS DGAC;

	UGeneratorDelivery_ABP DeviceAninInstance;

	UPROPERTY(DisplayName = "启动延时")
	float StartDelayTime = 4.5;

	UPROPERTY()
	UAnimMontage SubStartAnimMontage;

	UPROPERTY()
	UAnimMontage SubFinishAnimMontage;

	UPROPERTY(DisplayName = "拾取GA触发标签")
    FGameplayTag PickGATriggerTag;
	
	// 当前设备是否可交互[for Client]
	UPROPERTY()
    bool bPlayerCanSubmit = false;

	// 当前设备是否可交互[for Server]
	UPROPERTY()
    TMap<int64, int32> PlayerItemMap;

    TaskStateTreeType::UTaskTarget_ST TaskNode;

	UPROPERTY(BlueprintHidden)
    ATaskPickSpawnerItemActor SpawnerItemActor;

	bool bPlayerBraeak = false;

	UPROPERTY(EditAnywhere, Category="Config|Audio", meta=(DisplayName="开始运行"))
	TObjectPtr<UAkAudioEvent> StartRunAudio;

	UPROPERTY(EditAnywhere, Category="Config|Audio", meta=(DisplayName="不稳定运行"))
	TObjectPtr<UAkAudioEvent> UnSafeRunLoopAudio;
	int32 UnSafeRunAudioID = 0;

    UPROPERTY(EditAnywhere, Category="Config|Audio", meta=(DisplayName="稳定运行"))
	TObjectPtr<UAkAudioEvent> SafeRunLoopAudio;
	int32 SafeRunAudioID = 0;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Super::BeginPlay();

		DGAC.OnAbilityEnd.AddUFunction(this, n"OnPlayerSubmitFinish");
		NSUnstableRun.SetHiddenInGame(true);
		NSStableRun.SetHiddenInGame(true);
		if (HasAuthority())
		{
			return;
		} 

		DeviceAninInstance = Cast<UGeneratorDelivery_ABP>(AnimMesh.GetAnimInstance());
	}

	/** 能否进入交互流程, 重载虚函数 */
	bool CanStartInteract(int64 InPlayerUID) override
	{
		if (Neon::IsClientOrStandalone(this))
		{
			// 客户端判断逻辑
			return bPlayerCanSubmit && bTaskActive && TriggerData.bCanTrigger;
		}
		else
		{
			bool bRes = CanPlayerSubmit(InPlayerUID);
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::CanStartInteract PlayerUID:{InPlayerUID} Res:{bRes}  NetMode:{GetWorld().GetNetMode()}");
			return bRes && bTaskActive && TriggerData.bCanTrigger;
		}
	}

	/** 监听事件 */
	UFUNCTION(BlueprintOverride)
    void BindEvent()
    {
        Super::BindEvent();

        FGameplayMessageListenerHandle InteractEvent1 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Item_GetItem,this,n"OnReciveGetItemTag",TaskStateTreeType::FTaskCollectItemStruct());
        FGameplayMessageListenerHandle InteractEvent2 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Item_ResetItemDevice,this,n"OnReciveResetTag",TaskStateTreeType::FTaskCollectItemStruct());
        FGameplayMessageListenerHandle InteractEvent3 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Task_TaskInfoChange,this,n"OnReciveTaskInfoChangeTag",FTaskMessageStruct());
        HandleList.Add(InteractEvent1);
        HandleList.Add(InteractEvent2);
        HandleList.Add(InteractEvent3);
    }

	/** 玩家捡起所需道具事件回调, 修改bPlayerCanSubmit字段 */
	UFUNCTION()
    void OnReciveGetItemTag(FGameplayTag GameTag, TaskStateTreeType::FTaskCollectItemStruct InStruct)
    {
        if (HasAuthority())
		{
			return;
		} 

		// 仅在当前交互角色的主控端执行如下逻辑
        if (InStruct.PlayerUID == InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID())
        {
            if (ActorId == InStruct.ItemActorId)
            {
				// 设置标志位, 令当前设备可交互
				bPlayerCanSubmit = true;
				if (bTaskActive)
                {
                    InteractDeviceUtil::SetBuoyActorUI(this, true);
                }

				FInteractDeviceData SendData;
				SendData.IntArr.Add(1);
				SendData.IntArr.Add(InStruct.ItemActorId);
				SendData.IntArr.Add(int32(InStruct.PlayerUID >> 32));
				SendData.IntArr.Add(int32(InStruct.PlayerUID));
				// RPC: C2S
				InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);
				UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::OnReciveGetItemTag SendData:{InStruct.ItemActorId}  {InStruct.PlayerUID}  NetMode:{GetWorld().GetNetMode()}");
            }
        }
    }

	/** 玩家丢弃、死亡导致的道具掉落事件回调 */
	UFUNCTION()
    void OnReciveResetTag(FGameplayTag GameTag,TaskStateTreeType::FTaskCollectItemStruct InStruct)
    {
		// 仅在当前交互角色的主控端执行如下逻辑
        if (InStruct.PlayerUID == InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID())
        {
			if (ActorId == InStruct.ItemActorId)
            {
				// 设置标志位, 令当前设备不可交互
				bPlayerCanSubmit = false;
				InteractDeviceUtil::SetBuoyActorUI(this, false);
				FInteractDeviceData SendData;
				SendData.IntArr.Add(0);
				SendData.IntArr.Add(InStruct.ItemActorId);
				SendData.IntArr.Add(int32(InStruct.PlayerUID >> 32));
				SendData.IntArr.Add(int32(InStruct.PlayerUID));
				// RPC: C2S
				InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);  
				UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::OnReciveResetTag SendData:{InStruct.ItemActorId} PlayerUID:{InStruct.PlayerUID} {SendData.IntArr[2]} {SendData.IntArr[3]} NetMode:{GetWorld().GetNetMode()}");
			}
        }
    }

	/** C2S的回调函数, 由于交互设备无法直接从Client发RPC到Server, 因此此处借道UInteractDeviceComponent_AS组件 */
	void ReceiveData(FInteractDeviceData InData) override
	{
		Super::ReceiveData(InData);

		if (Neon::IsClientOrStandalone(this))
		{
			return;
		}

 		// 仅在DS侧执行后续逻辑
		int64 UID01 = int64(InData.IntArr[2]) << 32;
		int64 UID02 = uint32(InData.IntArr[3]);
		int64 InPlayerUID = (UID01 | UID02);

		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::ReceiveData{InData.IntArr[0]} PlayerUID:{InPlayerUID} ActorID:{InData.IntArr[1]} {InData.IntArr[2]} {InData.IntArr[3]} NetMode:{GetWorld().GetNetMode()}");
		
		if (InData.IntArr[0] == 0)
		{
			if (PlayerItemMap.Contains(InPlayerUID))
			{
				PlayerItemMap.Remove(InPlayerUID);
			}
		}
		else
		{
			if (PlayerItemMap.Contains(InPlayerUID))
			{
				PlayerItemMap.Remove(InPlayerUID);
			}
			PlayerItemMap.Add(InPlayerUID, InData.IntArr[1]);
		}
	}

	//[Server]判断是否可以交互  
	bool CanPlayerSubmit(int64 PUID)
	{
		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::CanPlayerSubmit PlayerUID:{PUID} ActorID:{ActorId} NetMode:{GetWorld().GetNetMode()}");
		if (PlayerItemMap.Contains(PUID))
		{
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::CanPlayerSubmit[HasUID] PlayerUID:{PUID} Map:{PlayerItemMap[PUID]} ActorID:{ActorId}  NetMode:{GetWorld().GetNetMode()}");
			return true;
		}

		return false;
	}

	UFUNCTION()
    void OnReciveTaskInfoChangeTag(FGameplayTag GameTag,FTaskMessageStruct InStruct)
    {
        // if(!bTaskActive) return;
        // //if(InStruct.ItemActorId != ActorId) return;
        // if(TaskNode == nullptr) return;
		// // StateTree TODO
        // if(TaskNode.TargetStateParams[0] == TaskNode.TargetStateParams[1])
        // {//自行关闭检查
        //     DeactiveDevice();
        // }
    }

	/** StateTree 提交并结束任务 */
	void FinishSubmit()
    {
		if (!InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
		{
			return;
		}

		// 以下逻辑仅在主控客户端执行
        TaskStateTreeType::FTaskCollectItemStruct Msg;
        Msg.PlayerUID = InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID();

        InteractDeviceUtil::SendEventTagToTaskStateTree(GameplayTags::Event_StateTree_Task_FinishActorInteraction, this);
		bPlayerCanSubmit = false;
        InteractDeviceUtil::SetBuoyActorUI(this, false);
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Item_SubmitItem,Msg);
        OnDeviceEndInteract();
    }

	void Input_InteractDevicePressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
	{
		Super::Input_InteractDevicePressed(InputActionInstance, InputTag);
	}

	UPROPERTY(BlueprintReadWrite)
    TSubclassOf<UGameplayAbility> MontageAbility;

	UPROPERTY(BlueprintReadOnly, NotVisible)
    FGameplayAbilitySpecHandle MontageAbilityHandle;

	UPROPERTY(BlueprintReadWrite)
    UStaticMesh SubmitMesh;

	// 同步提交道具是否成功标记位
	UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing=OnRep_bPlayerSubmitFinish)
	bool bPlayerSubmitFinish = false;

	UFUNCTION()
	void OnRep_bPlayerSubmitFinish()
	{
		if (Neon::IsDedicatedServerOrStandalone(this))
		{
			// 其实这个函数改成HasAuthority即可
		}
		else
		{
			if (bPlayerSubmitFinish)
			{
				UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::StartOnPlayerSubmitFinish  NetMode:{GetWorld().GetNetMode()}");
				if ((!bPlayerBraeak) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
				{
					UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::StartFinishSubmit  NetMode:{GetWorld().GetNetMode()}");
					FinishSubmit();

					// 通知服务器结束交互
					UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
					if (IsValid(InteractComp) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
					{
						InteractComp.TryEndInteract_Server(this, TriggerData.InteractPlayerUID);
					}
				}
			}
		}
	}

	/** 开始交互，播放开始动画 */
	void OnDeviceBeginInteract() override
	{
		Super::OnDeviceBeginInteract();

		bPlayerSubmitFinish = false;
		if (HasAuthority())
		{//给角色赋予对于的蒙太奇GA
			// ALyraCharacter Player = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(TriggerData.InteractPlayerUID);
            // if(!IsValid(Player)) return;
            // UAbilitySystemComponent ASC = UAbilitySystemComponent::Get(Player);
            // if (!IsValid(ASC)) return;
            // FGameplayAbilitySpec SlashSpec = FGameplayAbilitySpec(MontageAbility, 1, -1, this);
			// SlashSpec.SetbRemoveAfterActivation(true);
            MontageAbilityHandle = DGAC.GiveAbility(TriggerData.InteractPlayerUID, this);
			return;
		}

		// //ZLY临时处理：收枪    等3C之后合入新的动作    已解决
		// ANeonCharacterBase OwningNeonCharacter = Cast<ANeonCharacterBase>(InteractDeviceUtil::GetLocalPlayerCharacter(GetWorld()));
		// bool bIsHeroHasWeapon = true;
		// if(IsValid(OwningNeonCharacter))
		// {
		// 	bIsHeroHasWeapon = !OwningNeonCharacter.GetCurrentPlayerIsEmptyHand();
		// }
		// if(bIsHeroHasWeapon)
		// {
		// 	ULyraEquipmentManagerComponent::FindEquipmentManagerComp(InteractDeviceUtil::GetLocalPlayerCharacter(GetWorld())).RemoveActiveWeaponInst();
		// }
		
	 	
		bPlayerBraeak = false;
		UUserWidget UI = TriggerWidget.GetWidget();
        if(IsValid(UI))
        {
            ViewUtil::SetActive(UI, false);
        }  
		DeviceAninInstance.Montage_Play(SubStartAnimMontage);
		DeviceAninInstance.bIsInteract = true;
		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::OnOpenDevice  NetMode:{GetWorld().GetNetMode()}");
		//auto TimerHandle = System::SetTimer(this, "OnOpenDevice", 1.0f, false);
	}

	// UFUNCTION()
	// void OnOpenDevice()
	// {//玩家开始提交
	// 	if(bPlayerBraeak) return;
	// 	UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::OnPlayerSubmitFinish  NetMode:{GetWorld().GetNetMode()}");
	// 	ALyraCharacter LocalPlayerr = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(TriggerData.InteractPlayerUID);
	// 	const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
    //     if(nullptr == ItemGlobalGameSetting)
    //     {
    //         UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AGeneratorDelivery_AS::OnPlayerSubmitFinish ItemGlobalGameSetting Is Null!!!! NetMode:{GetWorld().GetNetMode()}");
    //         return;
    //     }
	// 	//Neon::TryActiveInteract(LocalPlayerr, ItemGlobalGameSetting.TriggerTag_Interacting_Base, EInteractType::BoxContain, 1, 0, 10003);

	// 	ALyraCharacter Player = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(TriggerData.InteractPlayerUID);
	// 	if(!IsValid(Player)) return;
	// 	UAbilitySystemComponent ASC = UAbilitySystemComponent::Get(Player);
	// 	if (!IsValid(ASC)) return;
	// 	FGameplayEventData DeviceData;
	// 	DeviceData.Instigator = this;
	// 	//ASC.SendGameplayEvent(GameplayTags::Event_StateTree_Item_SubmitItem, DeviceData);

	// 	//auto TimerHandle = System::SetTimer(this, "OnPlayerSubmitFinish", 2.2f, false);
	// }

	UFUNCTION()
	void OnPlayerSubmitFinish(bool Result)
	{
		if(Neon::IsDedicatedServerOrStandalone(this))
		{
			bPlayerSubmitFinish = true;
			OnRep_bPlayerSubmitFinish();
		}
	}

	void OnDeviceEndInteract() override
	{//结束交互，判断是否播放结束动画
		Super::OnDeviceEndInteract();
		bPlayerBraeak = true;
		if(HasAuthority())
		{
			if(!bPlayerSubmitFinish)
			{
				ALyraCharacter Player = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(TriggerData.InteractPlayerUID);
            	if(!IsValid(Player)) return;
				Neon::CancelAbilitiesByWithTag(Player, GameplayTags::AbilityTag_Hero_Action_Interact_Interactable_TaskItem_Submit);
			}
			return;
		}
		if(DeviceAninInstance.bIsInteract)
		{
			DeviceAninInstance.Montage_Play(SubFinishAnimMontage);
			DeviceAninInstance.bIsInteract = false;
		}
		PlayerEndInput();
	}

	UFUNCTION(BlueprintEvent)
	void PlayerEndInput()
	{
	}

	/** 虚函数, 状态流转 */
	UFUNCTION(BlueprintOverride, meta=(NoSuperCall))
	void OnStateChanged()
	{
		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"InteractDevice=={this.GetName()} ::OnStateChanged-{GetTaskItemState()} Net:{GetWorld().GetNetMode()}");
        Print(f"InteractDevice=={this.GetName()} ::OnStateChanged-{GetTaskItemState()} Net:{GetWorld().GetNetMode()}");
        if (DeviceStateChangeDelegate.IsBound())
        {
            DeviceStateChangeDelegate.Broadcast(this, GetTaskItemState(), ActorId);
        }

		switch (GetTaskItemState())
		{
			case ETaskItemState::State1:
			{
				bTaskActive = false;
            	ResetDeviceToState1();
			}
			break;
			case ETaskItemState::State2:
			{
				TaskData_ST = UTaskDataProvider::Get().GetTaskData(GetOuterLevelInstanceOwnerTaskActorGuid());
				bTaskActive = true;
				if(bPlayerCanSubmit)
				{
					InteractDeviceUtil::SetBuoyActorUI(this, true);
				}
			}
			break;
			case ETaskItemState::State3:
			{
				bTaskActive = false;
            	InteractDeviceUtil::SetBuoyActorUI(this, false);
			}
			break;
			case ETaskItemState::State4:
			{	
				// 不稳定运行状态
				if(IsValid(DeviceAninInstance) && !HasAuthority())
				{
					System::SetTimer(this, "DeviceStartRun", StartDelayTime, false);
				}
				else
				{
					bTaskActive = false;
				}
			}
			break;
			case ETaskItemState::State5:
			{	
				// 稳定运行状态
				if(IsValid(DeviceAninInstance) && !HasAuthority())
				{
					InteractDeviceUtil::SetBuoyActorUI(this, false);
					NSUnstableRun.SetHiddenInGame(false);
					NSUnstableRun.Activate(true);
					NSStableRun.SetHiddenInGame(false);
					NSStableRun.Activate(true);
					DeviceAninInstance.bStartReset = false;
					DeviceAninInstance.bStartRun = false;
					DeviceAninInstance.bTaskFinish = true;
					//播放音频
					Neon::StopSoundEvent(UnSafeRunAudioID);
					SafeRunAudioID = AkGameplay::PostEvent(SafeRunLoopAudio, this, 0);
				}
				else
				{
					bTaskActive = false;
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

	UFUNCTION()
	void DeviceStartRun()
	{
		DeviceAninInstance.bStartReset = false;
		DeviceAninInstance.bTaskFinish = false;
		DeviceAninInstance.bStartRun = true;
        AkGameplay::PostEvent(StartRunAudio, this, 0);

		System::SetTimer(this, "OnDeviceStartAudioCallBack", 1, false);
	}

	UFUNCTION()
	void OnDeviceStartAudioCallBack()
	{
		UnSafeRunAudioID = AkGameplay::PostEvent(UnSafeRunLoopAudio,this,0);
	}

	UFUNCTION(CallInEditor, Category = "TestAnim")
    void Running()
    {
    }

	UFUNCTION(CallInEditor, Category = "TestAnim")
    void TaskFinish()
    {
		if (IsValid(DeviceAninInstance))
		{
			NSUnstableRun.SetHiddenInGame(true);
			NSStableRun.SetHiddenInGame(false);
        	NSStableRun.Activate(true);
			DeviceAninInstance.bStartReset = false;
			DeviceAninInstance.bStartRun = false;
			DeviceAninInstance.bTaskFinish = true;
		}
    }

	UFUNCTION(CallInEditor, Category = "TestAnim")
    void Reset()
    {
		if (IsValid(DeviceAninInstance))
		{
			NSStableRun.SetHiddenInGame(true);
			NSUnstableRun.SetHiddenInGame(true);
			DeviceAninInstance.bTaskFinish = false;
			DeviceAninInstance.bStartRun = false;
			DeviceAninInstance.bStartReset = true;
		}
    }
}