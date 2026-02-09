UCLASS()
class ANeonScriptNukeMissile : AScriptNeonStageMissileBase
{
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

        // 设置SkeleMesh朝向, Ascend阶段之后生效是避免速度为0时朝向异常
        if (CurrentStage >= ENeonMissileStage::Ascend)
        {
            SetSkeleMeshFaceToVelocity(EAxis::Y);
        }
    }
}