//炮
class ATaskCannon : ATaskCannonBase
{

    bool bIsNetClent;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsNetClent = Neon::ActorIsNetModeClient(this);
    }

    UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
        ETaskItemState CurSate = GetTaskItemState();
        if(!bIsNetClent)
        {
            Log(n"LogStateTree", "ACannonBase::OnStateChanged");
            FTaskMessageStruct SendStruct;
            SendStruct.ItemActorId = this.ActorId;
            SendStruct.TaskActorId = this.GetOuterLevelInstanceOwnerTaskActorGuid();
            switch(CurSate)
            {
                case ETaskItemState::State1://任务未初始化
                    this.SetTurretActive(false);
                    break;
                case ETaskItemState::State2://损坏
                    this.SetTurretActive(false);
                    break;
                case ETaskItemState::State3://正常
                    this.SetTurretActive(true);
                    UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Item_TaskCannon,SendStruct);
                    break;
                default :
                    Warning(n"LogStateTree", "ATaskCannon::OnStateChanged : unknown state!");
                    break;
            }
        }
		
	}


    

}