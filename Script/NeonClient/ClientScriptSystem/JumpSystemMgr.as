class UJumpSystemMgr : UScriptSystemBase
{
	const FString JumpDTPath = "/Game/Gameplay/CfgTableExportData/DT_Jump.DT_Jump";
	private UDataTable JumpDT;

	void JumpById(const int32 JumpId, FName& SourceView)
	{
		FTableCfg_Jump JumpCfg;
		if (GetJumpCfgByID(JumpId, JumpCfg))
		{
			JumpByCfg(JumpCfg, SourceView);
		}
		else
		{
			Error(f"JumpById Failed!!!  JumpId{JumpId}");
		}
	}

	private void JumpByCfg(const FTableCfg_Jump& JumpCfg, FName& SourceView)
	{
		switch (JumpCfg.JumpType)
		{
			case EJumpType::System:
				JumpToView(JumpCfg, SourceView);
				break;
			case EJumpType::Http:
				LaunchURL(JumpCfg.URL);
				break;
			default:
				break;
		}
	}

	private void JumpToView(const FTableCfg_Jump& JumpCfg, FName& SourceView)
	{
		FName ViewName = FName(JumpCfg.UIType);
		UCommonJumpWndData JumpData = Cast<UCommonJumpWndData>(ViewUtil::GetOrCreateWndData(ViewName));
		if (IsValid(JumpData))
		{
			JumpData.bIsJump = true;
			JumpData.SourceViewName = SourceView;
			if (IsJumpPramValid(JumpCfg))
			{
				JumpData.TabId = JumpCfg.TabId;
				JumpData.SubTabId1 = JumpCfg.SubTabId1;
				JumpData.SubTabId2 = JumpCfg.SubTabId2;
				JumpData.IntParams = JumpCfg.IntParams;
				JumpData.StrParams = JumpCfg.StrParams;
			}
		}

		ViewUtil::ShowWnd(ViewName);
	}

	void LaunchURL(const FString& InURL)
	{
		if (!InURL.IsEmpty())
			return;

		// LaunchURL(InURL);
	}

	private bool IsJumpPramValid(const FTableCfg_Jump& JumpCfg)
	{
		return JumpCfg.TabId > 0 || JumpCfg.SubTabId1 > 0 || JumpCfg.SubTabId2 > 0 || JumpCfg.IntParams.Num() > 0 || JumpCfg.StrParams.Num() > 0;
	}

	private bool GetJumpCfgByID(const int32 JumpId, FTableCfg_Jump& OutJumpCfg)
	{
		if (JumpDT == nullptr)
		{
			JumpDT = Cast<UDataTable>(LoadObject(nullptr, JumpDTPath));
		}
		if (JumpDT != nullptr)
		{
			FString TempString = String::Conv_IntToString(JumpId);
			return JumpDT.FindRow(FName(TempString), OutJumpCfg);
		}
		return false;
	}
}