UCLASS()
class ANeonScriptHellFireMissile : AScriptNeonStageMissileBase
{
    // 导弹接近地面标记
    bool bNearToLanded = false;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();

        // 仅在客户端加载特效资产
        if (Neon::IsClientOrStandalone(GetWorld()) && IsValid(MissileConfig))
        {
            LoadAsyncAsset();
        }
    }

    // 加载软引用资产
    UFUNCTION()
    void LoadAsyncAsset()
    {
        // 特效
        LoadAysncEffectAsset(MissileConfig.TrailNiagara);
        LoadAysncEffectAsset(MissileConfig.SmokeNiagara);

        // 音效
        LoadAysncSoundAsset(MissileConfig.LaunchAudio);
        LoadAysncSoundAsset(MissileConfig.ToDiveAudio);
        LoadAysncSoundAsset(MissileConfig.LandingAudio);
        LoadAysncSoundAsset(MissileConfig.LandedAudio);
        LoadAysncSoundAsset(MissileConfig.RecycleAudio);
    }

    // 在子类Tick中执行特殊业务逻辑, 无需通过if-else判断
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        Super::Tick(DeltaTime);

        // 设置缓降
        if (CurrentStage==ENeonMissileStage::Descend || CurrentStage==ENeonMissileStage::ToComplete)
        {
            ProjectileMovement.MaxSpeed = MissileConfig.DescendSpeed*GetRatioFromCurve(MissileConfig.DescendSpeedCurve, StageProgress);    
        }

        // 设置SkeleMesh朝向
        if (CurrentStage<=ENeonMissileStage::ToComplete)
        {
            SetSkeleMeshFaceToVelocity(EAxis::X);
        } 
    }

    // 反推阶段
    UFUNCTION(BlueprintOverride, Meta=(NoSuperCall))
    void ScriptSetToCompleteStage()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            // 停止该导弹所有音效
            AkGameplay::StopActor(this);
            DeactiveEffect(TrailEffect);
        }

        // 在C++侧抛出事件, 由地狱火管理器监听, 使导弹销毁
    }
}