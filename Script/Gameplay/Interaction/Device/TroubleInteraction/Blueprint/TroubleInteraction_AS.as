UCLASS()
class ATroubleInteraction_AS : AInteractDeviceCompatibleBase_AS
{
	UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();

        UTroubleInteractionPanel CollectUIPanel = Cast<UTroubleInteractionPanel>(UIPanel);
        if(IsValid(CollectUIPanel))
            CollectUIPanel.SetVisibility(ESlateVisibility::Collapsed);
    }

    void OnInteractStepChange(FGameplayTag InTag, FStepChangeParam InData) override
    {
        Super::OnInteractStepChange(InTag, InData);

        bool bIsLast = InData.Step == InData.MaxStep - 1;
        FTransform TF1 = FTransform();
        FTransform TF2 = FTransform();
        TF1 = DeviceWidget.GetRelativeTransform();
        TF2 = DeviceWidget.GetRelativeTransform();
        TF1.SetLocation(FVector(-21.729769, 25.812182, 141.287811));
        TF1.SetRotation(FRotator(0.f, -138.f, 0.f));
        TF2.SetLocation(FVector(6.546338, 31.792461, 150.f));
        TF2.SetRotation(FRotator(0.f, -138.f, 0.f));
        DeviceWidget.SetRelativeTransform(bIsLast ? TF1 : TF2);

		if(bIsLast)
		{
            UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
            if(IsValid(InteractComp) && IsLocalPlayerInteract())
            {
                InteractComp.SetbTaskActive_Server(this, false);
            }
			Log(f"ATroubleInteraction_ST::Next Neon::InteractionToASEvent  StateTree_Task_FinishActorInteraction");
            //TODO: ZLY
            //StateTree     发送交互第一步交互结束
            InteractDeviceUtil::SendEventTagToTaskStateTree(GameplayTags::Event_StateTree_Task_FinishActorInteraction, this);
            InteractDeviceUtil::SetBuoyActorUI(this, false);
		}
    }
}