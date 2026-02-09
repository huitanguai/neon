
UCLASS(meta = (DisplayName = "给交互物动态创建组件(临时使用UWidgetComponent)"))
class UInteractAbilityAction_CreateWidgetCompForInteractItem : UInteractAbilityActionBase
{
    UPROPERTY()
    TSoftClassPtr<UWidgetComponent> ComponentClass;

    UPROPERTY()
    EWidgetSpace WidgetSpace = EWidgetSpace::Screen;

    UPROPERTY()
    FVector2D RenderScale = FVector2D(1, 1);

    UPROPERTY()
    FVector2D Translation = FVector2D(0, 0);

    UPROPERTY()
    TSoftClassPtr<UUserWidget> WidgetClass;


    UFUNCTION(BlueprintOverride)
    void StartActionAs(ULyraGameplayAbility Ability)
    {

        ENetMode NetMode = Ability.GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_DedicatedServer)
        {
            return;
        }
        UNeonGameplayAbility_Interact InteractAbility = Cast<UNeonGameplayAbility_Interact>(Ability);
        if (nullptr == InteractAbility)
        {
            return;
        }
        int64 UID = InteractAbility.GetCurInteractItemUID();
        auto _World = FAngelscriptGameThreadScopeWorldContext(Ability.GetWorld());
        UItemManagerSubsystem ItemManagerSubsystem = UItemManagerSubsystem::Get();
        if(nullptr == ItemManagerSubsystem)
        {
           return;
        }
        ANeonItemInteractBase InteractItem = ItemManagerSubsystem.GetInteractItemInstance(UID);
        if(nullptr == InteractItem) return;
        ALyraCharacter LyraCharacter = Ability.GetLyraCharacterFromActorInfo();
        if(nullptr == LyraCharacter) return;

        TSubclassOf<UWidgetComponent> WCompClass = System::LoadClassAsset_Blocking(ComponentClass);
        if (!WCompClass.IsValid())
        {
            Log(f"UInteractAbilityAction_CreateWidgetCompForInteractItem::StartActionAs WidgetComponentClass Invalid! Spawn failed.");
            return;
        }

        TSubclassOf<UUserWidget> WClass = System::LoadClassAsset_Blocking(WidgetClass);
        if (!WClass.IsValid())
        {
            Log(f"UInteractAbilityAction_CreateWidgetCompForInteractItem::StartActionAs WidgetClass Invalid! Spawn failed.");
            return;
        }


        if(nullptr != InteractItem.GetComponentByClass(WCompClass))
        {
            return;
        }

        UWidgetComponent NewComponent = InteractItem.CreateComponent(WCompClass);
        NewComponent.SetWidgetSpace(WidgetSpace);
        auto UserWidget = WidgetBlueprint::CreateWidget(WClass, LyraCharacter.GetLyraPlayerController());
        UserWidget.SetRenderScale(RenderScale);
        UserWidget.SetRenderTranslation(Translation);

        if(nullptr == NewComponent) return;
        NewComponent.SetWidget(UserWidget);
        //NewComponent.AttachToComponent(OwningCharacter.Mesh, n"root");
    }

    UFUNCTION(BlueprintOverride)
    void EndActionAs(ULyraGameplayAbility Ability, bool bReplicateEndAbility, bool bWasCancelled)
    {
        ENetMode NetMode = Ability.GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_DedicatedServer)
        {
            return;
        }
        UNeonGameplayAbility_Interact InteractAbility = Cast<UNeonGameplayAbility_Interact>(Ability);
        if (nullptr == InteractAbility)
        {
            return;
        }
        int64 UID = InteractAbility.GetCurInteractItemUID();

        auto _World = FAngelscriptGameThreadScopeWorldContext(Ability.GetWorld());
        UItemManagerSubsystem ItemManagerSubsystem = UItemManagerSubsystem::Get();
        if(nullptr == ItemManagerSubsystem)
        {
           return;
        }
        ANeonItemInteractBase InteractItem = ItemManagerSubsystem.GetInteractItemInstance(UID);
        if(nullptr == InteractItem) return;
        TSubclassOf<UWidgetComponent> WCompClass = System::LoadClassAsset_Blocking(ComponentClass);
        if (!WCompClass.IsValid())
        {
            Log(f"UInteractAbilityAction_CreateWidgetCompForInteractItem::EndActionAs WidgetComponentClass Invalid! Spawn failed.");
            return;
        }
        UWidgetComponent NewComponent = InteractItem.GetComponentByClass(WCompClass);
        if(nullptr == NewComponent) return;
        NewComponent.DestroyComponent();
    }
};

