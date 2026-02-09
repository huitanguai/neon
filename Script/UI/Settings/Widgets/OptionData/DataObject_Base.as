event void FOnListDataModifiedDelegate(UDataObject_Base DataObject, EMyOptionsListDataModifyReason Reason);

class UDataObject_Base : UObject
{
    private FName DataID;                                   // 数据ID
	private FText DisplayName;                          // 显示名称
	private FText DescriptionRichText;                      // 描述富文本
	private FText DisabledRichText;                         // 禁用说明
	private TSoftObjectPtr<UTexture2D> SoftDescriptionImage; // 描述图片

	UPROPERTY(Transient)
	private UDataObject_Base ParentData;               // 父数据对象

	private bool bShouldApplyChangeImmediatly = false;      // 是否立即应用修改
	private bool bNeedsGameRestart = false;                 // 是否需要重启游戏
	private bool bNeedsConfirmation = false;                // 是否需要二次确认（避免意外设置）
	private float ConfirmTimeoutSeconds = 15.0f;            // 确认超时秒数，超时后自动撤回设置

	UPROPERTY(Transient)
	TArray<FNeonSettingEditConditionHelperStruct> EditConditionDescArray; // 编辑条件数组
	

	/** 数据修改事件（当前数据对象被修改时触发） */
	FOnListDataModifiedDelegate OnListDataModified;
	
	/** 依赖数据修改事件（依赖的数据对象被修改时触发） */
	FOnListDataModifiedDelegate OnDependencyDataModified;

	void InitDataObject()
	{
		OnDataObjectInitialized();
	}

	UFUNCTION(BlueprintEvent)
	void OnDataObjectInitialized()
	{

	}

	UFUNCTION(BlueprintEvent)
	TArray<UDataObject_Base> GetAllChildListData() const { return TArray<UDataObject_Base>();}

	UFUNCTION(BlueprintEvent)
	bool HasAnyChildListData() const { return false;}

	void SetShouldApplySettingsImmediately(bool bShouldApplyRightAway) { bShouldApplyChangeImmediatly = bShouldApplyRightAway;}

	UFUNCTION(BlueprintEvent)
	bool HasDefaultValue() const { return false;}

	UFUNCTION(BlueprintEvent)
	bool CanResetBackToDefaultValue() const { return false;}

	UFUNCTION(BlueprintEvent)
	bool TryResetBackToDefaultValue() { return false;}

	void AddEditCondition(const FNeonSettingEditConditionHelperStruct& InEditCondition)
	{
		EditConditionDescArray.Add(InEditCondition);
	}

	void AddEditDependencyData(UDataObject_Base InDependencyData)
	{
		InDependencyData.OnListDataModified.AddUFunction(this, n"OnEditDependencyDataModified");
		// if (!InDependencyData.OnListDataModified.IsBound())
		// {
		// }
	}

	bool IsDataCurrentlyEditable()
	{
		bool bIsEditable = true;

		if (EditConditionDescArray.IsEmpty())
		{
			return bIsEditable;
		}

		FString CachedDisabledRichReason;

		for (const FNeonSettingEditConditionHelperStruct& Condition : EditConditionDescArray)
		{
			if (!Condition.IsValid() || Condition.IsConditionMet())
			{
				continue;
			}

			bIsEditable = false;

			CachedDisabledRichReason.Append(Condition.GetDisabledReason().ToString());
			
			SetDisabledRichText(FText::FromString(CachedDisabledRichReason));

			if (Condition.HasDisabledForcedValue())
			{
				const FString ForcedStringValue = Condition.GetDisabledForcedValue();

				//If the current value this data object has can be set to the forced value
				if (CanSetToForcedStringValue(ForcedStringValue))
				{
					OnSetToForcedStringValue(ForcedStringValue);
				}
			}
		}

		return bIsEditable;
	}

	UFUNCTION(BlueprintEvent)
	void NotifyListDataModified(UDataObject_Base ModifiedData,EMyOptionsListDataModifyReason ModifyReason = EMyOptionsListDataModifyReason::DirectlyModified)
	{
		OnListDataModified.Broadcast(ModifiedData,ModifyReason);

		if (bShouldApplyChangeImmediatly)
		{
			Neon::GetGameUserSettings().ApplySettings(true);
		}
	}

	UFUNCTION(BlueprintEvent)
	bool CanSetToForcedStringValue(const FString& InForcedValue) const { return false;}

	UFUNCTION(BlueprintEvent)
	void OnSetToForcedStringValue(const FString& InForcedValue) {}

	UFUNCTION(BlueprintEvent)
	void OnEditDependencyDataModified(UDataObject_Base ModifiedDependencyData,EMyOptionsListDataModifyReason ModifyReason)
	{
		OnDependencyDataModified.Broadcast(ModifiedDependencyData,ModifyReason);
	}

	FName GetDataID() const { return DataID; }
	void SetDataID(FName InDataID) { DataID = InDataID; }
	FText GetDisplayName() const { return DisplayName; }
	void SetDisplayName(FText InDisplayName) { DisplayName = InDisplayName; }
	FText GetDescription() const { return DescriptionRichText; }
	void SetDescription(FText InDescription) { DescriptionRichText = InDescription; }
	FText GetDisabledRichText() const { return DisabledRichText; }
	void SetDisabledRichText(FText InDisabled) { DisabledRichText = InDisabled; }
	TSoftObjectPtr<UTexture2D> GetSoftDescriptionImage() const { return SoftDescriptionImage; }
	void SetSoftDescriptionImage(TSoftObjectPtr<UTexture2D> InSoftDescriptionImage) { SoftDescriptionImage = InSoftDescriptionImage; }
	UDataObject_Base GetParentData() const { return ParentData; }
	void SetParentData(UDataObject_Base InParentData) { ParentData = InParentData; }
	bool NeedsGameRestart() const { return bNeedsGameRestart; }
	void SetNeedsGameRestart(bool bNeeds) { bNeedsGameRestart = bNeeds; }
	bool NeedsConfirmation() const { return bNeedsConfirmation; }
	float GetConfirmTimeoutSeconds() const { return ConfirmTimeoutSeconds; }
	void SetNeedsConfirmation(bool bNeeds, float TimeoutSeconds = 15.0f)
	{
		bNeedsConfirmation = bNeeds;
		ConfirmTimeoutSeconds = TimeoutSeconds;
	}
}
