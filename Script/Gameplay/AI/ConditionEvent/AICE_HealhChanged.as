UCLASS(Meta = (DisplayName = "Healh Changed (生命值达成条件)"))
class UAICE_HealhChanged_AS : UNeonAIConditionEventBase
{
    // 触发事件所需要的生命值百分比
    UPROPERTY(Meta = (ClampMin = 0.f, ClampMax = 1.f), Category = "Config")
    TArray<float> HealthPercentageToTriggerEvents;

    // 记录触发事件下标
    TArray<int32> TriggerSaves;

    UFUNCTION(BlueprintOverride)
    void OnInitialize(AActor InOwner)
    {
       ULyraHealthComponent HealthComponet = ULyraHealthComponent::FindHealthComponent(InOwner);

       if (!IsValid(HealthComponet))
       {
            Warning(f"UAICE_HealhChanged::OnInitialize HealthComponet == nullptr");
            return;
       }

       HealthComponet.OnHealthChanged.AddUFunction(this, n"OnHealthChangedEvent");
    }

    UFUNCTION()
    private void OnHealthChangedEvent(ULyraHealthComponent HealthComponet, float32 OldValue, float32 NewValud, AActor Instigator)
    {
        float Percentage = HealthComponet.GetMaxHealth() > 0.f ? (NewValud / HealthComponet.GetMaxHealth()) : 0.f;

        for (int32 i = 0; i < HealthPercentageToTriggerEvents.Num(); i++)
        {
            if (TriggerSaves.Contains(i))
            {
                continue;
            }

            if (Percentage < HealthPercentageToTriggerEvents[i])
            {
                TriggerSaves.Add(i);
                EventSucceed();
                break;
            }
        }
    }
}