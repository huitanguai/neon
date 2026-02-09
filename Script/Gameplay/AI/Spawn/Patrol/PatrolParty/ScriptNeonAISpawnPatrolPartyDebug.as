
UCLASS()
class UPatrolPartyUserWidget : UIndicatorUserWidget
{
    UFUNCTION(BlueprintOverride)
    void BindIndicator(UIndicatorDescriptor Indicator)
    {
        UE_LOG(n"DebugPatrol", ELogVerbosity::Log, "UPatrolPartyUserWidget BindIndicator" + Indicator);
        URichTextBox LocalRichText = Cast<URichTextBox>(FindChildWidget(n"RichTextBox"));
        if(IsValid(LocalRichText))
        {
            ANeonAICharacter LocalAICharacter = Cast<ANeonAICharacter>(Indicator.GetDataObject());
            if(IsValid(LocalAICharacter))
            {
                FString ActorName = "PatrolParty:\n" + 
                "Name=" + LocalAICharacter.GetActorNameOrLabel();
                // + "\n Health=" + LocalAICharacter.GetHealth();
                LocalRichText.SetText(FText::FromString(ActorName));
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void UnbindIndicator(const UIndicatorDescriptor Indicator)
    {
        UE_LOG(n"DebugPatrol", ELogVerbosity::Log, "UPatrolPartyUserWidget UnbindIndicator" + Indicator);
    }
}


UCLASS()
class UNeonAIDebugPatrolSubsystem : UScriptNeonAIDebugPatrolSubsystem
{
	//指标UI
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSoftClassPtr<UUserWidget> IndicatorWidgetClass = TSoftClassPtr<UUserWidget>(FSoftObjectPath("/Game/Gameplay/AI/Systems/Spawn/Patrol/PatrolParty/WBP_DebugPatrolParty.WBP_DebugPatrolParty_C"));

    //TSoftClassPtr<UUserWidget>(FSoftObjectPath("/Game/UI/UMG/HUD/WBP_kill_lv3.WBP_kill_lv3_C"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FVector2D IndicatorScreenSpaceOffset = FVector2D(0.f, -50.f);
    
	//指标缓存
	UPROPERTY(BlueprintReadOnly)
	TMap<AActor, TWeakObjectPtr<UIndicatorDescriptor>> CacheIndicators;

    float TotalDeltaTime;

    bool bToggle;
    bool bIsChangeToggle;

    

	UFUNCTION(BlueprintOverride)
	bool ShouldCreateSubsystem(UObject Outer) const
	{
        return !IsNetMode(ENetMode::NM_DedicatedServer);
	}

	UFUNCTION(BlueprintOverride)
    void OnDebugPatrol()	
	{
        bToggle = !bToggle;
        bIsChangeToggle = true;

        UE_LOG(n"DebugPatrol", ELogVerbosity::Log, "OnDebugPatrol bToggle=" + bToggle);
	}

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        TotalDeltaTime += DeltaTime;
        if(TotalDeltaTime < 1)
        {
            return;
        }
        TotalDeltaTime = 0;

        if(!bToggle && !bIsChangeToggle)
        {
            return;
        }
        bIsChangeToggle = false;

        if (IndicatorWidgetClass.IsNull())
        {
            UE_LOG(n"DebugPatrol", ELogVerbosity::Log, "IndicatorWidgetClass is Load Faile" + IndicatorWidgetClass);
            return;
        }
        APlayerController PlayerController = Gameplay::GetPlayerController(0);
        if (!IsValid(PlayerController))
        {
            UE_LOG(n"DebugPatrol", ELogVerbosity::Log, "PlayerController is not found" + PlayerController);
            return;
        }
        ULyraIndicatorManagerComponent IndicatorManager = PlayerController.GetComponent(ULyraIndicatorManagerComponent);
        if (!IsValid(IndicatorManager))
        {
            UE_LOG(n"DebugPatrol", ELogVerbosity::Log, "IndicatorManager is not nullptr" + IndicatorManager);
            return;
        }

        if(bToggle)
        {
            TArray<AActor> LocalAICharacters;
            Gameplay::GetAllActorsOfClass(ANeonAICharacter, LocalAICharacters);

            for (AActor LocalActor : LocalAICharacters)
            {
                ANeonAICharacter LocalAICharacter = Cast<ANeonAICharacter>(LocalActor);
                if (IsValid(LocalAICharacter))
                {
                    ENeonAISpawnType SpawnType = LocalAICharacter.GetSpawnType();
                    if(SpawnType != ENeonAISpawnType::Patrol)
                    {
                        continue;
                    }
                    TWeakObjectPtr<UIndicatorDescriptor> IndicatorWeakPtr;
                    if(CacheIndicators.Find(LocalAICharacter, IndicatorWeakPtr))
                    {
                        if(IndicatorWeakPtr.IsValid())
                        {
                            //IndicatorManager.AddIndicator(IndicatorWeakPtr.Get());
                        }
                        continue;
                    }
                    UIndicatorDescriptor Indicator = NewObject(LocalAICharacter, UIndicatorDescriptor);
                    Indicator.SetIndicatorClass(IndicatorWidgetClass);
                    Indicator.SetSceneComponent(LocalAICharacter.GetRootComponent());
                    Indicator.SetProjectionMode(EActorCanvasProjectionMode::ComponentBoundingBox);
                    Indicator.SetBoundingBoxAnchor(FVector(1.f, 1.f, 1.f));
                    Indicator.SetDataObject(LocalAICharacter);
                    Indicator.SetVAlign(EVerticalAlignment::VAlign_Bottom);
                    Indicator.SetAutoRemoveWhenIndicatorComponentIsNull(true);
                    Indicator.SetClampToScreen(true);
                    Indicator.SetScreenSpaceOffset(IndicatorScreenSpaceOffset);
                    IndicatorManager.AddIndicator(Indicator);

                    CacheIndicators.Add(LocalAICharacter, Indicator);
                }
            }
        }
        else
        {
            for(TMapIterator<AActor, TWeakObjectPtr<UIndicatorDescriptor>> It : CacheIndicators)
            {
                TWeakObjectPtr<UIndicatorDescriptor> IndicatorWeakPtr = It.GetValue();
                if(IndicatorWeakPtr.IsValid())
                {
                    IndicatorManager.RemoveIndicator(IndicatorWeakPtr.Get());
                }
            }
            CacheIndicators.Reset();
        }
    }
}