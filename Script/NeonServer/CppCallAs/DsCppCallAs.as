// Override c++类UDsCppCallAs中的蓝图函数，用于实现在C++中调用as函数的功能
class UScriptDsCppCallAs : UDsCppCallAs
{
    UFUNCTION(BlueprintOverride)
    private void ZYTestInDs()
    {
        Log("UScriptClientCppCallAs:ZYTestInDs()");
    }
}