class AScriptNeonPlayerController : ANeonPlayerController
{
	private bool _bIsClientObj = false;

	UFUNCTION(BlueprintOverride)
	private void BeginPlay()
	{
		_bIsClientObj = Neon::IsClientOrStandalone(GetWorld());

		Log(f"AScriptNeonPlayerController.BeginPlay, IsClientObj:{_bIsClientObj}");

		if (_bIsClientObj)
		{
            auto bIsInLobbyScene = UNeonClientSysMgr::Get().IsInLobbySceneNow();

			UBagMgr BagMgr = UBagMgr::Get();
			if (BagMgr != nullptr)
			{
				BagMgr.RemoveEvent();
				if(!bIsInLobbyScene)
				{
					BagMgr.AddEvent();
				}
			}

			UGMMgr GMMgr = UGMMgr::Get();
			if (GMMgr != nullptr)
			{
				if (	NeonMisc::IsGMPanelEnableAtFirst()// ini配置文件开启GM面板
					||	(!Neon::IsShipping() && !Neon::IsTest())// Shipping 和 Test 包下默认不开GM
					)
				{
					GMMgr.AddInputkeyEvent();
				}
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	private void EndPlay(EEndPlayReason EndPlayReason)
	{
		Log("AScriptNeonPlayerController.EndPlay");
	}
}