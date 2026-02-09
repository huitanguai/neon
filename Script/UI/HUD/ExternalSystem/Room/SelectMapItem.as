enum EMapDisplayType
{
	Normal,
	Hover,
	Select,
	Empty
};

event void FOnSelectMapItemConfirmEvent(int32 Index, int32 ModeId, int32 MapId);
event void FOnMouseEnterMapItemEvent(int32 Index);

class USelectMapItem : UUserWidget
{
	UPROPERTY(BindWidget)
	UCanvasPanel FrameNormal;

	UPROPERTY(BindWidget)
	UCanvasPanel FrameSelect;

	UPROPERTY(BindWidget)
	UCanvasPanel FrameSelectMark;

	UPROPERTY(BindWidget)
	UCanvasPanel FrameEmpty;

	UPROPERTY(BindWidget)
	UImage ImgIconNormal;

	UPROPERTY(BindWidget)
	UTextBlock TxtNumberPage;

	UPROPERTY(BindWidget)
	UImage ImgIconSelect;

	UPROPERTY(BindWidget)
	UTextBlock TxtNumberPage_1;

	UPROPERTY(BindWidget)
	UTextBlock TxtName;

	UPROPERTY(BindWidget)
	UTextBlock TxtComment;

	UPROPERTY(BindWidgetAnim)
	UWidgetAnimation AnimHover;

	UPROPERTY(BindWidgetAnim)
	UWidgetAnimation AnimReset;

	private UNeonRoomMgrSubSystem RoomMgr;
	private int32 Index = 0;
	private int32 MapId = 0;
	private int32 ModeId = 0;
	private bool FirstShow = false;
	private EMapDisplayType CurrentMapDisplayType = EMapDisplayType::Normal;
	FOnSelectMapItemConfirmEvent OnSelectMapItemConfirmEvent;
	FOnMouseEnterMapItemEvent OnMouseEnterMapItemEvent;

	UFUNCTION(BlueprintOverride)
	private void Construct()
	{
		SetMapDisplayType(EMapDisplayType::Empty);

		RoomMgr = UNeonClientSysMgr::Get().NeonRoomMgrSys;
		if (!IsValid(RoomMgr))
		{
			Log("USelectMapItem::Construct RoomMgr Is InValid");
			return;
		}

		FWidgetAnimationDynamicEvent AnimHoverDelegate;
        AnimHoverDelegate.BindUFunction(this,n"OnAnimHoverFinished");
        BindToAnimationFinished(AnimHover,AnimHoverDelegate);

	}

	UFUNCTION()
    void OnAnimHoverFinished()
    {
       if(CurrentMapDisplayType == EMapDisplayType::Normal)
	   {
			FrameSelectMark.SetVisibility(ESlateVisibility::Collapsed);
			FrameSelect.SetVisibility(ESlateVisibility::Collapsed);
			FrameEmpty.SetVisibility(ESlateVisibility::Collapsed);
			
	   }
	   else if(CurrentMapDisplayType == EMapDisplayType::Hover)
	   {
			FrameSelectMark.SetVisibility(ESlateVisibility::Collapsed);
			FrameNormal.SetVisibility(ESlateVisibility::Collapsed);
			FrameEmpty.SetVisibility(ESlateVisibility::Collapsed);
	   }
    }

	UFUNCTION()
	void SetData(int32 InIndex, int32 InModeId, int32 InMapId, bool InInitHover, bool InFirstShow)
	{
		Index = InIndex;
		MapId = InMapId;
		ModeId = InModeId;
		FirstShow = InFirstShow;
		if (IsEmptyMap())
		{
			SetMapDisplayType(EMapDisplayType::Empty);
			return;
		}
		// 更新显示状态
		if (InInitHover)
		{
			SetMapDisplayType(EMapDisplayType::Hover);
		}
		else
		{
			SetMapDisplayType(EMapDisplayType::Normal);
		}
	}

	UFUNCTION() 
	void SetMapDisplayType(EMapDisplayType InMapDisplayType)
	{
		CurrentMapDisplayType = InMapDisplayType;

		if (InMapDisplayType == EMapDisplayType::Normal)
		{
			if(!FirstShow)
			{
				PlayAnimation(AnimHover, 0, 1, EUMGSequencePlayMode::Reverse);
				FrameNormal.SetVisibility(ESlateVisibility::Visible);
				FrameSelectMark.SetVisibility(ESlateVisibility::Collapsed);
			}
			else
			{
				FrameNormal.SetVisibility(ESlateVisibility::Visible);
				FrameSelect.SetVisibility(ESlateVisibility::Collapsed);
				FrameEmpty.SetVisibility(ESlateVisibility::Collapsed);
			}
			
			ShowNormalInfo();
		}
		else if (InMapDisplayType == EMapDisplayType::Hover)
		{
			//Print("hover");
			if(!FirstShow)
			{
				PlayAnimation(AnimHover);
				FrameSelect.SetVisibility(ESlateVisibility::Visible);
			}
			else
			{
				FrameSelect.SetVisibility(ESlateVisibility::Visible);
				FrameSelectMark.SetVisibility(ESlateVisibility::Collapsed);
				FrameNormal.SetVisibility(ESlateVisibility::Collapsed);
				FrameEmpty.SetVisibility(ESlateVisibility::Collapsed);
			}
			
			ShowHoverInfo();
		}
		else if (InMapDisplayType == EMapDisplayType::Select)
		{
			PlayAnimation(AnimReset);
			FrameSelect.SetVisibility(ESlateVisibility::Visible);
			ShowHoverInfo();
			FrameSelectMark.SetVisibility(ESlateVisibility::Visible);
			FrameNormal.SetVisibility(ESlateVisibility::Collapsed);
			FrameEmpty.SetVisibility(ESlateVisibility::Collapsed);
		}
		else if (InMapDisplayType == EMapDisplayType::Empty)
		{
			FrameEmpty.SetVisibility(ESlateVisibility::Visible);
			FrameNormal.SetVisibility(ESlateVisibility::Collapsed);
			FrameSelectMark.SetVisibility(ESlateVisibility::Collapsed);
			FrameSelect.SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	private void ShowNormalInfo()
	{
		TxtNumberPage.SetText(FText::FromString(FString::Format("0{0}", Index + 1)));
		UDTAccessSystem DTMgr = UDTAccessSystem::Get();
		if (!IsValid(DTMgr))
		{
			Log("USelectMapItem DTMgr Is InValid");
			return;
		}
		FTableCfg_GameModeMap GameModeMapCfg;
		TArray<FName> GameModeMapRowNames = DTMgr.GetAllRowNames(n"GameModeMap");
		for (auto& RowName : GameModeMapRowNames)
		{
			DTMgr.FindRow(n"GameModeMap", RowName, GameModeMapCfg);
			if (GameModeMapCfg.MapID == MapId)
			{
				break;
			}
		}
		WidgetFunc::SetImageBrushByUIResID(ImgIconNormal, GameModeMapCfg.NormalMapBackgroundIconPath, true);
	}

	private void ShowHoverInfo()
	{
		TxtNumberPage_1.SetText(FText::FromString(FString::Format("0{0}", Index + 1)));
		FTableCfg_GameModeMap GameModeMapCfg = RoomMgr.GetMapCfgByMapID(MapId);
		TxtName.SetText(GameModeMapCfg.MapName);
		TxtComment.SetText(GameModeMapCfg.MapDesc);
		WidgetFunc::SetImageBrushByUIResID(ImgIconSelect, GameModeMapCfg.SelectMapBackgroundIconPath, true);
	}

	bool IsEmptyMap()
	{
		return MapId == 0;
	}

	UFUNCTION(BlueprintOverride)
	void OnMouseEnter(FGeometry InGeometry, FPointerEvent InMouseEvent)
	{
		// Print(f"OnMouseEnter MapItem");
		
		if (!IsEmptyMap())
		{
			if(IsPlayingAnimation()) return;

			UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/Gec/ui_gec_hangover.ui_gec_hangover"));
        	AkGameplay::PostEvent(Event, nullptr, 0);

			if(CurrentMapDisplayType == EMapDisplayType::Select) return;
			if(CurrentMapDisplayType != EMapDisplayType::Hover)
			{
				//Print("Hover");
				OnMouseEnterMapItemEvent.Broadcast(Index);
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	FEventReply OnMouseButtonDown(FGeometry InGeometry, FPointerEvent InMouseEvent)
	{
		// Print(f"OnMouseDown MapItem");
		if (InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
		{
			if (!IsEmptyMap())
			{
				UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/Gec/ui_gec_confirm.ui_gec_confirm"));
            	AkGameplay::PostEvent(Event, nullptr, 0);
				SetMapDisplayType(EMapDisplayType::Select);
				OnSelectMapItemConfirmEvent.Broadcast(Index, ModeId, MapId);
			}

			return FEventReply::Handled();
		}

		return FEventReply::Unhandled();
	}
}