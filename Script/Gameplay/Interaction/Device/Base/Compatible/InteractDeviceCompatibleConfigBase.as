UCLASS(Blueprintable)
class UInteractDeviceCompatibleConfigBase : UDataAsset
{
// #region REGION Mesh运动
    UPROPERTY(EditAnywhere, Category = "Config|MeshAnim")
    FTransform Source = FTransform();
	UPROPERTY(EditAnywhere, Category = "Config|MeshAnim")
    FTransform Target = FTransform();
	UPROPERTY(EditAnywhere, Category = "Config|MeshAnim")
    float Duration = 1.f;
    UPROPERTY(EditAnywhere, Category="Config|MeshAnim")
    bool bResetMeshAnimAtEndInteract = false;       // 交互结束是否还原网格动画
// #endregion Mesh运动

// #region REGION 灯带材质
    UPROPERTY(EditAnywhere, Category = "Config|LightMaterial")
    int32 Index1 = 3;
    UPROPERTY(EditAnywhere, Category = "Config|LightMaterial")
    int32 Index2 = 5;
    UPROPERTY(EditAnywhere, Category = "Config|LightMaterial")
    UMaterialInstanceConstant ActiveLightMaterial;
    UPROPERTY(EditAnywhere, Category = "Config|LightMaterial")
    UMaterialInstanceConstant DeactiveLightMaterial;
// #endregion REGION 灯带材质

    /** 自动保存设备状态 */
    UPROPERTY(EditAnywhere, Category="Config|AutoSave")
    bool bAutoSaveInteractState = false;

    /** 输入 */
    UPROPERTY(EditAnywhere, Category = "Config|Input")
    float InputGap = 0.5f;
};