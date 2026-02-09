class UAsyncCreateWndCbHelper : UObject
{
	private UNeonGameMainWndMgr _GameMainWndMgr = nullptr;

	void BeginPlay(UNeonGameMainWndMgr Mgr)
	{
		check(IsValid(Mgr));
		_GameMainWndMgr = Mgr;
	}

	void EndPlay()
	{
		_GameMainWndMgr = nullptr;
	}
}