//ABP_CollectItem
class ACollectItem_ST : ANeonTaskItemActorBase
{
    
    UPROPERTY(BlueprintReadOnly,Replicated)
    bool bHasGet = false;

    UPROPERTY(BlueprintReadOnly,Replicated)
    int64 OwnerPlayer;

    
    bool bIsInClient;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsInClient = Neon::IsClientOrStandalone(this);
        if(bIsInClient)
        {
            FTaskMessageStruct SendStruct;
            SendStruct.ItemActorId = this.ActorId;
            SendStruct.TaskActorId = this.GetOuterLevelInstanceOwnerTaskActorGuid();
            UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
            if(IsValid(GPMSubSystem))
            {
                GPMSubSystem.BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Item_BuoyUpdate,SendStruct);
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {

    }

    UFUNCTION()
    void InitItem()
    {
        SetTaskItemState(ETaskItemState::State2);
    }

    UFUNCTION()
    void UnInitItem()
    {
        SetTaskItemState(ETaskItemState::State1);
    }


	UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
		Log(f"ACollectItem_ST::OnStateChanged");
		if (!HasAuthority())
		{
			return;
		}

		switch(GetTaskItemState())
		{
			case ETaskItemState::State1:// 初始化
                SetActorHiddenInGame(true);
				break;
			case ETaskItemState::State2:// 任務初始化
				OwnerPlayer = 0;
                bHasGet = false;
                SetActorHiddenInGame(false);
				break;
            case ETaskItemState::State3:// 被拾取
				bHasGet = false;
                SetActorHiddenInGame(true);
				break;
            case ETaskItemState::State4:// 已提交
				bHasGet = true;
                SetActorHiddenInGame(true);
				break;
			default :
                SetActorHiddenInGame(true);
				break;
		}
	}


   // 服务端调用
    void SetCollectItemPick(bool bM_HasGet,int64 M_PlayerUID)
    {
        Log(f"SetCollectItemPick{bM_HasGet},{M_PlayerUID}");

        int32 ErrCode = 0;
        if(bM_HasGet)
        {
            OwnerPlayer = M_PlayerUID;
            SetTaskItemState(ETaskItemState::State4);
            
        }else
        {
            OwnerPlayer = M_PlayerUID;
            if(M_PlayerUID != 0)
            {
                SetTaskItemState(ETaskItemState::State3);
            }else
            {
                SetTaskItemState(ETaskItemState::State2);
            }
        }
        

    }
}