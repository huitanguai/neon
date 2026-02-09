UCLASS(meta = (DisplayName = "箱子创建Token数据组件"))
class UInteractAction_CreateBoxTokenComponent_as : UInteractActionBase
{   
    UPROPERTY()
    TSubclassOf<UTokenConsumptionComponent_AS> ComponentClass;//激活宝箱权限

    UPROPERTY()
    int32 DefaultConsumeValue = 1;

    UFUNCTION(BlueprintOverride)
    void InitAs(ANeonItemInteractBase ItemInteract)
    {
        ENetMode NetMode = ItemInteract.GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_Client)
        {
            return;
        }
        if(nullptr == ItemInteract) return;
        ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(ItemInteract);
        if(nullptr == BoxContain) return;
        if(nullptr != BoxContain.GetComponentByClass(ComponentClass))
        {
            return;
        }
        UTokenConsumptionComponent_AS TokenComponent = BoxContain.CreateComponent(ComponentClass);
        TokenComponent.SetOwnerActor(BoxContain);

        FBoxContainData ItemData = FBoxContainData();
        bool HasGet = Neon::GetFBoxContainDataByID(BoxContain.GetID(), ItemData);
        if(!HasGet)
        {
            return;
        }
        
        TokenComponent.SetRequiredKeyID(ItemData.PermissionCardId);
        //设置消耗耐久度, 根据难度来设置不同耐久
        auto _World = FAngelscriptGameThreadScopeWorldContext(ItemInteract.GetWorld());
        int32 DifficultyLevel = int32(Neon::GetGameDifficultyLevel());
        int32 ConsumeTokenDurability = GetTokenConsumeValue(DifficultyLevel);
        TokenComponent.SetConsumeValue(ConsumeTokenDurability);
    }

    int32 GetTokenConsumeValue(int32 DifficultyLevel)
    {
        UDTAccessSystem DTMgr = UDTAccessSystem::Get();
		if(!IsValid(DTMgr))
		{
			Log("UInteractAction_CreateBoxTokenComponent_as DTMgr Is InValid");
			return DefaultConsumeValue;
		}

        TArray<FName> GameModeDifficultyRowNames = DTMgr.GetAllRowNames(n"GameModeDifficulty");
		for (auto& RowName : GameModeDifficultyRowNames)
		{
			FTableCfg_GameModeDifficulty GameModeDifficultyCfg;
			DTMgr.FindRow(n"GameModeDifficulty", RowName, GameModeDifficultyCfg);
			if(GameModeDifficultyCfg.DifficultyID == DifficultyLevel && GameModeDifficultyCfg.ConsumeTokenDurability > 0)
            {
                return GameModeDifficultyCfg.ConsumeTokenDurability;
            }
		}

        return DefaultConsumeValue;
    }

};