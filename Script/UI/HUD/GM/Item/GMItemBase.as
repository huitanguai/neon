event void FCallFuncDelegate();
event void FCallFunc_Bool_Delegate(bool& InVal1);
event void FCallFunc_Int32_Delegate(int32& InVal1);
event void FCallFunc_String_Delegate(FString& InVal1);
event void FCallFunc_StringArr_Delegate(TArray<FString>& InVal);
//event TArray<FString> FCallFunc_RetrunStringArr_Delegate();

class UGMItemBase : UUserWidget
{
    private FCallFuncDelegate CallFuncDelegate;
    private FCallFunc_Bool_Delegate CallFunc_Bool_Delegate;
    private FCallFunc_StringArr_Delegate CallFunc_StringArr_Delegate;
    private FCallFunc_Int32_Delegate CallFunc_Int32_Delegate;
    private FCallFunc_String_Delegate CallFunc_String_Delegate;
    //private FCallFunc_RetrunStringArr_Delegate CallFunc_RetrunStringArr_Delegate;

    UPROPERTY()
    UTaskMgr TaskMgr;

    UPROPERTY()
    UGMMgr GMMgr;

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        TaskMgr = UTaskMgr::Get();
        GMMgr = UGMMgr::Get();

        if(TaskMgr == nullptr)
            Log("TaskMgr is null");
        if(GMMgr == nullptr)
            Log("GMMgr is null");
    }

    UFUNCTION()
    void SetData(FSubTabInfo_Item InData)
    {
    }
    
    protected void CallFuncBy(FName InFuncName)
    {
        CallFuncDelegate.AddUFunction(GMMgr, InFuncName);
        CallFuncDelegate.Broadcast();
        CallFuncDelegate.Clear();
    }

    protected void CallFuncBy(FName InFuncName, bool& InVal1)
    {
        CallFunc_Bool_Delegate.AddUFunction(GMMgr, InFuncName);
        CallFunc_Bool_Delegate.Broadcast(InVal1);
        CallFunc_Bool_Delegate.Clear();
    }

    protected void CallFuncBy(FName InFuncName, int32& InVal1)
    {
        CallFunc_Int32_Delegate.AddUFunction(GMMgr, InFuncName);
        CallFunc_Int32_Delegate.Broadcast(InVal1);
        CallFunc_Int32_Delegate.Clear();
    }

    protected void CallFuncBy(FName InFuncName, FString& InVal1)
    {
        CallFunc_String_Delegate.AddUFunction(GMMgr, InFuncName);
        CallFunc_String_Delegate.Broadcast(InVal1);
        CallFunc_String_Delegate.Clear();
    }

    protected void CallFuncBy(FName InFuncName, TArray<FString>& InVal)
    {
        CallFunc_StringArr_Delegate.AddUFunction(GMMgr, InFuncName);
        CallFunc_StringArr_Delegate.Broadcast(InVal);
        CallFunc_StringArr_Delegate.Clear();
    }
}