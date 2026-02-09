/** 聊天频道悬浮添加好友 */
class UChatInteractiveBtn : UUserWidget
{
    // 添加按钮
    UPROPERTY(BindWidget)
    UCommonBackBtn WBP_BtnInteractive;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    { 
    }


}