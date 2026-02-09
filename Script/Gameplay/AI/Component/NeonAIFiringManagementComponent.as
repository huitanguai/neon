UCLASS()
class UNeonAIFiringManagementComponent_AS : UNeonAIFiringManagementComponent
{
    default FireAbilityClass = UGA_FriendlyAI_Fire_AS;

    UPROPERTY(NotVisible)
    TObjectPtr<UNeonAIAbilitySystemComponent> AbilitySystemComponent;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        AbilitySystemComponent = GetOwner().GetComponentByClass(UNeonAIAbilitySystemComponent);
    }

    UFUNCTION(BlueprintOverride)
    void OnStartFire(FNeonAIFiringConfig FiringConfig)
    {        
        if (!GetOwner().HasAuthority())
        {
            return;
        }

        if (!IsValid(AbilitySystemComponent.Get()))
        {
            Warning(f"UNeonAIFiringManagementComponent_AS::StartFire AbilitySystemComponent == nullptr Fire failure.");
            return;
        }

        if (FireAbilityClass.IsNull())
        {
            Warning(f"UNeonAIFiringManagementComponent_AS::StartFire FireAbilityClass is invalid.");
            return;
        }

        UClass FireAbilityClassPtr = System::LoadClassAsset_Blocking(FireAbilityClass);

        if (!IsValid(FireAbilityClassPtr))
        {
            Warning(f"UNeonAIFiringManagementComponent_AS::StartFire FireAbilityClassPtr is invalid.");
            return;
        }

        AbilitySystemComponent.Get().TryActivateAbilityByClass(FireAbilityClassPtr);
    }

    UFUNCTION(BlueprintOverride)
    void OnStopFire(ENeonAIFiringStopType StopType)
    {
        if (!GetOwner().HasAuthority())
        {
            return;
        }

        if (!IsValid(AbilitySystemComponent.Get()))
        {
            Warning(f"UNeonAIFiringManagementComponent_AS::StartFire AbilitySystemComponent == nullptr StopFire failure.");
            return;
        }

        if (FireAbilityClass.IsNull())
        {
            Warning(f"UNeonAIFiringManagementComponent_AS::StopFire FireAbilityClass is invalid.");
            return;
        }

        UClass FireAbilityClassPtr = System::LoadClassAsset_Blocking(FireAbilityClass);

        if (!IsValid(FireAbilityClassPtr))
        {
            Warning(f"UNeonAIFiringManagementComponent_AS::StartFire FireAbilityClassPtr is invalid.");
            return;
        }

        if (StopType == ENeonAIFiringStopType::Immediately)
        {
            AbilitySystemComponent.Get().CancelAbility(FireAbilityClassPtr);
        }
    }
}