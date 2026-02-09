UCLASS(meta = (DisplayName = "背包打状态开行为"))
class UInteractAbilityAction_BackpackOpening : UInteractAbilityActionBase
{

    UFUNCTION(BlueprintOverride)
    void StartActionAs(ULyraGameplayAbility Ability)
    {
        ENetMode NetMode = Ability.GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_DedicatedServer)
        {
            return;
        }
        auto _World = FAngelscriptGameThreadScopeWorldContext(Ability.GetWorld());  
        UBagMgr BagMgr = UBagMgr::Get();
		if(BagMgr != nullptr)
		{
            if(!ViewUtil::IsShowWnd(GameMainWndName::BagPanel))
            {
                BagMgr.OpenBag();
            }
            else
            {
                BagMgr.CloseBagPanel();
            }
		}
    }

    UFUNCTION(BlueprintOverride)
    void EndActionAs(ULyraGameplayAbility Ability, bool bReplicateEndAbility, bool bWasCancelled)
    {

        // if(!Ability.HasAuthority())
        // {
        //     return;
        // }

        if(!bWasCancelled)
        {
            return;
        }
        
        ENetMode NetMode = Ability.GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_DedicatedServer)
        {
            return;
        }
        
        auto _World = FAngelscriptGameThreadScopeWorldContext(Ability.GetWorld());
        //Print(f"xuyontqi EndActionAs");
        UBagMgr BagMgr = UBagMgr::Get();
		if(BagMgr != nullptr)
		{
            if(ViewUtil::IsShowWnd(GameMainWndName::BagPanel))
            {
                BagMgr.CloseBagPanel();
            }
		}
    }

};