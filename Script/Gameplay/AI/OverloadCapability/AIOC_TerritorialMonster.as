// 重载能力的-领地怪物共享数据
USTRUCT()
struct FTerritorialMonsterSharedData
{
    // 感知事件更新时间
    UPROPERTY()
    TMap<TSubclassOf<UAISense>, float> SenseEventUpdateTime;
};

UCLASS(Meta = (DisplayName = "Territorial Monster (领地怪物)"))
class UAIOC_TerritorialMonster_AS : UNeonAIOverloadCapabilityInstance
{
    // 限制触发事件频率，在这时间内同样的事件只能触发一次
    UPROPERTY(Category = "Config")
    float MinEventTriggeringInterval = 1.f;

    UFUNCTION(BlueprintOverride)
    void OnEnableOverloadCapability(AActor InProcessAI) const
    {
        ANeonAICharacter AICharacte = Cast<ANeonAICharacter>(InProcessAI);

        if (!IsValid(AICharacte))
        {
            return;
        }

        JoinSharedData(InProcessAI, AICharacte.GetTerritoryID().GetTagName());

        AAIController AIC = AIHelper::GetAIController(InProcessAI);

        if (!IsValid(AIC))
        {
            Warning(f"{InProcessAI.GetActorNameOrLabel()}UAIOC_TerritorialMonster_AS::OnEnableOverloadCapability AIC == nullptr");
            return;
        }

        AIC.GetAIPerceptionComponent().SetSenseEnabled(UAISense_Hearing, false);
        Log(f"{InProcessAI.GetActorNameOrLabel()}UAIOC_TerritorialMonster_AS::OnEnableOverloadCapability Exected");
    }

    UFUNCTION(BlueprintOverride)
    void OnDisableOverloadCapability(AActor InProcessAI) const
    {
        ANeonAICharacter AICharacte = Cast<ANeonAICharacter>(InProcessAI);

        if (!IsValid(AICharacte))
        {
            return;
        }

        ExitSharedData(InProcessAI, AICharacte.GetTerritoryID().GetTagName());

        AAIController AIC = AIHelper::GetAIController(InProcessAI);

        if (!IsValid(AIC))
        {
            Warning(f"{InProcessAI.GetActorNameOrLabel()}UAIOC_TerritorialMonster_AS::OnDisableOverloadCapability AIC == nullptr");
            return;
        }

        if (!AIC.GetAIPerceptionComponent().IsSenseEnabled(UAISense_Hearing))
        {
            AIC.GetAIPerceptionComponent().SetSenseEnabled(UAISense_Hearing, true);
        }

        Log(f"{InProcessAI.GetActorNameOrLabel()}UAIOC_TerritorialMonster_AS::OnDisableOverloadCapability Exected");
    }

    UFUNCTION(BlueprintOverride)
    void OnSyncPerception(AActor InProcessAI, const FActorPerceptionUpdateInfo&in UpdateInfo) const
    {
        ANeonAICharacter AICharacte = Cast<ANeonAICharacter>(InProcessAI);

        if (!IsValid(AICharacte))
        {
            return;
        }

        auto _World = FAngelscriptGameThreadScopeWorldContext(AICharacte.GetWorld());

        FInstancedStruct SharedDataStruct = GetSharedData(AICharacte, AICharacte.GetTerritoryID().GetTagName());

        FTerritorialMonsterSharedData& SharedData = SharedDataStruct.GetMutable(FTerritorialMonsterSharedData);

        bool bCanHanlde = false;
        TSubclassOf<UAISense> CurrentAISense = UAIPerceptionSystem::GetSenseClassForStimulus(UpdateInfo.Stimulus);
        float& EventTimeRef = SharedData.SenseEventUpdateTime.FindOrAdd(CurrentAISense);

        // 限定触发事件的频率
        if (EventTimeRef == 0.f || (AICharacte.GetWorld().GetTimeSeconds() - EventTimeRef > MinEventTriggeringInterval) )
        {
            bCanHanlde = true;
        }

        if (!bCanHanlde)
        {
            return;
        }

        Log(f"{InProcessAI.GetActorNameOrLabel()}UAIOC_TerritorialMonster_AS::OnSyncPerception");

        // 存储触发事件时间
        EventTimeRef = AICharacte.GetWorld().GetTimeSeconds();
        SetSharedData(AICharacte, AICharacte.GetTerritoryID().GetTagName(), SharedDataStruct);

        UNeonAITerritorySubsystem AITerritorySubSystem = UNeonAITerritorySubsystem::GetAITerritorySubsystem(InProcessAI.GetWorld());

        if (!IsValid(AITerritorySubSystem))
        {
            return;
        }

        // UAISense DefaultObject = CurrentAISense.GetDefaultObject();
        // if (IsValid(DefaultObject))
        // {
        //     FName Name = DefaultObject.GetName();
        //     Print(f"OnSyncPerception {AICharacte.GetActorNameOrLabel()} {Name} Tigger --- ");
        // }

        // 获取同领地Actor
        TArray<AActor> TerritoryAffiliatedActors = AITerritorySubSystem.GetTerritoryAffiliatedActors(GameplayTags::AI_Territory_ID);

        for (AActor Elem : TerritoryAffiliatedActors)
        {
            ANeonAICharacter TempCharacter = Cast<ANeonAICharacter>(Elem);

            if (!IsValid(AICharacte))
            {
                continue;
            }

            ENeonAIBehaviorState TempAIBehaviorState = TempCharacter.GetAIStateManageComponent().GetBehaviorState();

            // 处理战斗状态中，无需处理同步感知
            if (TempAIBehaviorState == ENeonAIBehaviorState::Combat)
            {
                continue;
            }

            if (TempCharacter == AICharacte)
            {
                continue;
            }

            ANeonAIController TempAIController = Cast<ANeonAIController>(TempCharacter.GetController());

            if (!IsValid(TempAIController))
            {
                continue;
            }
            
            TArray<AActor> OutActors;
            TempAIController.GetAIPerceptionComponent().GetPerceivedHostileActorsBySense(CurrentAISense, OutActors);

            // 已经触发相同感知无需同步感知
            if (OutActors.Num() > 0)
            {
                continue;
            }

            // Print(f"Sync true-------- {TempCharacter.GetActorNameOrLabel()}  {OutActors.Num()} {TempAIBehaviorState}");

            FNeonAISyncPerceptionEvent Event;
            FAIStimulus Stimulus(UpdateInfo.Stimulus);
            Stimulus.StimulusModifyTag = GameplayTags::Event_AI_Stimulus_SyncPerception.GetTagName();

            Event.OwnerController = TempCharacter.GetController();
            Event.Target = UpdateInfo.Target;
            Event.Stimulus = Stimulus;
            
            // 同步感知事件
            UNeonAISense_SyncPerception::ReportSyncPerceptionEvent(InProcessAI.GetWorld(), Event);
        }
    
    }

    UFUNCTION(BlueprintOverride)
    FInstancedStruct GetSharedDataStructType() const
    {
        FInstancedStruct TypeStruct;
        TypeStruct.InitializeAs(FTerritorialMonsterSharedData);
        return TypeStruct;
    }
}