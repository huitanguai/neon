class UNeonHeroTokenComponentAs : UActorComponent
{
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Config | Widget")
    TSubclassOf<UUserWidget> WidgetClass;

    UPROPERTY(EditAnywhere, Category="Config | Widget")
    FVector2D WidgetRenderScale = FVector2D(1.f, 1.f);

    UPROPERTY(EditAnywhere, Category="Config | Widget")
    FVector2D WidgetRenderTranslation = FVector2D(0.f, 0.f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Config | Widget")
    TSubclassOf<UUserWidget> TargetWidgetClass;

    UPROPERTY(EditAnywhere, Category="Config | Widget")
    FVector2D TargetWidgetRenderScale = FVector2D(1.f, 1.f);

    UPROPERTY(EditAnywhere, Category="Config | Widget")
    FVector2D TargetWidgetRenderTranslation = FVector2D(0.f, 0.f);

    // 角色3D UI组件
	UWidgetComponent TokenWidgetComp = nullptr;

    // 交互物体3D UI组件
	UWidgetComponent InteractWidgetComp = nullptr;

    ALyraCharacter OwningCharacter = nullptr;

    ANeonBoxContain_as OwningBoxContain = nullptr;

    TArray<FGameplayMessageListenerHandle> HandleList;

    bool bIsClient = false;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsClient = Neon::IsClientOrStandalone(this);
        Log(f"UNeonHeroTokenComponentAs bIsClient:{bIsClient}");
        OwningCharacter = Cast<ALyraCharacter>(this.GetOwner());

        if(bIsClient)
        {
            FGameplayMessageListenerHandle Handle1 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Interact_Box_TokenStart,this,n"OnCreateWidgetComponent",FLyraVerbMessage());
            FGameplayMessageListenerHandle Handle2 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Interact_Box_TokenEnd,this,n"OnRemoveWidgetComponent",FLyraVerbMessage());
            HandleList.Add(Handle1);
            HandleList.Add(Handle2);
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty();
    }

    UFUNCTION()
    void OnCreateWidgetComponent(FGameplayTag GameTag,FLyraVerbMessage Message)
    {
        ALyraCharacter Character = Cast<ALyraCharacter>(Message.Instigator);
        if(Character != OwningCharacter) return;

        ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(Message.Target);
        SendAddWidgetComponent_Sever(Character, BoxContain);
    }

    UFUNCTION()
    void OnRemoveWidgetComponent(FGameplayTag GameTag,FLyraVerbMessage Message)
    {
        ALyraCharacter Character = Cast<ALyraCharacter>(Message.Instigator);
        if(Character != OwningCharacter) return;
        
        SendRemoveWidgetComponent_Server(Character);
    }

    //创建
    void AddWidgetComponent()
    {
        Log(f"UNeonHeroTokenComponentAs AddWidgetComponent");
        // 创建角色控件组件
        if(OwningCharacter == nullptr) return;
		TokenWidgetComp = OwningCharacter.GetOrCreateComponent(UWidgetComponent);
		if (IsValid(TokenWidgetComp))
		{
			TokenWidgetComp.SetWidgetSpace(EWidgetSpace::Screen);
			auto UserWidget = WidgetBlueprint::CreateWidget(WidgetClass, OwningCharacter.GetLyraPlayerController());
			UserWidget.SetRenderScale(WidgetRenderScale);
			UserWidget.SetRenderTranslation(WidgetRenderTranslation);
			// 挂载到Mesh
			TokenWidgetComp.SetWidget(UserWidget);
			TokenWidgetComp.AttachToComponent(OwningCharacter.Mesh, n"head_Socket");
		}

        //创建交互物控件组件
        if(OwningBoxContain == nullptr) return;
        InteractWidgetComp = OwningBoxContain.CreateComponent(UWidgetComponent);
        if (IsValid(InteractWidgetComp))
		{
			InteractWidgetComp.SetWidgetSpace(EWidgetSpace::Screen);
			auto TargetUserWidget = WidgetBlueprint::CreateWidget(TargetWidgetClass, OwningCharacter.GetLyraPlayerController());
			TargetUserWidget.SetRenderScale(TargetWidgetRenderScale);
			TargetUserWidget.SetRenderTranslation(TargetWidgetRenderTranslation);
			InteractWidgetComp.SetWidget(TargetUserWidget);
		}
    }

    //移除
    void RemoveWidgetComponent()
    {
        Log(f"UNeonHeroTokenComponentAs RemoveWidgetComponent");
        if (IsValid(TokenWidgetComp))
		{
			TokenWidgetComp.DestroyComponent();
			TokenWidgetComp = nullptr;
		}

        if(IsValid(InteractWidgetComp))
        {
            InteractWidgetComp.DestroyComponent();
			InteractWidgetComp = nullptr;
        }
    }

    UFUNCTION(Server)
    void SendAddWidgetComponent_Sever(ALyraCharacter LyraCharacter, ANeonBoxContain_as BoxContain)
    {
        AddWidgetComponent_NetMulticast(LyraCharacter, BoxContain);
    }

    UFUNCTION(NetMulticast)
    void AddWidgetComponent_NetMulticast(ALyraCharacter LyraCharacter, ANeonBoxContain_as BoxContain)
    {
        if(!bIsClient) return;

        if(LyraCharacter != OwningCharacter) return;
        OwningBoxContain = BoxContain;

        AddWidgetComponent();
    }

    UFUNCTION(Server)
    void SendRemoveWidgetComponent_Server(ALyraCharacter LyraCharacter)
    {
        RemoveWidgetComponent_NetMulticast(LyraCharacter);
    }

    UFUNCTION(NetMulticast)
    void RemoveWidgetComponent_NetMulticast(ALyraCharacter LyraCharacter)
    {
        if(!bIsClient) return;

        if(LyraCharacter != OwningCharacter) return;

        RemoveWidgetComponent();
    }
}