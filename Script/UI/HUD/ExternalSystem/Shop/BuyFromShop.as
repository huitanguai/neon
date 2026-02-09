class UBuyItemFromShop : UNeonCommonUserWidgetBase
{
	UPROPERTY(BindWidget)
	private UCanvasPanel FrameNull;

	UPROPERTY(BindWidget)
	private UCanvasPanel FrameInfo;

	UPROPERTY(BindWidget)
	private UCanvasPanel FrameButton;

	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtItemName;

	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtItemInfo;

	UPROPERTY(BindWidget)
	private UImage ImgItemIcon;

	UPROPERTY(BindWidget)
	private UEditableTextBox InputNum;

	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtBuy;

	UPROPERTY(BindWidget)
	private UImage ImgCurrency;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly)
	protected FLinearColor MoneyTextColor_LackMoney;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly)
	protected FLinearColor MoneyTextColor_Normal;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly)
	protected FLinearColor MoneyTextColor_Hover ;

	private bool _bIsHoverOnBuyBtn = false;


	private int32 _CurBuyCount = 0;
	private int32 _MaxCanBuyCount = -1;
	private int32 _CurSelectItemGoodsID = 0;
	private int32 _CurItemPrice = 0;

	UFUNCTION(BlueprintOverride)
	private void Construct()
	{
		Cast<UButton>(this.FindChildWidget(n"BtnAdd")).OnClicked.AddUFunction(this, n"_OnClickAtAddNumBtn");
		Cast<UButton>(this.FindChildWidget(n"BtnMinus")).OnClicked.AddUFunction(this, n"_OnClickAtMinusNumBtn");

		auto BtnBuy = Cast<UButton>(this.FindChildWidget(n"BtnBuy"));
		BtnBuy.OnClicked.AddUFunction(this, n"_OnClickAtBuyBtn");
		BtnBuy.OnHovered.AddUFunction(this, n"_OnHoverAtBuyBtn");
		BtnBuy.OnUnhovered.AddUFunction(this, n"_OnUnHoverAtBuyBtn");
		auto BtnRetreat = Cast<UButton>(this.FindChildWidget(n"BtnRetract"));
		BtnRetreat.OnClicked.AddUFunction(this, n"_OnClickAtRetreatBtn");
		BtnRetreat.SetVisibility(ESlateVisibility::Collapsed); // 撤回操作暂时不开发。

		InputNum.OnTextCommitted.AddUFunction(this, n"_OnBuyNumTextCommit");
		InputNum.OnTextChanged.AddUFunction(this, n"_OnBuyNumTextChanged");

		ClientGameUitls::SetMoneyIconBrush(ImgCurrency, EMoneyType::Common);

		_bIsHoverOnBuyBtn = false;
		ShowWithEmpty();
	}

	UFUNCTION(BlueprintOverride)
	private void OnShow()
	{
		_bIsHoverOnBuyBtn = false;
	}

	UFUNCTION()
	private void _OnBuyNumTextCommit(const FText&in NewText, ETextCommit eCommitType)
	{     
		//Log(f"_OnBuyNumTextCommit, NewText:{NewText.ToString()}, Type:{eCommitType}");

		auto InputStr = InputNum.GetText().ToString().TrimStartAndEnd();
		//Warning(f"Input num text:{InputStr}, a:{!InputStr.IsEmpty()}, b:{InputStr.IsNumeric()}");
        if(!InputStr.IsEmpty() && InputStr.IsNumeric())
        {
            _CurBuyCount = String::Conv_StringToInt(InputStr);
        }

        _UpdateBuyCountText();
	}

	UFUNCTION()
	private void _OnBuyNumTextChanged(const FText&in NewText)
	{
		//Log(f"_OnBuyNumTextChanged, NewText:{NewText.ToString()}");
		
		auto InputStr = InputNum.GetText().ToString().TrimStartAndEnd();
		//Warning(f"Input num text:{InputStr}, a:{!InputStr.IsEmpty()}, b:{InputStr.IsNumeric()}");
        if(!InputStr.IsEmpty() && InputStr.IsNumeric())
        {
            _CurBuyCount = String::Conv_StringToInt(InputStr);
        }

		_UpdateBuyCountText();
	}

	UFUNCTION()
	private void _OnClickAtAddNumBtn()
	{
		if (_CurBuyCount < _MaxCanBuyCount)
		{
			_CurBuyCount++;
			_UpdateBuyCountText();
		}
	}

	UFUNCTION()
	private void _OnClickAtMinusNumBtn()
	{
		if (_CurBuyCount > 1)
		{
			_CurBuyCount--;
			_UpdateBuyCountText();
		}
	}

	UFUNCTION()
	private void _OnClickAtBuyBtn()
	{
		if (_CurBuyCount == 0 || _CurBuyCount > _MaxCanBuyCount)
			return;

		UNeonClientSysMgr::Get().ShopDataSys.RequestBuyOneGoodItem(_CurSelectItemGoodsID, _CurBuyCount, true);
	}

	UFUNCTION()
	private void _OnHoverAtBuyBtn()
	{
		_bIsHoverOnBuyBtn = true;
		_UpdateBuyCountText();
	}

	UFUNCTION()
	private void _OnUnHoverAtBuyBtn()
	{
		_bIsHoverOnBuyBtn = false;
		_UpdateBuyCountText();
	}

	UFUNCTION()
	private void _OnClickAtRetreatBtn()
	{
		// 购买撤回，暂时不开发。
	}

	int32 GetCurSelectItemGoodsID() const
	{
		return _CurSelectItemGoodsID;
	}

	void ShowWithEmpty()
	{
		FrameNull.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		FrameInfo.SetVisibility(ESlateVisibility::Collapsed);
		FrameButton.SetIsEnabled(false);

		_CurBuyCount = 0;
		_MaxCanBuyCount = 0;
		_CurItemPrice = 0;
		_CurSelectItemGoodsID = 0;
		_bIsHoverOnBuyBtn = false;
		_UpdateBuyCountText();

		ImgCurrency.SetVisibility(ESlateVisibility::Collapsed);
		TxtBuy.SetColorAndOpacity(MoneyTextColor_Normal);
		TxtBuy.SetText(NeonL10N::GetCodeText("BtnDesc_Buy"));
	}

	void ShowWithData(const FShopItemQueryData& ShopData)
	{
		FrameNull.SetVisibility(ESlateVisibility::Collapsed);
		FrameInfo.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		// Error(f"ShowWithData, Item:{ShopData.ItemCfgID}, CanBuyCount:{ShopData.MaxCanBuyCount}");
		FrameButton.SetIsEnabled(ShopData.MaxCanBuyCount != 0);

		_CurBuyCount = 1;
		_MaxCanBuyCount = ShopData.MaxCanBuyCount;
		_CurSelectItemGoodsID = ShopData.GoodsCfgID;
		_CurItemPrice = DTConfigUtil::GetShopItemCfgByGoodsID(_CurSelectItemGoodsID).Price;
		ImgCurrency.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		_UpdateBuyCountText();
        InputNum.SetHintText(FText::AsNumber(_MaxCanBuyCount, FNumberFormattingOptions()));

		_UpdateItemInfo(ShopData.ItemCfgID);
	}

	private void _UpdateBuyCountText()
	{
		//Warning(f"SetBuycount:{_CurBuyCount}, Max:{_MaxCanBuyCount}");
		_CurBuyCount = Math::Clamp(_CurBuyCount, 1, _MaxCanBuyCount);
		InputNum.SetText(Text::Conv_IntToText(_CurBuyCount, false, false)); // 不使用FText::AsNumber,否则插入千分位后会导致InputStr无法识别。
		
		
		auto CostMoney = _CurBuyCount * _CurItemPrice;
		auto CurMoney = ClientGameUitls::GetMoneyCount(EMoneyType::Common);
		if(CostMoney > CurMoney)
		{
			TxtBuy.SetColorAndOpacity(MoneyTextColor_LackMoney);
		}
		else
		{
			TxtBuy.SetColorAndOpacity(_bIsHoverOnBuyBtn ? MoneyTextColor_Hover : MoneyTextColor_Normal);
		}
		
		
		TxtBuy.SetText(FText::AsNumber(CostMoney, FNumberFormattingOptions()));
	}

	private void _UpdateItemInfo(int32 ItemCfgID)
	{
		auto ItemCfg = DTConfigUtil::GetItemCfgByID(ItemCfgID);
		TxtItemName.SetText(ItemCfg.Name);

		TxtItemInfo.SetText(ItemCfg.DetailedDesc);

		WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, ItemCfg.LargeIcon, true);
	}
}