// 武器类型标签项
class UWeaponsTypeTagItem : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtType; // 武器类型

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
    }

    UFUNCTION(BlueprintOverride)
    private void Destruct()
    {
    }

    // 设置武器类型文本
    void SetWeaponType(FText TypeText)
    {
        if(TxtType.IsValid_())
        {
            TxtType.SetText(TypeText);
        }
    }
}
