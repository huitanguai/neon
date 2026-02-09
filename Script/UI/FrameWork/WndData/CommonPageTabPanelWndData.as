enum ECommonPageTabGroup
{
	None,
	RoleSystem,
}

struct FCommonPageTabItemData
{
	ECommonPageTabGroup Group = ECommonPageTabGroup::None;
	FText TabButtonText;
	FName TargetWndName = NAME_None;
}

class UCommonPageTabPanelWndData : UWndData
{
	private TArray<FCommonPageTabItemData> TabItemDataList;
	private ECommonPageTabGroup CurrentGroup = ECommonPageTabGroup::None;
	private FName CurrentWndName = NAME_None;

	void ClearData()
	{
		TabItemDataList.Empty();
	}

	void ClearGroupData(ECommonPageTabGroup Group)
	{
		for (int32 i = TabItemDataList.Num() - 1; i >= 0; --i)
		{
			if (TabItemDataList[i].Group == Group)
			{
				TabItemDataList.RemoveAt(i);
			}
		}
	}

	bool IsInitialized(ECommonPageTabGroup Group) const
	{
		for (int32 i = 0; i < TabItemDataList.Num(); ++i)
		{
			if (TabItemDataList[i].Group == Group)
			{
				return true;
			}
		}
		return false;
	}

	void SetCurrentGroup(ECommonPageTabGroup Group)
	{
		CurrentGroup = Group;
		EnsureGroupInitialized(Group);
	}

	ECommonPageTabGroup GetCurrentGroup() const
	{
		return CurrentGroup;
	}

	void SetCurrentWndName(FName InWndName)
	{
		CurrentWndName = InWndName;
	}

	FName GetCurrentWndName() const
	{
		return CurrentWndName;
	}

	void AddTabItemData(ECommonPageTabGroup Group, FText InText, FName InWndName)
	{
		FCommonPageTabItemData Data;
		Data.Group = Group;
		Data.TabButtonText = InText;
		Data.TargetWndName = InWndName;
		TabItemDataList.Add(Data);
	}

	int32 GetTabItemCount()
	{
		// 确保Group已初始化
		EnsureGroupInitialized(CurrentGroup);

		int32 Count = 0;
		for (int32 i = 0; i < TabItemDataList.Num(); ++i)
		{
			if (TabItemDataList[i].Group == CurrentGroup)
			{
				++Count;
			}
		}
		return Count;
	}

	FCommonPageTabItemData GetTabItemDataByIndex(int32 Index)
	{
		// 确保Group已初始化
		EnsureGroupInitialized(CurrentGroup);

		int32 CurrentIndex = 0;
		for (int32 i = 0; i < TabItemDataList.Num(); ++i)
		{
			if (TabItemDataList[i].Group == CurrentGroup)
			{
				if (CurrentIndex == Index)
				{
					return TabItemDataList[i];
				}
				++CurrentIndex;
			}
		}
		return FCommonPageTabItemData();
	}

	// 确保指定Group的Tab数据已初始化（支持懒加载）
	private void EnsureGroupInitialized(ECommonPageTabGroup Group)
	{
		if (IsInitialized(Group))
		{
			return;
		}

		// 根据Group类型初始化对应的Tab配置
		switch (Group)
		{
			case ECommonPageTabGroup::RoleSystem:
				AddTabItemData(ECommonPageTabGroup::RoleSystem, FText::FromString("角色"), GameMainWndName::RolePage);
				AddTabItemData(ECommonPageTabGroup::RoleSystem, FText::FromString("大招"), GameMainWndName::StrategicSkillPage);
				//AddTabItemData(ECommonPageTabGroup::RoleSystem, FText::FromString("天赋"), GameMainWndName::Talent);
				break;
			default:
				break;
		}
	}
}