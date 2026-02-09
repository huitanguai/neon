UCLASS(Abstract, meta = (DisplayName = "Trigger Invasion Gameplay Cue MB", Category = "NeonAI | Invasion"))
class ATriggerInvasionGameplayCue_MB : AGameplayCueNotify_Actor
{
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "特效模板"))
    TObjectPtr<UNiagaraSystem> VFXTemplate;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "插槽名称"))
    FName SocketName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "是否绑定到插槽"))
    bool bAttachToSocket = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "挂载规则", EditCondition = "bAttachToSocket", EditConditionHides))
    EAttachLocation AttachRule = EAttachLocation::KeepWorldPosition;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "是否保持位置绝对", EditCondition = "bAttachToSocket", EditConditionHides))
    bool bKeepLocationAbsolute = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "是否保持旋转绝对", EditCondition = "bAttachToSocket", EditConditionHides))
    bool bKeepRotationAbsolute = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "位置偏移"))
    FVector LocationOffset;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "旋转偏移"))
    FRotator RotationOffset;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (DisplayName = "缩放"))
    FVector Scale = FVector(1.0f, 1.0f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "附带音效")
    TSoftObjectPtr<UAkAudioEvent> ExplodeSound;

    UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CameraShake", DisplayName = "屏幕震动")
    TSubclassOf<UCameraShakeBase> CameraShakeClass;

    UPROPERTY(EditDefaultsOnly, Category = "Config|CameraShake")
    float InnerRadius = 0.0f;

    UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CameraShake")
    float OuterRadius = 2500.0f;

    UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CameraShake")
    float FallOff = 0.5f;


    UFUNCTION(BlueprintOverride)
    bool OnBecomeRelevant(AActor MyTarget, FGameplayCueParameters Parameters)
    {
        SpawnedVFX = NeonAIScriptCommon::SpawnNiagaraSystem(
            MyTarget,
            VFXTemplate.Get(),
            SocketName,
            LocationOffset,
            RotationOffset,
            Scale,
            false,
            bAttachToSocket,
            AttachRule,
            bKeepLocationAbsolute,
            bKeepRotationAbsolute
        );

        UAkAudioEvent Sound = Cast<UAkAudioEvent>(ExplodeSound.ToSoftObjectPath().TryLoad());
        if (IsValid(Sound))
        {
            AkGameplay::PostEventAtLocation(Sound, Parameters.Location, FRotator::ZeroRotator);
        }
        if (IsValid(CameraShakeClass))
        {
            FVector ShakeLocation = MyTarget.GetActorLocation();
            Gameplay::PlayWorldCameraShake(CameraShakeClass, ShakeLocation, InnerRadius, OuterRadius, FallOff);
        }
        return IsValid(SpawnedVFX);
    }

    UFUNCTION(BlueprintOverride)
    bool OnCeaseRelevant(AActor MyTarget, FGameplayCueParameters Parameters)
    {
        if (IsValid(SpawnedVFX))
        {
            Neon::ReleaseNiagaraToPool(SpawnedVFX);
            SpawnedVFX = nullptr;
        }
        TargetCharacter = nullptr; 
        return true;
    }

    UFUNCTION(BlueprintOverride)
    bool OnExecute(AActor MyTarget, FGameplayCueParameters Parameters)
    {
        if (IsValid(SpawnedVFX))
        {
            Log(f"ATriggerInvasionGameplayCue_MB OnExecute, release vfx, {SpawnedVFX.GetName()}");
            Neon::ReleaseNiagaraToPool(SpawnedVFX);
            SpawnedVFX = nullptr;
        }

        SpawnedVFX = NeonAIScriptCommon::SpawnNiagaraSystem(
            MyTarget,
            VFXTemplate.Get(),
            SocketName,
            LocationOffset,
            RotationOffset,
            Scale,
            true,
            bAttachToSocket,
            AttachRule,
            bKeepLocationAbsolute,
            bKeepRotationAbsolute
        );
        
        UAkAudioEvent Sound = Cast<UAkAudioEvent>(ExplodeSound.ToSoftObjectPath().TryLoad());
        if (IsValid(Sound))
        {
            AkGameplay::PostEventAtLocation(Sound, Parameters.Location, FRotator::ZeroRotator);
        }
        return IsValid(SpawnedVFX);
    }

    UPROPERTY()
    UNiagaraComponent SpawnedVFX;

    TObjectPtr<ACharacter> TargetCharacter;
}