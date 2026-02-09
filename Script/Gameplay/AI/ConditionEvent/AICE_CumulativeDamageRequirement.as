UCLASS(Meta = (DisplayName = "Cumulative Damage Requirement (累积伤害达成)"))
class UAICE_CumulativeDamageRequirement_AS : UNeonAIConditionEventBase
{
    // 累计受到需要的伤害值触发条件
    UPROPERTY(Category = "Config")
    float CumulativeDamageRequirement = 300.f;

    // 记录伤害有效时间
    UPROPERTY(Category = "Config")
    float RecordDamageWindow = 3.f;

#if EDITORONLY_DATA
    // 启用调试模式，可查看伤害值
    UPROPERTY(Category = "Config")
    bool bEnableDebug = false;
#endif

    UPROPERTY(NotVisible)
    TObjectPtr<UAIPerceptionComponent> AIPerceptionComponent;

    // 当前累计记录伤害值
    float CurrentRecordDamage = 0.f;
    // 清除记录伤害定时器句柄
    FTimerHandle ClearRecordDamage_TimerHandle;

    UFUNCTION(BlueprintOverride)
    void OnInitialize(AActor InOwner)
    {
        ACharacter OwnerCharacter = Cast<ACharacter>(InOwner);

        if (!IsValid(OwnerCharacter))
        {
            Warning(f"UAICE_CumulativeDamageRequirement_AS::OnInitialize OwnerName: {InOwner.GetActorNameOrLabel()} OwnerCharacter == nullptr ");
            return;
        }

        if (!IsValid(OwnerCharacter.GetController()))
        {
            Warning(f"UAICE_CumulativeDamageRequirement_AS::OnInitialize OwnerName: {InOwner.GetActorNameOrLabel()} OwnerCharacter.GetController() == nullptr ");
            return;
        }

        AIPerceptionComponent = OwnerCharacter.GetController().GetComponentByClass(UAIPerceptionComponent);

        if (!IsValid(AIPerceptionComponent.Get()))
        {
            Warning(f"UAICE_CumulativeDamageRequirement_AS::OnInitialize OwnerName: {InOwner.GetActorNameOrLabel()} OwnerCharacter.GetController() == nullptr ");
            return;
        }

        AIPerceptionComponent.Get().OnTargetPerceptionInfoUpdated.AddUFunction(this, n"OnTargetPerceptionInfoUpdated");
    }

    UFUNCTION(BlueprintOverride)
    void OnDeinitialize()
    {
        AIPerceptionComponent.Get().OnTargetPerceptionInfoUpdated.Clear();
    }

    UFUNCTION()
    private void OnTargetPerceptionInfoUpdated(const FActorPerceptionUpdateInfo&in UpdateInfo)
    {
        CurrentRecordDamage += UpdateInfo.Stimulus.Strength;

        System::ClearAndInvalidateTimerHandle(ClearRecordDamage_TimerHandle);
        
#if EDITOR
#if EDITORONLY_DATA
    if (bEnableDebug)
    {
        PrintToScreen(f"达成条件伤害值：{CumulativeDamageRequirement} 累计伤害值：{CurrentRecordDamage} 当前伤害值：{UpdateInfo.Stimulus.Strength}", 5.f);
    }
#endif
#endif
        if (CurrentRecordDamage >= CumulativeDamageRequirement)
        {
            OnClearRecordDamage();
            TryHandleEventSucceed();
            return;
        }
        else
        {
            // 定时清除记录伤害值
            ClearRecordDamage_TimerHandle = System::SetTimerByName(this, n"OnClearRecordDamage", RecordDamageWindow, false);
        }
    }

    // 清除记录伤害
    UFUNCTION()
    private void OnClearRecordDamage()
    {
        CurrentRecordDamage = 0.f;
    }
}