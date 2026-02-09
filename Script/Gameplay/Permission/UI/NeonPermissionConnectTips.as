class UNeonPermissionConnectTips : UUserWidget //角色身上显示：建立连接动效
{
    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        Log(f"UNeonPermissionConnectTips Construct");
    }
    
    UFUNCTION(BlueprintOverride)
    private void Destruct()
    {
        Log(f"UNeonPermissionConnectTips Destruct");
    }
    
}