namespace BagUtil
{
	UFUNCTION()
	bool TouchInWidget(UWidget Widget, FPointerEvent PointerEvent)
	{
		bool bBackData = false;
		if (Widget != nullptr)
		{
			bBackData = true;
			FVector2D ScreenSpacePosition = PointerEvent.GetScreenSpacePosition();
			FVector2D PixelPosition;
			FVector2D ViewportPosition;
			Slate::AbsoluteToViewport(ScreenSpacePosition, PixelPosition, ViewportPosition);
			bBackData = PositionInWidget(Widget, PixelPosition);
		}
		return bBackData;
	}

	UFUNCTION()
	bool PositionInWidget(UWidget Widget, FVector2D PixelPosition)
	{
		bool bBackData = false;
		if (Widget != nullptr)
		{
			bBackData = true;
			FGeometry Geometry = Widget.GetCachedGeometry();
			FVector2D LocalCoordinate;
			Slate::ScreenToWidgetLocal(Geometry, PixelPosition, LocalCoordinate);
			FVector2D LocalSize = Slate::GetLocalSize(Geometry);
			if (LocalCoordinate.X < 0 || LocalCoordinate.X > LocalSize.X || LocalCoordinate.Y < 0 || LocalCoordinate.Y > LocalSize.Y)
			{
				bBackData = false;
			}
		}
		return bBackData;
	}

	FVector2D GetWidgetPosition(UWidget Widget)
	{
		FVector2D LocalCoordinate;
		Slate::ScreenToWidgetLocal(Widget.GetCachedGeometry(),FVector2D(0, 0), LocalCoordinate);
		return FVector2D(-LocalCoordinate.X, -LocalCoordinate.Y);
	}


	void GetWidgetViewportPosition(UWidget Widget,FVector2D& OutPixelPosition,FVector2D&  OutViewportPosition)
	{
		FVector2D LocalCoordinate;
		Slate::ScreenToWidgetLocal(Widget.GetCachedGeometry(), FVector2D(0, 0), LocalCoordinate);
		Slate::LocalToViewport(Widget.GetCachedGeometry(), LocalCoordinate,OutPixelPosition,OutViewportPosition);
	}

	UFUNCTION()
	FVector2D GetMousePosition()
	{
		float32 X = 0;
		float32 Y = 0;
		APlayerController PC = Gameplay::GetPlayerController(0);
        if(IsValid(PC))
        {
            PC.GetMousePosition(X,Y);
        }
		return FVector2D(X,Y);
	}

	UFUNCTION()
	FVector2D GetPixelPosition(FGeometry InGeometry, FPointerEvent InMouseEven)
	{
		FVector2D ScreenSpacePosition = InMouseEven.GetScreenSpacePosition();
		FVector2D PixelPosition;
		FVector2D ViewportPosition;
		Slate::AbsoluteToViewport(ScreenSpacePosition, PixelPosition, ViewportPosition);
		return PixelPosition;
	}

	UFUNCTION()
	FVector2D GetViewportPosition(FGeometry InGeometry, FPointerEvent InMouseEven)
	{
		FVector2D ScreenSpacePosition = InMouseEven.GetScreenSpacePosition();
		FVector2D PixelPosition;
		FVector2D ViewportPosition;
		Slate::AbsoluteToViewport(ScreenSpacePosition, PixelPosition, ViewportPosition);
		return ViewportPosition;
	}

	/**获取排序后的所有玩家状态 */
    TArray<ALyraPlayerState> GetAllSortLyraPlayerState()
    {
        TArray<ALyraPlayerState> PlayerArray;
		ALyraPlayerState MyLPS =  GetLyraPlayerState();
		if(IsValid(MyLPS) && !MyLPS.IsABot())
		{
			PlayerArray.Add(MyLPS);
		}
		
        AGameStateBase GameState = Gameplay::GetGameState();
        if(GameState != nullptr)
        {
            for(auto PlayerState :  GameState.PlayerArray)
			{
				if(PlayerState.Get() !=nullptr && !PlayerState.Get().IsABot())
				{
					ALyraPlayerState OtherLPS = Cast<ALyraPlayerState>(PlayerState.Get());
					if(OtherLPS.GetPlayerUID() != MyLPS.GetPlayerUID() && !OtherLPS.IsABot())
					{
						PlayerArray.Add(OtherLPS);
					}
				}
			}
        }

        return PlayerArray;
    }

	/**获取所有玩家状态 */
    TArray<TObjectPtr<APlayerState>> GetAllPlayerState()
    {
        TArray<TObjectPtr<APlayerState>> PlayerArray;
        AGameStateBase GameState = Gameplay::GetGameState();
        if(GameState != nullptr)
        {
			for(auto PlayerState : GameState.PlayerArray)
			{
				if(!PlayerState.Get().IsABot())
				{
					PlayerArray.Add(PlayerState);
				}
			}
        }
        return PlayerArray;
    }

	/**获取所有玩家背包组件列表 */
    TArray<UBackpackComponent> GetBackpackComponentArr()
    {
        TArray<UBackpackComponent> BackpackCompList;
        TArray<TObjectPtr<APlayerState>> PlayerArray = GetAllPlayerState();
        for(auto PlayState : PlayerArray)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(PlayState.Get());
            auto BackpackComp = LPS.GetComponentByClass(UBackpackComponent);
            if(BackpackComp !=nullptr && !LPS.IsABot())
            {
                BackpackCompList.Add(BackpackComp);
            }
        }

        return BackpackCompList;
    }

	TMap<int64, UBackpackComponent> GetBackpackComponentMap()
	{
		TMap<int64, UBackpackComponent> BackpackCompList;
        TArray<TObjectPtr<APlayerState>> PlayerArray = GetAllPlayerState();
        for(auto PlayState : PlayerArray)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(PlayState.Get());
			if(LPS !=nullptr && !LPS.IsABot())
			{
				auto BackpackComp = LPS.GetComponentByClass(UBackpackComponent);
				int64 PlayerUID = LPS.GetPlayerUID();
				if(BackpackComp !=nullptr)
				{
					BackpackCompList.Add(PlayerUID, BackpackComp);
				}
			}
        }

        return BackpackCompList;
	}

	//通过玩家UID获取背包组件
	UFUNCTION()
	UBackpackComponent GetBackpackComponentByPlayerUID(int64 InPlayerUID)
	{
		if(InPlayerUID <=0)
        {
            Log(f"BagUtil GetBackpackComponentByPlayerUID InPlayerUID Is InValid: {InPlayerUID}");
            return nullptr;
        }

        ALyraPlayerState LPS = GetPlayerStateByPlayerUID(InPlayerUID);
        return GetBackpackComponent(LPS);
	}

	UFUNCTION()
	UBackpackComponent GetBackpackComponent(APlayerState PlayerState)
	{
		UBackpackComponent BackData;
		if (PlayerState != nullptr)
		{
			BackData = PlayerState.GetComponentByClass(UBackpackComponent);
		}
		return BackData;
	}

	UFUNCTION()
	UBackpackItemEntry GetBagItemEntry(EItemSourceType ItemSourceType,int32 Index)
	{
		UBackpackItemEntry BackData;
		UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(GetLyraPlayerState());
		if(BackpackComponent != nullptr && !BackpackComponent.Bags.IsEmpty())
		{
			UBagContainer BagContainer = BackpackComponent.Bags[ItemSourceType];
			if(BagContainer != nullptr)
			{
				if(BagContainer.BagMap.Contains(Index))
				{
					BackData = BagContainer.BagMap[Index];
				}
			}

		}
		return BackData;
	}

	/**根据玩家UID获取玩家状态 */
    ALyraPlayerState GetPlayerStateByPlayerUID(int64 InPlayerUID)
    {
        if(InPlayerUID <=0)   
        {
            Error("BagUtil GetPlayerStateByPlayerUID InPlayerUID is InValid!");
            return nullptr;
        }

        int32 PlayerNum = Gameplay::GetNumPlayerStates();
        for(int32 Index = 0; Index < PlayerNum; Index ++)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(Gameplay::GetPlayerState(Index));
            if(IsValid(LPS))
            {
                if(LPS.GetPlayerUID() == InPlayerUID)
                {
                    return LPS;
                }
            }
        }

        Warning(f"BagUtil GetPlayerStateByPlayerUID InPlayerUID:{InPlayerUID} Can't be Found");
        return nullptr;
    }

	int64 GetMyPlayerUID()
	{
		return TaskUtil::GetMyPlayerUID();
	}

	UFUNCTION()
	ALyraPlayerState GetLyraPlayerState()
	{
		ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
 		if(PlayerController != nullptr)
        {
			return PlayerController.GetLyraPlayerState();
        }
		return nullptr;
	}

	bool GetSexIsMale()
	{
		ALyraPlayerState LyraPlayerState = GetLyraPlayerState();
		return LyraPlayerState.GetSexIsMale();
	}


	UFUNCTION()
	float GetPreciseDecimal(float InNum, int8 N)
	{
		float Decimal = Math::Pow(10,N);
		float TempNum = Math::FloorToFloat(InNum * Decimal + 0.5);
		float BackData = TempNum / Decimal;
		return BackData;
	}

	UFUNCTION()
	FString GetNumStr(int32 InNum)
	{
		FString BackData = "";
		if (InNum > 1000)
		{
			float TempNum1 = InNum / 1000.0f;
			float TempNum2 = GetPreciseDecimal(TempNum1, 1);
			BackData = f"{TempNum2}K";
		}
		else
		{
			BackData = f"{InNum}";
		}
		return BackData;
	}

	FString GetItemColorStr(EItemQuality ItemQuality)
	{
		FString BackData;
		switch (ItemQuality)
		{
			case EItemQuality::White:
				BackData = BagDef::WARE_COLOR_WHITE;
				break;

			case EItemQuality::Green:
				BackData = BagDef::WARE_COLOR_GREEN;
				break;

			case EItemQuality::Blue:
				BackData = BagDef::WARE_COLOR_BLUE;
				break;

			case EItemQuality::Red:
				BackData = BagDef::WARE_COLOR_RED;
				break;

			case EItemQuality::Purple:
				BackData = BagDef::WARE_COLOR_PURPLE;
				break;

			case EItemQuality::Gold:
				BackData = BagDef::WARE_COLOR_GOLDEN;
				break;
			default:
				BackData = BagDef::WARE_COLOR_WHITE;
				break;
		}
		return BackData;
	}

	FLinearColor GetItemQuality(EItemQuality ItemQuality, float Apha)
	{
		FString ColorStr = GetItemColorStr(ItemQuality);
		FLinearColor BackData = Neon::FromSRGBColor(FColor::FromHex(ColorStr));
		BackData.A = Apha;
		return BackData;
	}

	FLinearColor GetLinearColor(FString ColorStr)
	{
		FLinearColor BackData = Neon::FromSRGBColor(FColor::FromHex(ColorStr));
		return BackData;
	}

	FString GetItemBgIcon(EItemQuality ItemQuality)
	{
		FString BackData;
		switch (ItemQuality)
		{
			case EItemQuality::White:
				BackData = "item_box_White";
				break;

			case EItemQuality::Green:
				BackData = "item_box_green";
				break;

			case EItemQuality::Blue:
				BackData = "item_box_Blue"; 
				break;

			case EItemQuality::Red:
				BackData = "item_box_red";
				break;

			case EItemQuality::Purple:
				BackData = "item_box_Purple";
				break;

			case EItemQuality::Gold:
				BackData = "item_box_Gold";
				break;
			default:
				BackData = "item_box_White";
				break;
		}
		return BackData;
	}

	FName GetItemTypeIcon(EItemType ItemType)
	{
		FName BackData;
		switch (ItemType)
		{
			case EItemType::Weapon:
				BackData = n"itemtype_weapon";
				break;

			case EItemType::CureHp:
				BackData = n"itemtype_charger";
				break;

			case EItemType::Currency:
				BackData = n"itemtype_consumables";
				break;

			case EItemType::Supply:
				BackData = n"itemtype_building";
				break;

			case EItemType::Skin:
				BackData = n"itemtype_charger";
				break;

			case EItemType::Character:
				BackData = n"itemtype_charger";
				break;

			default:
				BackData = n"itemtype_consumables";
				break;
		}
		return BackData;
	}

	bool PlayerIsDeath()
	{
		bool bBackData = false;
		ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
		if (PlayerController != nullptr)
		{
			ALyraPlayerState PlayerState = PlayerController.GetLyraPlayerState();
			if (PlayerState != nullptr)
			{
				bBackData = PlayerState.IsDeath();
			}
		}

		return bBackData;
	}

	void ShowMsgBox(FMsgBoxData& MsgBoxData)
	{
		UBagMgr BagMgr =  UBagMgr::Get();
		if(BagMgr != nullptr)
		{
			BagMgr.ShowMsg(MsgBoxData);
		}
	}

	bool HasMsgOnlyOneType(FString OnlyOneType)
	{
		bool bBackData = false;
		UBagMgr BagMgr =  UBagMgr::Get();
		if(BagMgr != nullptr)
		{
			bBackData = BagMgr.HasMsgOnlyOneType(OnlyOneType);
		}
		return bBackData;
	}

	void OpenBag()
	{
		ActiveBackpackInteractingAbility();
		// UBagMgr BagMgr = UBagMgr::Get();
		// if(BagMgr != nullptr)
		// {
		// 	BagMgr.OpenBag();
		// }
	}

	void CloseBag()
	{
		CancelBackpackInteractingAbility();
		// UBagMgr BagMgr = UBagMgr::Get();
		// if(BagMgr != nullptr)
		// {
		// 	BagMgr.CloseBagPanel();
		// }
	}

//# region 背包数据埋点
	TSet<EItemDetailType> _GetBulletTypeSet()
	{
		TSet<EItemDetailType> _TargetBulletType;
		_TargetBulletType.Add(EItemDetailType::Small_Weapon_Bullet);
		_TargetBulletType.Add(EItemDetailType::Heavy_Weapon_Bullet);

		return _TargetBulletType;
	}

    TMap<int32, int32> _GetBringInItemListDic(TArray<FDsItemExportData> InBackpackList)
    {
		TSet<EItemDetailType> _TargetBulletType = _GetBulletTypeSet();
        TMap<int32, int32> TmpDic;
        for(auto ItemData : InBackpackList)
        {
            int32 ItemID = ItemData.ItemCfgID;
            int32 CurCount = ItemData.ItemNum;
            int32 CurDuraitity = ItemData.CurDuraitity;
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemID);

            //子弹
            if(_TargetBulletType.Contains(ItemCfg.DetailType))
            {
                if(TmpDic.Contains(ItemID))
                {
                    TmpDic[ItemID] += CurCount * CurDuraitity;
                }
                else
                {
                    TmpDic.Add(ItemID, CurCount * CurDuraitity);
                }
            }
            else
            {
                if(TmpDic.Contains(ItemID))
                {
                    TmpDic[ItemID] += CurCount;
                }
                else
                {
                    TmpDic.Add(ItemID, CurCount);
                }
            }
        }

        return TmpDic;
    }

	int32 _CaculateItemListValue(TMap<int32, int32> ItemId2NumDic)
	{
		int32 TotalValue = 0;
		if(ItemId2NumDic.IsEmpty()) return TotalValue;
		TSet<EItemDetailType> _TargetBulletType = _GetBulletTypeSet();
		for(auto KV : ItemId2NumDic)
		{
			int32 ItemCfgId = KV.GetKey();
			int32 ItemNum = KV.GetValue();
			FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemCfgId);
			if(_TargetBulletType.Contains(ItemCfg.DetailType))
			{
				if(ItemCfg.MaxDurability > 0)
				{
					TotalValue += Math::CeilToInt(float(ItemCfg.BaseCoinValue * ItemNum) / float(ItemCfg.MaxDurability));
				}
			}
			else
			{
				TotalValue += ItemCfg.BaseCoinValue * ItemNum;
			}
		}

		return TotalValue;
	}

	//获取带入物品列表
	TMap<int32, int32> GetPrimaryBackpackList(int64 InPlayerUID)
	{	
		TMap<int32, int32> ItemId2NumDic;
		UBackpackComponent BackpackComponent = GetBackpackComponentByPlayerUID(InPlayerUID);
		if(BackpackComponent !=nullptr)
		{
			TArray<FDsItemExportData> PrimaryBackpackList;
			BackpackComponent.GetPrimaryBackpackList(PrimaryBackpackList);
			ItemId2NumDic = _GetBringInItemListDic(PrimaryBackpackList);
			
		}
		return ItemId2NumDic;
	}

	//获取带入物品总购买价值
	int32 GetPrimaryBackpackListValue(int64 InPlayerUID)
	{
		TMap<int32, int32> ItemId2NumDic = GetPrimaryBackpackList(InPlayerUID);
		int32 TotalValue = _CaculateItemListValue(ItemId2NumDic);
		return TotalValue;
	}

    TMap<int32, int32> _GetBringOutItemListDic(TArray<UBackpackItemEntry> InBackpackList)
    {
		TSet<EItemDetailType> _TargetBulletType = _GetBulletTypeSet();
        TMap<int32, int32> TmpDic;
        for(auto ItemData : InBackpackList)
        {
            int32 ItemID = ItemData.GetItemID();
            int32 CurCount = ItemData.GetEntryStackCount();
            int32 CurDuraitity = ItemData.GetDuraitity();
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemID);
			Log(f"_GetBringOutItemListDic ItemID:{ItemID} CurCount:{CurCount} CurDuraitity:{CurDuraitity}");

            //子弹
            if(_TargetBulletType.Contains(ItemCfg.DetailType))
            {
                if(TmpDic.Contains(ItemID))
                {
                    TmpDic[ItemID] += CurCount * CurDuraitity;
                }
                else
                {
                    TmpDic.Add(ItemID, CurCount * CurDuraitity);
                }
            }
            else
            {
                if(TmpDic.Contains(ItemID))
                {
                    TmpDic[ItemID] += CurCount;
                }
                else
                {
                    TmpDic.Add(ItemID, CurCount);
                }
            }
        }

        return TmpDic;
    }

	//获取个人背包带出物品列表
	TMap<int32, int32> GetPersonalBagBringOutList(int64 InPlayerUID, EGameOverReson Reason)
	{
		TMap<int32, int32> ItemId2NumDic;
		EEvacuationResult Result = BagUtil::GetEvacuationResult(InPlayerUID);
		if(Reason != EGameOverReson::WIN || Result != EEvacuationResult::Success)
		{
			return ItemId2NumDic;
		}
		UBackpackComponent BackpackComponent = GetBackpackComponentByPlayerUID(InPlayerUID);
		if(BackpackComponent !=nullptr)
		{
			TArray<UBackpackItemEntry> ItemList = BackpackComponent.GetBagItemEntryList(EItemSourceType::Type_Bag);
			ItemId2NumDic = _GetBringOutItemListDic(ItemList);
			
		}
		return ItemId2NumDic;
	}

	//获取个人背包带出物品价值
	int32 GetPersonalBagBringOutValue(int64 InPlayerUID, EGameOverReson Reason)
	{
		EEvacuationResult Result = BagUtil::GetEvacuationResult(InPlayerUID);
		if(Reason != EGameOverReson::WIN || Result !=EEvacuationResult::Success)
		{
			return 0;
		}
		TMap<int32, int32> ItemId2NumDic = GetPersonalBagBringOutList(InPlayerUID, Reason);
		int32 TotalValue = _CaculateItemListValue(ItemId2NumDic);
		return TotalValue;
	}

	//获取共享背包带出物品列表
	TMap<int32, int32> GetSharedBagBringOutList(int64 InPlayerUID, EGameOverReson Reason)
	{
		TMap<int32, int32> ItemId2NumDic;
		EEvacuationResult Result = GetEvacuationResult(InPlayerUID);
		if(Reason != EGameOverReson::WIN || Result !=EEvacuationResult::Success)
		{
			return ItemId2NumDic;
		}
		UBackpackComponent BackpackComponent = GetBackpackComponentByPlayerUID(InPlayerUID);
		if(BackpackComponent !=nullptr)
		{
			TArray<UBackpackItemEntry> ItemList = BackpackComponent.GetBagItemEntryList(EItemSourceType::Type_SharedBag);
			ItemId2NumDic = _GetBringOutItemListDic(ItemList);
			
		}
		return ItemId2NumDic;
	}

	//获取共享背包带出物品价值
	int32 GetSharedBagBringOutValue(int64 InPlayerUID, EGameOverReson Reason)
	{
		EEvacuationResult Result = GetEvacuationResult(InPlayerUID);
		if(Reason != EGameOverReson::WIN || Result !=EEvacuationResult::Success)
		{
			return 0;
		}

		UBackpackComponent BackpackComponent = GetBackpackComponentByPlayerUID(InPlayerUID);
		if(BackpackComponent !=nullptr)
		{
			TArray<UBackpackItemEntry> ItemList = BackpackComponent.GetBagItemEntryList(EItemSourceType::Type_SharedBag);
			int32 SharedBagValue = _GetSharedBagBringOutTotalValue(ItemList);
			return SharedBagValue;
		}

		return 0;
	}

	int32 _GetSharedBagBringOutTotalValue(TArray<UBackpackItemEntry> ItemList)
	{
		if(ItemList.IsEmpty()) 
		{
			return 0;
		}

		int32 TotalValue = 0;
		for(auto Item : ItemList)
		{
			FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(Item.GetItemID());
			if(ItemCfg.ID > 0)
			{
				TotalValue += ItemCfg.sells * Item.GetEntryStackCount();
			}
		}

		return TotalValue;
	}

	//获取共享背包团队价值
	int32 GetSharedBagTotalValue(EGameOverReson Reason)
	{
		if(Reason != EGameOverReson::WIN)
		{
			return 0;
		}
		TMap<int64, UBackpackComponent> BackpackComponentMap = GetBackpackComponentMap();
		int32 TotalValue = 0;
		for(auto KV : BackpackComponentMap)
		{
			int64 PlayerUID = KV.GetKey();
			UBackpackComponent BackpackComponent = KV.GetValue();
			
			EEvacuationResult Result = GetEvacuationResult(PlayerUID);
			if(BackpackComponent !=nullptr && Reason == EGameOverReson::WIN && Result == EEvacuationResult::Success)
			{
				TArray<UBackpackItemEntry> ItemList = BackpackComponent.GetBagItemEntryList(EItemSourceType::Type_SharedBag);
				TotalValue += _GetSharedBagBringOutTotalValue(ItemList);
			}
		}

		return TotalValue;
	}

	//获取个人分赃收益
	int32 GetSharedBagPersonValue(int64 InPlayerUID, EGameOverReson Reason)
	{
		EEvacuationResult Result = GetEvacuationResult(InPlayerUID);
		if(Reason != EGameOverReson::WIN || Result != EEvacuationResult::Success)
		{
			return 0;
		}

		int32 AverageValue = BagUtil::GetAverageValue();
		float TaxRateReduce = BagUtil::GetTaxRateReduceByTotalValue();
		float BaseTaxRate = 0;
		// //1.贡献王 2.集体价值 3.团队评分 4.IsMVP
		// bool bIsContributionKing = BagUtil::IsContibutionKing(InPlayerUID);
		// bool bIsMVP = BagUtil::IsMVP(InPlayerUID);
		// ETaskEnGradeType GradeType = UTaskDataProvider::Get().GetEnGradeType();

		//
		// if(bIsContributionKing)
		// {
		//     BaseTaxRate -=0.01;
		// }
		// if(bIsMVP)
		// {
		//     BaseTaxRate -= 0.01;
		// }
		// if(GradeType <=ETaskEnGradeType::S)
		// {
		//     BaseTaxRate -= 0.01;
		// }
		// BaseTaxRate -= TaxRateReduce;
		int32 FinalAverageValue = Math::FloorToInt(AverageValue * (1 - BaseTaxRate));

		return FinalAverageValue;
	}

	//TODO 获取当前对局个人总收益(后面改为个人撤离结果)
	int32 GetCurRoundTotalValue(int64 InPlayerUID, EGameOverReson Reason)
	{
		EEvacuationResult Result = GetEvacuationResult(InPlayerUID);
		if(Reason != EGameOverReson::WIN || Result != EEvacuationResult::Success)
		{
			return 0;
		}

		int32 PersonBagValue = GetPersonalBagBringOutValue(InPlayerUID, Reason);
		int32 FinalAverageValue = GetSharedBagPersonValue(InPlayerUID, Reason);
		//个人带出价值 + 共享背包税后收益
		int32 TotalValue = PersonBagValue + FinalAverageValue;
		return TotalValue;
	}
//# endregion 背包数据埋点

//# region 个人与共享背包
	/**获取局内背包容量 */
	int32 GetBagCapacity(EItemSourceType ItemSourceType)
	{
		int32 Capacity = 99999;
		switch (ItemSourceType)
		{
			case EItemSourceType::None:
			case EItemSourceType::Type_WareHouse:
			case EItemSourceType::Type_LightBulletBag:
				Capacity = GlobalCfgUtil::GlobalConfigBackpackParameters.light_ammo_backpack_slot_limit;//TODO 轻型子弹背包容量
				break;
			case EItemSourceType::Type_HeavyBulletBag:
				Capacity = GlobalCfgUtil::GlobalConfigBackpackParameters.heavy_ammo_backpack_slot_limit;//TODO 重型子弹背包容量
				break;
			case EItemSourceType::Type_Bag:
				Capacity = GlobalCfgUtil::GlobalConfigBackpackParameters.personal_backpack_default_slots;//TODO 待扩展个人背包容量
				break; 
			case EItemSourceType::Type_SharedBag:
				Capacity = GlobalCfgUtil::GlobalConfigBackpackParameters.shared_backpack_default_slots; //TODO 待扩展共享背包容量 
				break;
			default:
				break;
		}
		
		return Capacity;
	}

	//获取单个玩家结算数据
	FWholeGameCountData GetWholeCountData(int64 PlayerUID)
	{
		ALyraGameState GS = Cast<ALyraGameState>(Gameplay::GetGameState());
        if(!IsValid(GS))
        {
            return FWholeGameCountData();
        }
        return GS.GetPlayerCountData(PlayerUID);
	}

	//获取撤离结果枚举
	EEvacuationResult GetEvacuationResult(int64 PlayerUID)
	{
		FWholeGameCountData WholeGameCountData = GetWholeCountData(PlayerUID);
		EEvacuationResult Result = WholeGameCountData.bEvacuationSucceed ? EEvacuationResult::Success : EEvacuationResult::Failed;
		//TODO
		Result = EEvacuationResult::Success;
		Log(f"GetEvacuationResult PlayerUID:{PlayerUID} WholeGameCountData:{WholeGameCountData.PlayerUID}");

		return Result;
	}

	//获取玩家结算数据
	TArray<FWholeGameCountData> GetWholeCountDatas()
	{
		TArray<FWholeGameCountData>  WholeGameCountDatas;
		ALyraGameState GS = Cast<ALyraGameState>(Gameplay::GetGameState());
        if(!IsValid(GS))
        {
            return WholeGameCountDatas;
        }
        WholeGameCountDatas= GS.GetPlayerCountDatas();

        int32 Size = WholeGameCountDatas.Num();
        for(int32 i = 0; i < Size - 1; ++i)
        {
            int32 MaxIndex = i;
            for(int32 j = i + 1; j < Size; ++j)
            {   
                if(WholeGameCountDatas[MaxIndex].WholeGameDamage < WholeGameCountDatas[j].WholeGameDamage)
                {
                    MaxIndex = j;
                }
                if(Math::IsNearlyEqual(WholeGameCountDatas[MaxIndex].WholeGameDamage, WholeGameCountDatas[j].WholeGameDamage, 0.00001) && WholeGameCountDatas[MaxIndex].PlayerUID > WholeGameCountDatas[j].PlayerUID)
                {
                    MaxIndex = j;
                }
            }
            if(MaxIndex != i)
            {
                WholeGameCountDatas.Swap(MaxIndex, i);
            }
        }

		int32 LowDeathCount = MAX_int32;
        float MaxDamage = -1;
        int32 MaxKills = -1;
        float MaxHealing = -1;
        int32 LowDeathCountIndex = -1;
        int32 MaxDamageIndex  = -1;
        int32 MaxKillsIndex  = -1;
        int32 MaxHealingIndex  = -1;
        for(int32 i = 0; i < Size; ++i)
        {
            if(WholeGameCountDatas[i].WholeGameDamage > MaxDamage)
            {
                MaxDamage = WholeGameCountDatas[i].WholeGameDamage;
                MaxDamageIndex = i;
            }
            if(WholeGameCountDatas[i].WholeGameKills > MaxKills)
            {
                MaxKills = WholeGameCountDatas[i].WholeGameKills;
                MaxKillsIndex = i;
            }
            if(WholeGameCountDatas[i].WholeGameHealing > MaxHealing)
            {
                MaxHealing = WholeGameCountDatas[i].WholeGameHealing;
                MaxHealingIndex = i;
            }
            if(WholeGameCountDatas[i].DeathCount < LowDeathCount)
            {
                LowDeathCount = WholeGameCountDatas[i].DeathCount;
                LowDeathCountIndex = i;
            }
        }
        
        for(int32 i = 0; i < Size; ++i)
        {
            WholeGameCountDatas[i].IsMVP = i == MaxDamageIndex;
            WholeGameCountDatas[i].bHighestWholeGameDamage = (MaxDamage > 0) && Math::IsNearlyEqual(WholeGameCountDatas[i].WholeGameDamage, MaxDamage);
            WholeGameCountDatas[i].bHighestWholeGameKills =  (MaxKills > 0) && WholeGameCountDatas[i].WholeGameKills == MaxKills;
            WholeGameCountDatas[i].bHighestWholeGameHealing = (MaxHealing > 0) && Math::IsNearlyEqual(WholeGameCountDatas[i].WholeGameHealing, MaxHealing);
            WholeGameCountDatas[i].bLowestDeathCount = WholeGameCountDatas[i].DeathCount == LowDeathCountIndex;
        }

		return WholeGameCountDatas;
	}

	//是否是MVP
	bool IsMVP(int64 InPlayerUID)
	{
		TArray<FWholeGameCountData> WholeGameCountDatas = GetWholeCountDatas();
		for(auto WholeGameCountData : WholeGameCountDatas)
		{
			if(WholeGameCountData.PlayerUID == InPlayerUID)
			{
				return WholeGameCountData.IsMVP;
			}
		}

		return false;
	}

	/**是否显示个人背包收获价值 */
	bool IsShowPersonalBagValue()
	{
		return GlobalCfgUtil::GlobalConfigBackpackParameters.personal_backpack_showgetvalue_switch == 1;
	}

	bool IsShowSharedBagValue()
	{
		return GlobalCfgUtil::GlobalConfigBackpackParameters.shared_backpack_showgetvalue_switch == 1;
	}

	/**获取个人背包单格限重 */
	int32 GetPersonBagItemWeightLimit()
	{
		return GlobalCfgUtil::GlobalConfigBackpackParameters.personal_backpack_single_item_max_weight;
	}

	/**获取个人背包物品类型限制 */
	TSet<EItemDetailType> GetPersonBagItemTypeLimit()
	{
		TSet<EItemDetailType> TargetItemType;
		for(auto ItemTypeID : GlobalCfgUtil::GlobalConfigBackpackParameters.personal_backpack_item_type)
		{
			TargetItemType.Add(EItemDetailType(ItemTypeID));
		}

		return TargetItemType;
	}

	/**获取共享背包总限重 */
	int32 GetSharedBagTotalWeightLimit()
	{
		return GlobalCfgUtil::GlobalConfigBackpackParameters.shared_backpack_grade_3_weight;
	}

	/**是否可以添加进个人背包 */
	bool CanAddToPersonBag(int32 ItemCfgId)
	{
		FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemCfgId);
		TSet<EItemDetailType> TargetItemType = GetPersonBagItemTypeLimit();
		if(TargetItemType.Contains(ItemCfg.DetailType))
		{
			return true;
		}

		return false;
	}

	//获取集体价值减税
	float32 GetTaxRateReduceByTotalValue()
	{
		int32 TotalSharedValue = GetBagTotalValue(EItemSourceType::Type_SharedBag);
		float32 TaxRateReduce = 0;
		if(TotalSharedValue >= 60000)
		{
			TaxRateReduce = -0.03;
		}
		else if(TotalSharedValue >= 40000)
		{
			TaxRateReduce = -0.02;
		}
		if(TotalSharedValue >=20000)
		{
			TaxRateReduce = -0.01;
		}

		return TaxRateReduce;
	}

	//是否是贡献王
	bool IsContibutionKing(int64 InPlayerUID)
	{	
		if(InPlayerUID <=0) return false;

		TMap<int64, int32> PlayerContibutieValue = GetSharedValueMap();
		if(PlayerContibutieValue.IsEmpty() || !PlayerContibutieValue.Contains(InPlayerUID)) return false;
		
		bool bIsKing = true;
		for(auto KV : PlayerContibutieValue)
		{
			if(PlayerContibutieValue[InPlayerUID] < KV.GetValue())
			{
				bIsKing = false;
			}
		}

		return bIsKing;
	}

	
	//获取每个人的贡献值
	TMap<int64, int32> GetSharedValueMap()
	{
		TMap<int64, int32> PlayerContibutieValue;
        TArray<TObjectPtr<APlayerState>> PlayerArray = GetAllPlayerState();
        for(auto PlayState : PlayerArray)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(PlayState.Get());
            auto BackpackComp = LPS.GetComponentByClass(UBackpackComponent);
            if(BackpackComp !=nullptr)
            {
				int64 PlayerUID = LPS.GetPlayerUID();
				TArray<UBackpackItemEntry> ItemList = BackpackComp.GetBagItemEntryList(EItemSourceType::Type_SharedBag);
				int32 TotalValue = GetCurBagTotalValue(ItemList);
                PlayerContibutieValue.Add(PlayerUID, TotalValue);
            }
        }

		return PlayerContibutieValue;
	}

	//获取平均售卖价值
	int32 GetAverageValue(EItemSourceType InSourceType = EItemSourceType::Type_SharedBag)
	{
		ALyraGameState GS = Cast<ALyraGameState>(Gameplay::GetGameState());
        if(!IsValid(GS))
        {
            return 0;
        }
        TArray<FWholeGameCountData> WholeGameCountDatas = GS.GetPlayerCountDatas();
        int32 PlayerNum = WholeGameCountDatas.Num();
		Log(f"BagUtil GetAverageValue: PlayerNum：{PlayerNum}");
		if(PlayerNum > 4)
		{
			PlayerNum = 4;
		}
		int32 AverageValue = Math::FloorToInt(float(GetBagTotalValue(InSourceType)) / float(PlayerNum));
		Log(f"BagUtil GetAverageValue: {AverageValue}");
		
		return AverageValue;
	}

	//获取背包总售卖价值
	int32 GetBagTotalValue(EItemSourceType ItemSourceType = EItemSourceType::Type_SharedBag)
	{
		TMap<int64, UBackpackComponent> BackpackComponentArr = GetBackpackComponentMap();
		int32 TotalValue = 0;
		for(auto KV : BackpackComponentArr)
		{
			int64 PlayerUID = KV.GetKey();
			UBackpackComponent BackpackComponent = KV.GetValue();

			EEvacuationResult Result = GetEvacuationResult(PlayerUID);
			if(BackpackComponent !=nullptr && Result == EEvacuationResult::Success)
			{
				TArray<UBackpackItemEntry> ItemList = BackpackComponent.GetBagItemEntryList(ItemSourceType);
				TotalValue += GetCurBagTotalValue(ItemList);
			}
		}

		Log(f"BagUtil GetBagTotalValue: {TotalValue} ");
		return TotalValue;
	}

	/**获取当前背包总售卖价值 */
	int32 GetCurBagTotalValue(TArray<UBackpackItemEntry> ItemList)
	{
		if(ItemList.IsEmpty()) 
		{
			return 0;
		}

		int32 TotalValue = 0;
		for(auto Item : ItemList)
		{
			FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(Item.GetItemID());
			if(ItemCfg.ID > 0)
			{
				TotalValue += ItemCfg.sells * Item.GetEntryStackCount();
			}
		}

		return TotalValue;
	}

	/**获取当前背包重量 */
	int32 GetBagTotalWeight(TArray<UBackpackItemEntry> ItemList)
	{
		if(ItemList.IsEmpty()) 
		{
			return 0;
		}

		int32 TotalWeight = 0;
		for(auto Item : ItemList)
		{
			FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(Item.GetItemID());
			if(ItemCfg.ID > 0)
			{
				TotalWeight += ItemCfg.Weight;
			}
		}

		return TotalWeight;
	}

// #endregion 个人与共享背包

	void ApplyAddItem(int BoxIndex,int32 ItemID, int32 Amount, int32 PosIndex, EItemSourceType ItemSourceType)
	{
		
		UPickContain PickContainWnd = Cast<UPickContain>(ViewUtil::GetWndBaseByWndName(GameMainWndName::PickContain));
		if(PickContainWnd == nullptr)
		{
			return;	
		}
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());

        EItemSourceType SourceType = BackpackComponent.GetCorrectionItemSourceType(ItemID, ItemSourceType);
        if(!BackpackComponent.IsCanPutInBackpack(ItemID, SourceType))
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_CantPutInBag"));
            return;
        }

		if(PickContainWnd.BoxContain != nullptr)
		{
			ALyraCharacter LyraCharacter = TaskUtil::GetLyraCharacter();
			PickContainWnd.BoxContain.Get().ApplyAddItem(LyraCharacter,BoxIndex,ItemID,Amount,PosIndex, SourceType);
		}
	}

	//将物品从背包移到宝箱
	void ApplySwitchItemBagToBox(int BoxIndex,int ItemUID,  int32 ItemID, int32 Amount, int32 PosIndex, EItemSourceType ItemSourceType)
	{
		UPickContain PickContainWnd = Cast<UPickContain>(ViewUtil::GetWndBaseByWndName(GameMainWndName::PickContain));
		if(PickContainWnd == nullptr)
		{
			return;	
		}

        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
		if(!IsValid(BackpackComponent)) return;

        EItemSourceType SourceType = BackpackComponent.GetCorrectionItemSourceType(ItemID, ItemSourceType);
        if(!BackpackComponent.IsCanPutInBackpack(ItemID, SourceType))
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_CantPutInBag"));
            return;
        }

		if(PickContainWnd.BoxContain != nullptr)
		{
			ANeonBoxContain_as CurBoxContain = Cast<ANeonBoxContain_as>(PickContainWnd.BoxContain.Get());
			BackpackComponent.SwitchItemBagToBox(CurBoxContain, BoxIndex,ItemUID, ItemID, Amount, PosIndex, SourceType);
		}
	}

	bool CheckItemUIDValid(int32 ItemUID, EItemSourceType ItemSourceType)
	{
		UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
		if(!IsValid(BackpackComponent)) return false;

		return BackpackComponent.CheckItemUIDValid(ItemUID, ItemSourceType);
	}

	void ShowItemTips(FItemTipData ItemTipData)
	{
		auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        // 1, 数据暂存
        auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::ItemTip);
        auto WndData = Cast<UItemTipWndData>(CreatedWndData);
        WndData.ItemTipData = ItemTipData;
        // 2，异步创建UI
        auto HoverTipWnd = Cast<UItemTip>(WndMgr.GetWnd(GameMainWndName::ItemTip));
        if(HoverTipWnd != nullptr)
        {
            HoverTipWnd.Show();
            HoverTipWnd.SetData(ItemTipData);
        }
        else
        {
            WndMgr.ShowWndAsync(GameMainWndName::ItemTip);
        }
	}

	void HideItemTips()
	{
		ViewUtil::HideWnd(GameMainWndName::ItemTip);
	}

	//超重提示
	void ShowOverWeightTips(int32 InWeight=5)
	{
		int Tmp = InWeight;
		if(InWeight == 5)
		{
			Tmp = GetPersonBagItemWeightLimit();
		}

		FText TxtStr = FText::Format(NeonL10N::GetCodeText("PersonBagLimitTip"), Tmp);
		FCommonHoverTipData TipData;
        TipData.TxtContent = TxtStr;
        ClientGameUitls::ShowCommonHoverTips(TipData);
	}

	void HideOverWeightTips()
    {
        ViewUtil::HideWnd(GameMainWndName::CommonHoverTip);
    }

	
    void ActiveBackpackInteractingAbility()
    {
        ALyraCharacter Character = TaskUtil::GetLyraCharacter();
	        const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr != ItemGlobalGameSetting)
        {
           Neon::TryActiveInteract(Character, ItemGlobalGameSetting.TriggerTag_Interacting_Backpack, EInteractType::None, 0, 0, ItemGlobalGameSetting.BackpackAbilityActionID);
        }
        
    }

    void CancelBackpackInteractingAbility()
    {
        ALyraCharacter Character = TaskUtil::GetLyraCharacter();
		const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr != ItemGlobalGameSetting)
        {
			Neon::CancelAbilitiesByWithTag(Character, ItemGlobalGameSetting.AbilityTag_Interacting_Backpack);
        }
       
    }

}