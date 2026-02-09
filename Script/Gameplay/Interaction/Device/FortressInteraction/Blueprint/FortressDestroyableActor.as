class AFortressDestroyableActor : ANeonAISceneDestroyable
{
    FGameplayMessageListenerHandle StepChangeDH;
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        ExplosionCall.AddUFunction(this,n"OnExplosionCall");

        StepChangeDH = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Interact_Fortress_StepChange, this, n"OnFortressInteractStepChange", FTaskMessageStruct());
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        UGameplayMessageSubsystem::Get().UnregisterListener(StepChangeDH);
    }

    UFUNCTION()
    void OnExplosionCall(bool bIsExplosion)
    {
        if(HasAuthority())
        {
            FTaskMessageStruct TaskMsgParamData;
            TaskMsgParamData.TaskActorId = TaskUtil_ST::GetActorOuterLevelInstanceGUID(this);
            TaskMsgParamData.ItemActorId = ActorId;
            UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Task_KillFortressDestroyable, TaskMsgParamData);
        }
    }

    UFUNCTION()
    void OnFortressInteractStepChange(const FGameplayTag EventTag, const FTaskMessageStruct& EventData)
    {
        if(HasAuthority()) 
            return;

        if(EventData.ItemActorId != ActorId) 
            return;

        int32 Step = EventData.IntParams[0];

        if(Step == 5)
        {
            InteractDeviceUtil::SetBuoyActorUI(this, true);
        }
        else
        {
            InteractDeviceUtil::SetBuoyActorUI(this, false);
        }
    }

}

