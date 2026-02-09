class UStatusRoleStatusHUD_as : UUserWidget
{

    UPROPERTY(BindWidget)
	UStatusRoleHPInfoHUD_as WBP_Status_RoleHPInfo;

    UPROPERTY(BindWidget)
	UEquipmentInfoHUD_as WBP_HUD_3DEquipmentInfo;

    void DoShowEquipmentInfoHUD()
    {
        WBP_HUD_3DEquipmentInfo.PlayShowAnimation();
    }  

    void DoHideEquipmentInfoHUD()
    {
        WBP_HUD_3DEquipmentInfo.PlayHideAnimation();
    }  

    void DoShowRoleHPInfoHUD()
    {
        WBP_Status_RoleHPInfo.PlayShowAnimation();
    }

    void DoHideRoleHPInfoHUD()
    {
        WBP_Status_RoleHPInfo.PlayHideAnimation();
    }  

};