
UCLASS()
class UMsgBox :UWndBase
{
	FMsgBoxData MsgBoxData;

	//UPROPERTY(BindWidget)
	URichTextBox MsgText;

	//UPROPERTY(BindWidget)
	UCommonTextBlock TxtConfirm;

	//UPROPERTY(BindWidget)
	UCommonTextBlock TxtCancel;

	//UPROPERTY(BindWidget)
	UButton BtnEnter;

	//UPROPERTY(BindWidget)
	UButton BtnCancel;

	//UPROPERTY(BindWidget)
	UBackgroundBlur BackgroundBlur;

	FOnButtonClickedEvent OnEnter;
	FOnButtonClickedEvent OnCancel;
	FOnButtonClickedEvent OnClose;


	UFUNCTION(BlueprintOverride)
    protected void OnCreated()
    {
        MsgText = Cast<URichTextBox>(UMGWidget.FindChildWidget(n"MsgText"));
		TxtConfirm = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtConfirm"));
		TxtCancel = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtCancel"));
		BtnEnter = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnEnter"));
		BtnCancel = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnCancel"));
		BackgroundBlur = Cast<UBackgroundBlur>(UMGWidget.FindChildWidget(n"BackgroundBlur"));

		BtnEnter.OnClicked.AddUFunction(this, n"OnBtnEnterClick");
		BtnCancel.OnClicked.AddUFunction(this, n"OnBtnCancelClick");

		UMGWidget.bIsFocusable = true;
    }

	UFUNCTION(BlueprintOverride)
    void OnShow()
	{
		auto ThisWndData = Cast<UMSGWndData>(WndData);
        if(ThisWndData != nullptr)
        {
            SetData(ThisWndData.MsgBoxData);
        }
	}

	UFUNCTION(BlueprintOverride)
    void OnHide()
	{
        OnEnter.Clear();
        OnCancel.Clear();
		OnClose.Broadcast();
		OnClose.Clear();

		UBagMgr BagMgr = UBagMgr::Get();
		if (BagMgr != nullptr)
		{
			BagMgr.ShowNextMsg();
		}
	}

	void SetData(FMsgBoxData M_MsgBoxData)
	{
		MsgBoxData = M_MsgBoxData;
		MsgText.SetText(MsgBoxData.MsgStr);
		if(MsgBoxData.Btn1Str.IsEmpty())
		{
			TxtConfirm.SetText(NeonL10N::GetCodeText("Confirm"));
		}else
		{
			TxtConfirm.SetText(MsgBoxData.Btn1Str);
		}
		if(MsgBoxData.Btn2Str.IsEmpty())
		{
			TxtCancel.SetText(NeonL10N::GetCodeText("Cancel"));
		}else
		{
			TxtCancel.SetText(MsgBoxData.Btn2Str);
		}
		
		
		if (MsgBoxData.BtnNum == 1)
		{
			BtnEnter.SetVisibility(ESlateVisibility::Visible);
			BtnCancel.SetVisibility(ESlateVisibility::Collapsed);
			if (!MsgBoxData.Btn1Fuc.IsNone())
			{
				OnEnter.Clear();
				OnEnter.AddUFunction(MsgBoxData.ListenerObject, MsgBoxData.Btn1Fuc);
			}
			
		}
		else
		{
			BtnEnter.SetVisibility(ESlateVisibility::Visible);
			BtnCancel.SetVisibility(ESlateVisibility::Visible);
			if (!MsgBoxData.Btn1Fuc.IsNone())
			{
				OnEnter.Clear();
				OnEnter.AddUFunction(MsgBoxData.ListenerObject, MsgBoxData.Btn1Fuc);
			}
			if (!MsgBoxData.Btn2Fuc.IsNone())
			{
				OnCancel.Clear();
				OnCancel.AddUFunction(MsgBoxData.ListenerObject, MsgBoxData.Btn2Fuc);
			}
		}

		if (!MsgBoxData.OnCloseFuc.IsNone())
		{
			OnClose.Clear();
			OnClose.AddUFunction(MsgBoxData.ListenerObject, MsgBoxData.OnCloseFuc);
		}

		ViewUtil::SetActive(BackgroundBlur, MsgBoxData.bUseBlur);
	}

	UFUNCTION()
	void OnBtnEnterClick()
	{
		OnEnter.Broadcast();
		OnEnter.Clear();
		Hide();
	}

	UFUNCTION()
	void OnBtnCancelClick()
	{
		OnCancel.Broadcast();
		OnCancel.Clear();
		Hide();
	}
}

struct FMsgBoxData
{
	//监听对象-有指定回调函数时此值必填，否则可以留空。
	UPROPERTY()
	UObject ListenerObject;

	// 提示文本-必填
	UPROPERTY()
	FText MsgStr;

	// 按钮个数-选填
	UPROPERTY()
	int8 BtnNum = 2;

	// 按钮1文本-选填
	UPROPERTY()
	FText Btn1Str;//NeonL10N::GetCodeText("Confirm");

	// 按钮1事件-选填
	UPROPERTY()
	FName Btn1Fuc;

	// 按钮2文本-选填
	UPROPERTY()
	FText Btn2Str;//NeonL10N::GetCodeText("Cancel");

	// 按钮2事件-选填
	UPROPERTY()
	FName Btn2Fuc;

	// 关闭事件-选填
	UPROPERTY()
	FName OnCloseFuc;

	// 该类型弹窗是否唯一-选填
	UPROPERTY()
	FString OnlyOneType;

	//是否需要背景模糊-选填
	UPROPERTY()
	bool bUseBlur = false;

	//标题 待加
	UPROPERTY()
	FText Title;

	// 添加自定义子蓝图  待加
	UPROPERTY()
	FString SubPath = "";

	// 倒计时关闭 待加
	UPROPERTY()
	int32 ShowTime = 0;

	bool bIsDoing = false;
}