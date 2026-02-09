class USaleItemToShop : UNeonCommonUserWidgetBase
{
	UPROPERTY(BindWidget)
	private UImage ImgNull;

	UPROPERTY(BindWidget)
	private UCanvasPanel FrameInfo;

	UPROPERTY(BindWidget)
	private UCanvasPanel FrameButton;

	UPROPERTY(BindWidget)
	private UEditableTextBox InputNum;

	UPROPERTY(BindWidget)
	private UImage ImgCurrency;

	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtSale;

	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtPlusTag;

	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtItemName;

	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtItemInfo;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly)
	protected FLinearColor MoneyTextColor_Normal;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly)
	protected FLinearColor MoneyTextColor_Hover ;

	private bool _bIsHoverOnBuyBtn = false;

	UPROPERTY(BindWidget)
	private UImage ImgItemIcon;

	private int32 _CurSaleNum = 0;
	private int32 _MaxSaleCount = 0;
	private int64 _CurItemInstID = 0;
	private int32 _CurItemPrice = 0;

	UFUNCTION(BlueprintOverride)
	private void Construct()
	{
		_bIsHoverOnBuyBtn = false;
		
		Cast<UButton>(this.FindChildWidget(n"BtnAdd")).OnClicked.AddUFunction(this, n"_OnClickAtAddNumBtn");
		Cast<UButton>(this.FindChildWidget(n"BtnMinus")).OnClicked.AddUFunction(this, n"_OnClickAtMinusNumBtn");

		auto BtnSale = Cast<UButton>(this.FindChildWidget(n"BtnSale"));
		BtnSale.OnClicked.AddUFunction(this, n"_OnClickAtSaleBtn");
		BtnSale.OnHovered.AddUFunction(this, n"_OnHoverAtSaleBtn");
		BtnSale.OnUnhovered.AddUFunction(this, n"_OnUnHoverAtSaleBtn");

		InputNum.OnTextCommitted.AddUFunction(this, n"_OnBuyNumTextCommit");
		InputNum.OnTextChanged.AddUFunction(this, n"_OnBuyNumTextChanged");

		ClientGameUitls::SetMoneyIconBrush(ImgCurrency, EMoneyType::Common);
	}

	UFUNCTION()
	private void _OnBuyNumTextCommit(const FText&in NewText, ETextCommit eCommitType)
	{
		//Log(f"_OnBuyNumTextCommit, NewText:{NewText.ToString()}, Type:{eCommitType}");

		auto InputStr = InputNum.GetText().ToString().TrimStartAndEnd();
        if(!InputStr.IsEmpty() && InputStr.IsNumeric())
        {
            _CurSaleNum = String::Conv_StringToInt(InputStr);
        }

		_UpdateSaleCountText();
	}

	UFUNCTION()
	private void _OnBuyNumTextChanged(const FText&in NewText)
	{
		//Log(f"_OnBuyNumTextChanged, NewText:{NewText.ToString()}");

		auto InputStr = InputNum.GetText().ToString().TrimStartAndEnd();
        if(!InputStr.IsEmpty() && InputStr.IsNumeric())
        {
            _CurSaleNum = String::Conv_StringToInt(InputStr);
        }

		_UpdateSaleCountText();
	}

	UFUNCTION()
	private void _OnClickAtAddNumBtn()
	{
		if (_CurSaleNum < _MaxSaleCount)
		{
			_CurSaleNum++;
			_UpdateSaleCountText();
		}
	}

	UFUNCTION()
	private void _OnClickAtMinusNumBtn()
	{
		if (_CurSaleNum > 1)
		{
			_CurSaleNum--;
			_UpdateSaleCountText();
		}
	}

	UFUNCTION()
	private void _OnClickAtSaleBtn()
	{
		if(_CurSaleNum > 0 && _CurSaleNum <= _MaxSaleCount)
		{
			UNeonClientSysMgr::Get().NeonDepotSys.RequestSellItem(_CurItemInstID, _CurSaleNum);
		}
	}

	UFUNCTION()
	private void _OnHoverAtSaleBtn()
	{
		_bIsHoverOnBuyBtn = true;
		_UpdateSaleCountText();
	}

	UFUNCTION()
	private void _OnUnHoverAtSaleBtn()
	{
		_bIsHoverOnBuyBtn = false;
		_UpdateSaleCountText();
	}

	int64 GetCurSelectItemInstID() const
	{
		return _CurItemInstID;
	}

	void ShowWithEmpty()
	{
		ImgNull.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		FrameInfo.SetVisibility(ESlateVisibility::Collapsed);
		FrameButton.SetIsEnabled(false);

		_CurSaleNum = 0;
		_MaxSaleCount = 1;
		_CurItemInstID = 0;
		_CurItemPrice = 0;

		_UpdateSaleCountText();

		TxtPlusTag.SetVisibility(ESlateVisibility::Collapsed);
		ImgCurrency.SetVisibility(ESlateVisibility::Collapsed);
		TxtSale.SetText(NeonL10N::GetCodeText("BtnDesc_Sale"));
	}

	void ShowWithData(UItem CurSelectItem)
	{	
		ImgNull.SetVisibility(ESlateVisibility::Collapsed);
		FrameInfo.SetVisibility(ESlateVisibility::SelfHitTestInvisible);

		auto DepotDataSys = UNeonClientSysMgr::Get().NeonDepotSys;
		FrameButton.SetIsEnabled(DepotDataSys.CheckCanSellItem(CurSelectItem));
		
		_CurSaleNum = 1;
		_MaxSaleCount = CurSelectItem.ItemNum;
		_CurItemInstID = CurSelectItem.ItemInstId;
		_CurItemPrice = CurSelectItem.GetItemConfig().sells;
		_UpdateItemInfo(CurSelectItem.ItemCfgId);

		_UpdateSaleCountText();

		TxtPlusTag.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		ImgCurrency.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	private void _UpdateSaleCountText()
	{
		_CurSaleNum = Math::Clamp(_CurSaleNum, 1, _MaxSaleCount);
		InputNum.SetText(Text::Conv_IntToText(_CurSaleNum, false, false)); // 不使用千分位，否则后续读取时IsNumeric()会失败。

		TxtSale.SetText(FText::AsNumber(_CurItemPrice * _CurSaleNum, FNumberFormattingOptions()));

		TxtSale.SetColorAndOpacity(_bIsHoverOnBuyBtn ? MoneyTextColor_Hover : MoneyTextColor_Normal);

		TxtPlusTag.SetColorAndOpacity(_bIsHoverOnBuyBtn ? MoneyTextColor_Hover : MoneyTextColor_Normal);
	}

	private void _UpdateItemInfo(int32 ItemCfgID)
	{
		auto ItemCfg = DTConfigUtil::GetItemCfgByID(ItemCfgID);
		TxtItemName.SetText(ItemCfg.Name);

		TxtItemInfo.SetText(ItemCfg.DetailedDesc);

		WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, ItemCfg.LargeIcon, true);

	}
}