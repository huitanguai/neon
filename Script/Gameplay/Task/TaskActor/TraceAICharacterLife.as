// 当怪物出生或死亡时，接收消息
UCLASS()
class ATraceAICharacterLifeBase_AS : ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent DefaultSceneRoot;

    FLyraLocationActorBaseParam DeadInfo;

    TArray<FGameplayMessageListenerHandle> HandleList;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        // 怪物生成/注销监听，怪物不一定是因为死亡而注销的，可能没有死亡直接被回收，所以注销也需要监听
        UNeonAIManager AIManager = UNeonAIManager::Get();
        if (IsValid(AIManager))
        {
            AIManager.OnCharacterRegisterToManager.AddUFunction(this, n"OnAICharacterBorn");
            AIManager.OnCharacterUnregisterFromManager.AddUFunction(this, n"OnAICharacterUnregister");
        }

        // 怪物死亡监听（被击杀）
        UGameplayMessageSubsystem Subsystem = UGameplayMessageSubsystem::Get();
        if(IsValid(Subsystem))
        {
            HandleList.Add(Subsystem.RegisterListener(GameplayTags::Event_Task_KillMonster, this, n"OnAICharacterDead", DeadInfo));
        }
    }

    UFUNCTION()
    void OnAICharacterBorn(ANeonCharacterBase Character)
    {
        Log(n"LogStateTree", "ATraceAICharacterLifeBase_AS::OnTraceAICharacterLife");
        if (IsValid(Character))
        {
            OnAICharacterBornImpl(Character);
        }
    }

    UFUNCTION()
    void OnAICharacterBornImpl(ANeonCharacterBase Character)
    {
        // 在子类中按需重写此方法
    }

    UFUNCTION()
    void OnAICharacterDead(FGameplayTag InGameplayTag, FLyraLocationActorBaseParam InMsg)
    {
        Log(n"LogStateTree", "ATraceAICharacterLifeBase_AS::OnAICharacterDead");
        if (InMsg.ActorTarget != nullptr)
        {
            OnAICharacterDeadImpl(InMsg);
        }
    }

    UFUNCTION()
    void OnAICharacterDeadImpl(FLyraLocationActorBaseParam InMsg)
    {
        // 在子类中按需重写此方法
    }

    UFUNCTION()
    void OnAICharacterUnregister(ANeonCharacterBase Character)
    {
        Log(n"LogStateTree", "ATraceAICharacterLifeBase_AS::OnAICharacterUnregister");
        if (IsValid(Character))
        {
            OnAICharacterUnregisterImpl(Character);
        }
    }

    UFUNCTION()
    void OnAICharacterUnregisterImpl(ANeonCharacterBase Character)
    {
        // 在子类中按需重写此方法
    }
    
    UFUNCTION()
    void UnregisterListener()
    {
        for(auto Handle : HandleList)
        {
            UGameplayMessageSubsystem::Get().UnregisterListener(Handle);
        }
        HandleList.Empty();
        UNeonAIManager AIManager = UNeonAIManager::Get();
        if (IsValid(AIManager))
        {
            AIManager.OnCharacterRegisterToManager.Unbind(this, n"OnAICharacterBorn");
            AIManager.OnCharacterUnregisterFromManager.Unbind(this, n"OnAICharacterUnregister");
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        UnregisterListener();
    }
}