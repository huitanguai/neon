event void FDeviceAbilityEnd(bool Success);

class UDeviceGiveAbilityComponent_AS : UActorComponent
{
    //绑定函数，当GA出结果（不等于结束）,涉及提交等核心逻辑一定以服务端为权威在通过服务端属性同步等操作进行客户端表现
    UPROPERTY()
    FDeviceAbilityEnd OnAbilityEnd;
    UPROPERTY(Category = "Neon|Ability")
    TSubclassOf<UGameplayAbility> DeviceGiveAbility;

    //给玩家GA, 服务端调用
    FGameplayAbilitySpecHandle GiveAbility(int64 PUID, AActor Device)
    {
        FGameplayAbilitySpecHandle SpecHandle;
        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            //给角色赋予对于的蒙太奇GA
            ALyraCharacter Player = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(PUID);
            if(!IsValid(Player)) return SpecHandle;
            UAbilitySystemComponent ASC = UAbilitySystemComponent::Get(Player);
            if (!IsValid(ASC)) return SpecHandle;
            FGameplayAbilitySpec SlashSpec = FGameplayAbilitySpec(DeviceGiveAbility, 1, -1, Device);
            //激活一次结束后自动删除
            SlashSpec.SetbRemoveAfterActivation(true);
            SpecHandle = ASC.GiveAbility(SlashSpec);
        }
        return SpecHandle;
    }


    //当GA出结果时调用
    void OnDeviceGiveAbilityEnd(bool Result = true)
    {
        if(OnAbilityEnd.IsBound())
        {
            OnAbilityEnd.Broadcast(Result);
        }
    }
};