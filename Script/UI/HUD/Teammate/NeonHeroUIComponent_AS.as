UCLASS()
class UNeonHeroUIComponent_AS : UNeonHeroUIComponent
{
	UPROPERTY()
	ALyraCharacter OwnerCharacter;

	UPROPERTY()
	TSoftClassPtr<UUserWidget> FallDownWndClass;
	UPROPERTY()
	UIndicatorDescriptor Indicator;
	UPROPERTY()
	UWndBase UIWnd;

	FGameplayMessageListenerHandle DownMessageHandle;

	private bool _bIsClientObj = false;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
		if (!IsValid(OwnerCharacter))
			return;

		_bIsClientObj = Neon::IsClientOrStandalone(GetOwner());

		ULyraHealthComponent HealthComp = ULyraHealthComponent::FindHealthComponent(OwnerCharacter);
		if (IsValid(HealthComp))
		{
           	DownMessageHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Respawn_Down_End ,this,n"OnOwnerDownedStarted", FGameplayEventData());
			HealthComp.OnDownedEnded.AddUFunction(this, n"OnOwnerDownedEnded");
			HealthComp.OnDeathStarted.AddUFunction(this, n"OnOwnerDeathStarted_AS");
			HealthComp.OnDeathFinished.AddUFunction(this, n"OnOwnerDeathFinished_AS");
			HealthComp.OnGiveUpDownedSucceeded.AddUFunction(this, n"OnGiveUpDownedSucceeded_AS");

			if (HealthComp.IsDowned())
			{
				OnOwnerDownedStarted(FGameplayTag(), FGameplayEventData());
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		ULyraHealthComponent HealthComp = ULyraHealthComponent::FindHealthComponent(OwnerCharacter);
		if (IsValid(HealthComp))
		{
			UGameplayMessageSubsystem::Get().UnregisterListener(DownMessageHandle);
			HealthComp.OnDownedEnded.Unbind(this, n"OnOwnerDownedEnded");
			HealthComp.OnDeathStarted.Unbind(this, n"OnOwnerDeathStarted_AS");
			HealthComp.OnDeathFinished.Unbind(this, n"OnOwnerDeathFinished_AS");
			HealthComp.OnGiveUpDownedSucceeded.Unbind(this, n"OnGiveUpDownedSucceeded_AS");
		}
	}

	UFUNCTION()
	void OnOwnerDownedStarted(FGameplayTag GameTag, FGameplayEventData EventData)
	{
		if (!IsValid(OwnerCharacter))
			return;
        if(!(OwnerCharacter.IsLocallyControlled() || GetWorld().GetNetMode() == ENetMode::NM_Standalone)) return;

		if (_bIsClientObj)
		{
			ShowFallDownWnd();
		}
	}

	UFUNCTION()
	void OnOwnerDownedEnded(ULyraHealthComponent HealthComponent)
	{
		if (!IsValid(OwnerCharacter))
			return;
        if(!(OwnerCharacter.IsLocallyControlled() || GetWorld().GetNetMode() == ENetMode::NM_Standalone)) return;
		if (_bIsClientObj)
		{
            if(IsValid(UIWnd))
            {
                UIWnd.PlayUIAnimation(n"FadeOut");
            }
		}
	}

	UFUNCTION()
	void OnOwnerDeathStarted_AS(AActor OwningActor)
	{
		ACharacter Character = Cast<ALyraCharacter>(OwningActor);
        if(!IsValid(Character)) return;
        if(!Character.IsLocallyControlled()) return;
        if(_bIsClientObj)
        {
			if(IsValid(UIWnd))
			{
				UIWnd.HideAndDestroy();
			}
			if(IsValid(Indicator))
			{
				Indicator.UnregisterIndicator();
			}
        }		
	}

	UFUNCTION()
	void OnOwnerDeathFinished_AS(AActor OwningActor)
	{
		OnOwnerDeathStarted_AS(OwningActor);
	}

	UFUNCTION()
	void OnGiveUpDownedSucceeded_AS(ULyraHealthComponent HealthComponent)
	{
		if(!IsValid(HealthComponent)) return;
        ACharacter Character = Cast<ALyraCharacter>(HealthComponent.GetOwner());
        if(!IsValid(Character)) return;
        if(!Character.IsLocallyControlled()) return;
        if(_bIsClientObj)
        {
			if(IsValid(UIWnd))
			{
				UIWnd.HideAndDestroy();
			}
            if(IsValid(Indicator))
			{
				Indicator.UnregisterIndicator();
			}
        }	
	}

	UFUNCTION()
	void ShowFallDownWnd()
	{
		OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
        if(!IsValid(OwnerCharacter)) return;
        if(!OwnerCharacter.IsLocallyControlled()) return;
		AController PC = OwnerCharacter.GetController();
        if(!IsValid(PC)) return;

        ULyraIndicatorManagerComponent IndicatorManager =  Cast<ULyraIndicatorManagerComponent>(PC.GetComponent(ULyraIndicatorManagerComponent.Get()));
        if (!IsValid(IndicatorManager)) 
        {
            return;
        }
        Indicator = Cast<UIndicatorDescriptor>(NewObject(IndicatorManager, UIndicatorDescriptor.Get()));
        		// 监听widget创建完成事件
		Indicator.OnIndicatorWidgetCreated.AddUFunction(this, n"OnWidgetCreated");
        Indicator.SetSceneComponent(OwnerCharacter.Mesh);
	    Indicator.SetIndicatorClass(FallDownWndClass);
		Indicator.SetProjectionMode(EActorCanvasProjectionMode::ComponentPoint);
		Indicator.SetDataObject(OwnerCharacter);
		Indicator.SetVAlign(EVerticalAlignment::VAlign_Bottom);
		Indicator.SetAutoRemoveWhenIndicatorComponentIsNull(true);
		Indicator.SetClampToScreen(true);
		IndicatorManager.AddIndicator(Indicator);

	}

	UFUNCTION()
	void OnWidgetCreated(UUserWidget Widget)
	{
		auto ExtWidget = Cast<UUMGExtUserWidget>(Widget);
		UIWnd = UNeonUIMgr::Get().CreateWndFromChildUserWidget(UFallDownHUDWnd.Get(), ExtWidget);
		if(IsValid(UIWnd))
		{
			UIWnd.Show();
		}
	}
}
