

enum EShopItemUIDataType
{
	eNone,
	eBuyFromShop,
	eSaleFromDepot,
};

event void FOnInteractAtShopItemEvent(UNeonShopItemWidget Item, int32 Index, EShopItemUIDataType eItemUIDataType);

class UNeonShopItemWidget : UItemWidgetBase
{
	// region REGION 绑定控件
	UPROPERTY(BindWidget)
	private UButton BtnItem;

	UPROPERTY(BindWidget)
	private UImage ImgItemBg; // 品质

	UPROPERTY(BindWidget)
	private UImage ImgItemIcon; // 图标

	UPROPERTY(BindWidget)
	private UImage ImgItemShadow; // 图标阴影

	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtItemName; // 物品名称

	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtItemNum; // 物品数量

	UPROPERTY(BindWidget)
	private UHorizontalBox HBoxPrice; // 价格包裹节点；如需控制价格信息显隐可直接控制这层

	UPROPERTY(BindWidget)
	private UImage ImgIconPrice; // 价格货币图标

	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtPrice; // 物品价格

	UPROPERTY(BindWidget)
	private UCanvasPanel FrameSelect; // 在选中态显示

	UPROPERTY(BindWidget)
	private UCanvasPanel FrameMask; // 在置灰状态下显示

	UPROPERTY(BindWidgetAnim)
	private UWidgetAnimation AnimSelect; // 选中动画

	UPROPERTY(BindWidget)
	private UCanvasPanel FrameDecoLeft;

	UPROPERTY(BindWidget)
	private UCanvasPanel FrameDecoNor;

	UPROPERTY(BindWidget)
	private UCanvasPanel FrameDecoRight;

	UPROPERTY(BindWidget)
	private UCanvasPanel FramePercentage;

	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtPercentage;

	private bool _bIsSelected = false;
	private int _DataIndex = -1;
	private UItem _CurShowItem = nullptr;
	private bool _bIsShowHoverTips = false;
	private EShopItemUIDataType _eDataType = EShopItemUIDataType::eNone;

	FOnInteractAtShopItemEvent OnClickAtShopItem;

	UShopDataSystem ShopMgr = nullptr;
	UNeonDepotDataSubsystem DepotMgr = nullptr;

	UFUNCTION(BlueprintOverride)
	void Construct()
	{
		BtnItem.OnClicked.AddUFunction(this, n"_OnBtnItemClick");
		BtnItem.OnHovered.AddUFunction(this, n"_OnBtnItemHovered");
		BtnItem.OnUnhovered.AddUFunction(this, n"_OnBtnItemUnHovered");

		UNeonClientSysMgr ClientMgr = UNeonClientSysMgr::Get();
		ShopMgr = ClientMgr.ShopDataSys;
		if (!IsValid(ShopMgr))
		{
			Log("UNeonShopItemWidget::Construct ShopMgr is null");
		}

		DepotMgr = ClientMgr.NeonDepotSys;
		if (!IsValid(DepotMgr))
		{
			Log("UNeonShopItemWidget::Construct DepotMgr is null");
		}

		ClientGameUitls::SetMoneyIconBrush(ImgIconPrice, EMoneyType::Common);

		FrameSelect.SetVisibility(ESlateVisibility::Collapsed);
		FramePercentage.SetVisibility(ESlateVisibility::Collapsed);
		TxtItemNum.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	UFUNCTION(BlueprintOverride)
	void Destruct()
	{
		_CurShowItem = nullptr;
		BtnItem.OnClicked.Unbind(this, n"_OnBtnItemClick");
		BtnItem.OnHovered.Unbind(this, n"_OnBtnItemHovered");
		BtnItem.OnUnhovered.Unbind(this, n"_OnBtnItemUnHovered");
	}

	/** 物品点击 */
	UFUNCTION()
	private void _OnBtnItemClick()
	{
		Log(f"UNeonShopItem::OnBtnItemClick, DataIndex:{_DataIndex}");
		if (_DataIndex >= 0 && _eDataType != EShopItemUIDataType::eNone)
		{
			OnClickAtShopItem.Broadcast(this, _DataIndex, _eDataType);
		}
	}

	/** 物品悬停 */
	UFUNCTION()
	private void _OnBtnItemHovered()
	{
		_bIsShowHoverTips = false;
		Log("UNeonShopItem::OnBtnItemHovered");
		if (_eDataType != EShopItemUIDataType::eSaleFromDepot)
			return;

		if (_CurShowItem != nullptr)
		{
			_bIsShowHoverTips = true;
			FCommonHoverTipData TipData;
			TipData.UIResID = ClientGameUitls::GetMoneyIconResID(EMoneyType::Common);
			TipData.TxtContent = StringUtil::FormatInt(_CurShowItem.GetItemBaseCoinValue() * _CurShowItem.GetItemNum());
			ClientGameUitls::ShowCommonHoverTips(TipData);
		}
	}

	UFUNCTION()
	private void _OnBtnItemUnHovered()
	{
		if(_bIsShowHoverTips)
		{
			_bIsShowHoverTips = false;
			ClientGameUitls::HideCommonHoverTips();
		}
	}

	void SetShowAsEmpty(int32 InDataIndex = -1)
	{
		_DataIndex = InDataIndex;
		_eDataType = EShopItemUIDataType::eNone;
		_CurShowItem = nullptr;

		SetMaskShowState(false);
		BtnItem.SetVisibility(ESlateVisibility::Collapsed);
		if (ImgItemBg != nullptr)
		{
			WidgetFunc::SetImageBrushByUIResID(ImgItemBg, n"item_box_default");
		}
	}

	void SetShowAsShopItem(int32 InDataIndex, const FShopItemQueryData& ShopItemData)
	{
		// Log(f"UNeonShopItemWidget.SetShowAsShopItem, DataIndex:{InDataIndex}, GoodsID:{ShopItemData.GoodsCfgID}, MaxBuyNum:{ShopItemData.MaxCanBuyCount}");
		_DataIndex = InDataIndex;
		_eDataType = EShopItemUIDataType::eBuyFromShop;
		_CurShowItem = nullptr;

		BtnItem.SetVisibility(ESlateVisibility::Visible);
		_UpdateItemInfo(ShopItemData.ItemCfgID);

		HBoxPrice.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		int32 Price = DTConfigUtil::GetShopItemCfgByGoodsID(ShopItemData.GoodsCfgID).Price;
		TxtPrice.SetText(FText::AsNumber(Price, FNumberFormattingOptions()));

		SetMaskShowState(ShopItemData.MaxCanBuyCount == 0);

		auto ItemCfg = DTConfigUtil::GetItemCfgByID(ShopItemData.ItemCfgID);
		_SetShowDuarityPercent(ItemCfg.MaxDurability, ItemCfg.MaxDurability);

		TxtItemNum.SetText(FText::AsNumber(ShopItemData.MaxCanBuyCount, FNumberFormattingOptions()));
	}

	void SetShowAsDepotItemToSale(int32 InDataIndex, UItem DepotItem)
	{
		// Log(f"UNeonShopItemWidget.SetShowAsDepotItem, DataIndex:{InDataIndex}, ItemCfgID:{DepotItem.ItemCfgId}");
		_DataIndex = InDataIndex;
		_eDataType = EShopItemUIDataType::eSaleFromDepot;
		_CurShowItem = DepotItem;

		BtnItem.SetVisibility(ESlateVisibility::Visible);
		_UpdateItemInfo(DepotItem.ItemCfgId);

		HBoxPrice.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		TxtPrice.SetText(FText::AsNumber(DepotItem.GetItemConfig().sells, FNumberFormattingOptions()));

		auto DepotDataSys = UNeonClientSysMgr::Get().NeonDepotSys;
		SetMaskShowState(!DepotDataSys.CheckCanSellItem(DepotItem));

		_SetShowDuarityPercent(DepotItem.CurDurability, DepotItem.GetMaxDurability());

		TxtItemNum.SetText(FText::AsNumber(DepotItem.ItemNum, FNumberFormattingOptions()));
	}

	private void _UpdateItemInfo(int32 ItemCfgID)
	{
		auto ItemCfg = DTConfigUtil::GetItemCfgByID(ItemCfgID);

		if (ItemCfg.ID == 0)
		{
			Error(f"UNeonShopItemWidget._UpdateItemInfo, 错误的ItemCfgID：{ItemCfgID}");
			return;
		}

		FName UIResID = ItemCfg.SmallIcon;
		WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, UIResID, true);
		WidgetFunc::SetImageBrushByUIResID(ImgItemShadow, UIResID, true);

		EItemQuality ItemQuality = ItemCfg.Quality;
		FName QualityResID = ItemQaulityUtils::GetIconResIDByItemQuality(ItemQuality);
		WidgetFunc::SetImageBrushByUIResID(ImgItemBg, QualityResID);

		TxtItemName.SetText(ItemCfg.Name);
	}

	// 价格作为附属数据独立控制显示。
	void SetPriceInfo(bool bShowPriceInfo, int32 Price)
	{
		HBoxPrice.SetVisibility(bShowPriceInfo ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);

		if (bShowPriceInfo)
		{
			TxtPrice.SetText(FText::AsNumber(Price, FNumberFormattingOptions()));
		}
	}

	// 物品选中状态
	void SetSelectState(bool bIsSelected)
	{
		if (_bIsSelected != bIsSelected)
		{
			FrameSelect.SetVisibility(bIsSelected ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
			if (bIsSelected)
			{
				PlayAnimation(AnimSelect);
			}
			else
			{
				PlayAnimation(AnimSelect, 0, 1, EUMGSequencePlayMode::Reverse);
			}
		}
		_bIsSelected = bIsSelected;
	}

	void SetMaskShowState(bool bShowMask)
	{
		FrameMask.SetVisibility(bShowMask ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	void SetDecorateTag(int32 DecoTag)
	{
		FrameDecoLeft.SetVisibility(DecoTag < 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		FrameDecoNor.SetVisibility(DecoTag <= 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		FrameDecoRight.SetVisibility(DecoTag > 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	void _SetShowDuarityPercent(int32 CurDur, int32 MaxDur)
	{
		auto bShowDur = MaxDur > 0 && CurDur < MaxDur;
		FramePercentage.SetVisibility(bShowDur ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);

		if (bShowDur)
		{
			int32 Percent = Math::IntegerDivisionTrunc(100 * CurDur, MaxDur);
			TxtPercentage.SetText(FText::FromString(FString::Format("{0}%", Percent)));
		}
	}
}