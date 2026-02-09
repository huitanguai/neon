class UCommonBackBtn : UUserWidget
{
	UPROPERTY(BindWidget)
	UNButton Button;

	UPROPERTY(BindWidget)
	UHorizontalBox HorizontalBox;

	UPROPERTY(BindWidget)
	UImage Image;

	UPROPERTY(BindWidget)
	UCommonTextBlock CommonTextBlock;

	// UPROPERTY(BindWidget)
	// UNamedSlot NamedSlot;

	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|NamedSlot", Meta = (AllowPrivateAccess = "true", DisplayPriority = 0))
	// private bool bIsShowNamedSlot = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Horizontal", Meta = (AllowPrivateAccess = "true", DisplayPriority = 0))
	private FMargin HorPadding;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Horizontal", Meta = (AllowPrivateAccess = "true", DisplayPriority = 0))
	private EHorizontalAlignment HorAlignment;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Horizontal", Meta = (AllowPrivateAccess = "true", DisplayPriority = 0))
	private EVerticalAlignment VerAlignment;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|NBtn", Meta = (ToolTip = "", AllowPrivateAccess = "true"))
	private FButtonStyle BtnStyle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|NBtn", Meta = (ToolTip = "", AllowPrivateAccess = "true"))
	private FLinearColor BtnColorAndOpacity = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|NBtn", Meta = (ToolTip = "", AllowPrivateAccess = "true"))
	private FLinearColor BtnBackgroundColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|NBtn", Meta = (ToolTip = "", AllowPrivateAccess = "true", AllowedClasses = "/Script/AkAudio.AkAudioEvent"))
	private FSoftObjectPath BtnClickedSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|NBtn", Meta = (ToolTip = "", AllowPrivateAccess = "true", AllowedClasses = "/Script/AkAudio.AkAudioEvent"))
	private FSoftObjectPath BtnHoveredSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Text", Meta = (ToolTip = "本文内容", AllowPrivateAccess = "true", DisplayPriority = 0))
	private FText TxtContent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Text", Meta = (ToolTip = "", AllowPrivateAccess = "true"))
	private FMargin TxtPadding;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Text", Meta = (ToolTip = "", AllowPrivateAccess = "true"))
	private FSlateFontInfo TxtFontStyle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Text", Meta = (ToolTip = "", AllowPrivateAccess = "true"))
	private FSlateChildSize TxtSlotSize;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Text", Meta = (ToolTip = "", AllowPrivateAccess = "true"))
	private ETextJustify TxtJustify;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Text", Meta = (ToolTip = "", AllowPrivateAccess = "true"))
	private ETextOverflowPolicy TxtOverflowPolicy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Text", Meta = (ToolTip = "", AllowPrivateAccess = "true"))
	private FSlateColor DefaultTxtColor = FSlateColor(FLinearColor::White);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Text", Meta = (ToolTip = "", AllowPrivateAccess = "true"))
	private bool bIsClickSetTxtColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Text", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = bIsClickSetTxtColor))
	private FSlateColor PressedTxtColor = FSlateColor(FLinearColor::White);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Text", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = bIsClickSetTxtColor))
	private FSlateColor HoverTxtColor = FSlateColor(FLinearColor::White);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Text", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = bIsClickSetTxtColor))
	private FSlateColor DisableTxtColor = FSlateColor(FLinearColor::White);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true"))
	private bool bIsShowImage = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = bIsShowImage))
	private TSoftObjectPtr<UTexture2D> NormalImgIcon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = bIsShowImage))
	private FLinearColor DefaultImageColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = bIsShowImage))
	private FVector2D ImgRenderScale = FVector2D(1, 1);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = bIsShowImage))
	private FMargin ImgPadding;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = bIsShowImage))
	private bool bIsClickSetImgColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = "bIsShowImage && bIsClickSetImgColor"))
	private FLinearColor HoverImageColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = "bIsShowImage && bIsClickSetImgColor"))
	private FLinearColor PressedImageColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = "bIsShowImage && bIsClickSetImgColor"))
	private FLinearColor DisableImageColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = bIsShowImage))
	private bool bIsClickSetImage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = "bIsShowImage && bIsClickSetImage"))
	private TSoftObjectPtr<UTexture2D> HoverImgIcon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = "bIsShowImage && bIsClickSetImage"))
	private TSoftObjectPtr<UTexture2D> PressedImgIcon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GroupBtn|Image", Meta = (ToolTip = "", AllowPrivateAccess = "true", EditCondition = "bIsShowImage && bIsClickSetImage"))
	private TSoftObjectPtr<UTexture2D> DisableImgIcon;

	private ENBtnStyleState CurStyleState = ENBtnStyleState::BSS_Normal;

	UFUNCTION(BlueprintOverride)
	void PreConstruct(bool IsDesignTime)
	{
		//ViewUtil::SetActive(NamedSlot, bIsShowNamedSlot);
		SetHorizontal();
		SetButtonCfg();
		SetTxtCfg();
		SetImageCfg();
	}

	UFUNCTION(BlueprintOverride)
	void Construct()
	{
		Button.OnNBtnStyleStateEvent.AddUFunction(this, n"OnBtnStyleChangeEvt");
	}

	UFUNCTION(BlueprintOverride)
	void Destruct()
	{
		Button.OnNBtnStyleStateEvent.Unbind(this, n"OnBtnStyleChangeEvt");
	}

	void SetBtnIsEnabled(bool bEnabled)
	{
		Button.SetIsEnabled(bEnabled);
	}

	// 支持富文本
	void SetNameFromStr(FString NameStr)
	{
		CommonTextBlock.SetText(FText::FromString(NameStr));
	}

	// 普通文本
	void SetName(FText TxtStr)
	{
		CommonTextBlock.SetText(TxtStr);
	}

	UFUNCTION()
	void OnBtnStyleChangeEvt(ENBtnStyleState NewState)
	{
		if (CurStyleState != NewState)
		{
			CurStyleState = NewState;
			UpdateImageStyle();
			UpdateTextStyle();
		}
	}

	private void SetHorizontal()
	{
		UButtonSlot BtnSlot = Cast<UButtonSlot>(HorizontalBox.Slot);
		if (IsValid(BtnSlot))
		{
			BtnSlot.SetPadding(HorPadding);
			BtnSlot.SetHorizontalAlignment(HorAlignment);
			BtnSlot.SetVerticalAlignment(VerAlignment);
		}
	}

	private void SetButtonCfg()
	{
		Button.SetStyle(BtnStyle);
		Button.SetColorAndOpacity(BtnColorAndOpacity);
		Button.SetBackgroundColor(BtnBackgroundColor);
		if (BtnClickedSound.IsValid())
		{
			Button.SetClickedSoundSoftObjectPath(BtnClickedSound);
		}
		if (BtnClickedSound.IsValid())
		{
			Button.SetHoveredSoundSoftObjectPath(BtnHoveredSound);
		}
	}

	private void SetTxtCfg()
	{
		CommonTextBlock.SetText(TxtContent);
		CommonTextBlock.SetColorAndOpacity(DefaultTxtColor);
		UHorizontalBoxSlot BoxSlot = Cast<UHorizontalBoxSlot>(CommonTextBlock.Slot);
		if (IsValid(BoxSlot))
		{
			BoxSlot.SetPadding(TxtPadding);
		}
		CommonTextBlock.SetFont(TxtFontStyle);
		CommonTextBlock.SetTextOverflowPolicy(TxtOverflowPolicy);
		CommonTextBlock.SetJustification(TxtJustify);
	}

	private void SetImageCfg()
	{
		ViewUtil::SetActive(Image, bIsShowImage);
		if (!bIsShowImage)
			return;

		Image.SetBrushFromSoftTexture(NormalImgIcon, true);
		Image.SetColorAndOpacity(DefaultImageColor);
		UHorizontalBoxSlot BoxSlot = Cast<UHorizontalBoxSlot>(Image.Slot);
		if (IsValid(BoxSlot))
		{
			BoxSlot.SetPadding(ImgPadding);
		}
		Image.SetRenderScale(ImgRenderScale);
	}

	private void UpdateImageStyle()
	{
		if (bIsClickSetImgColor)
		{
			FLinearColor Color;
			switch (CurStyleState)
			{
				case ENBtnStyleState::BSS_Normal:
					Color = DefaultImageColor;
					break;
				case ENBtnStyleState::BSS_Hovered:
					Color = HoverImageColor;
					break;
				case ENBtnStyleState::BSS_Pressed:
					Color = PressedImageColor;
					break;
				case ENBtnStyleState::BSS_Disabled:
					Color = DisableImageColor;
					break;
				default:
					Color = DefaultImageColor;
					break;
			}
			Image.SetColorAndOpacity(Color);
		}
		if (bIsClickSetImage)
		{
			TSoftObjectPtr<UTexture2D> Icon;
			switch (CurStyleState)
			{
				case ENBtnStyleState::BSS_Normal:
					Icon = NormalImgIcon;
					break;
				case ENBtnStyleState::BSS_Hovered:
					Icon = HoverImgIcon;
					break;
				case ENBtnStyleState::BSS_Pressed:
					Icon = PressedImgIcon;
					break;
				case ENBtnStyleState::BSS_Disabled:
					Icon = DisableImgIcon;
					break;
				default:
					Icon = NormalImgIcon;
					break;
			}
			Image.SetBrushFromSoftTexture(Icon);
		}
	}

	private void UpdateTextStyle()
	{
		if (bIsClickSetTxtColor)
		{
			FSlateColor Color;
			switch (CurStyleState)
			{
				case ENBtnStyleState::BSS_Normal:
					Color = DefaultTxtColor;
					break;
				case ENBtnStyleState::BSS_Hovered:
					Color = HoverTxtColor;
					break;
				case ENBtnStyleState::BSS_Pressed:
					Color = PressedTxtColor;
					break;
				case ENBtnStyleState::BSS_Disabled:
					Color = DisableTxtColor;
					break;
				default:
					Color = DefaultTxtColor;
					break;
			}
			CommonTextBlock.SetColorAndOpacity(Color);
		}
	}
}