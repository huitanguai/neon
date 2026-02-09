class UNeonGameMainWndMgr : UGameMainWndMgr
{
    UPROPERTY(Transient)
    UAsyncCreateWndCbHelper CallbackHelper = nullptr; 

    UFUNCTION(BlueprintOverride)
    void OnSystemStart()
    {
        Log("UNeonGameMainWndMgr::OnSystemStart()");

        CallbackHelper = NewObject(this, UAsyncCreateWndCbHelper);
        CallbackHelper.BeginPlay(this);
        
    }

    UFUNCTION(BlueprintOverride)
    void OnSystemShutdown()
    {
        Log("UNeonGameMainWndMgr::OnSystemShutdown()");

        if(IsValid(CallbackHelper))
        {
            CallbackHelper.EndPlay();
        }
        CallbackHelper = nullptr;
    }


}