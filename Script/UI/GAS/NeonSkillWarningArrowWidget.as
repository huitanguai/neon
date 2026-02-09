// 预警箭头Widget基类
UCLASS()
class UNeonSkillWarningArrowWidget : UUMGExtUserWidget
{
    UPROPERTY(BindWidget)
    UCanvasPanel FrameArrow;

    // 预警标识位置
    FVector SignPoint;

    // 预警区域半径
    float WarningRadius;

    APlayerCameraManager CameraManager;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Init3CPtr();
    }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        UpdateArrowVisiAndDire();
    }

    void Init3CPtr()
    {
        auto LocalPC = GetOwningPlayer();
        if (IsValid(LocalPC))
        {
            CameraManager = LocalPC.PlayerCameraManager;
        }
    }

    // 更新箭头可视性与朝向
    void UpdateArrowVisiAndDire()
    {
        if (IsValid(CameraManager))
        {
            // 相机位置与朝向
            FVector CameraPosition = CameraManager.GetCameraLocation();
            FRotator CameraRotation = CameraManager.GetCameraRotation();

            // 计算摄像机指向目标【世界空间】的方向向量
            FVector WorldDiretion = (SignPoint-CameraPosition).GetSafeNormal();
            
            // 将世界空间方向向量转换为【摄像机本地空间】方向向量
            FVector LocalDiretion = CameraRotation.UnrotateVector(WorldDiretion);
            
            // 计算屏幕空间的2D角度
            float AngleInRadians = Math::Atan2(LocalDiretion.Z, LocalDiretion.Y);
            // 弧度转角度
            float Angle = 90.0f - Math::RadiansToDegrees(AngleInRadians);
           
            if (IsValid(FrameArrow))
            {
                FrameArrow.SetRenderTransformAngle(Angle);
            }
        }
        else
        {
            Init3CPtr();
        }
    }
}