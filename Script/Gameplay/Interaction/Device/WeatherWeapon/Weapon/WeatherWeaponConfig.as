struct FNSAttachParam
{
    UPROPERTY(EditAnywhere, meta=(DisplayName="绑定Socket名"))
    FName AttachSocketName = n"Socket_CenterPoint";
    UPROPERTY(EditAnywhere, meta=(DisplayName="绑定变换"))
    FTransform Transform;
}

UCLASS(Blueprintable)
class UWeatherWeaponConfig: UDataAsset
{
    UPROPERTY(EditAnywhere, Category = "Config|NS|CoreEngrgy", meta=(DisplayName="核心充能特效"))
    TSoftObjectPtr<UNiagaraSystem> AddCoreEngrgy;
    UPROPERTY(EditAnywhere, Category = "Config|NS|CoreEngrgy", meta=(DisplayName="核心充能特效参数"))
    InteractNiagaraParam::FNSParamFrame AddCoreEngrgyNSParam;
    UPROPERTY(EditAnywhere, Category = "Config|NS|CoreEngrgy", meta=(DisplayName="核心绑定参数"))
    FNSAttachParam AddCoreEngrgyAttachParam;
    UPROPERTY(EditAnywhere, Category = "Config|NS|CoreEngrgy", meta=(DisplayName="核心特效取消激活延时"))
    float AddCoreEngrgyDeactiveDelay = 0.f;


    UPROPERTY(EditAnywhere, Category = "Config|NS|LightRing", meta=(DisplayName="大环充能特效"))
    TSoftObjectPtr<UNiagaraSystem> LightRing;
    UPROPERTY(EditAnywhere, Category = "Config|NS|LightRing", meta=(DisplayName="大环充能特效参数"))
    InteractNiagaraParam::FNSParamFrame LightRingNSParam;
    UPROPERTY(EditAnywhere, Category = "Config|NS|LightRing", meta=(DisplayName="大环绑定参数"))
    FNSAttachParam LightRingAttachParam;
    UPROPERTY(EditAnywhere, Category = "Config|NS|CoreEngrgy", meta=(DisplayName="大环特效取消激活延时"))
    float LightRingDeactiveDelay = 1.5f;


    UPROPERTY(EditAnywhere, Category = "Config|LevelSequence", meta=(DisplayName="开火表现关卡序列"))
    TSoftObjectPtr<ULevelSequence> WeatherWeaponLevelSequence;
    UPROPERTY(EditAnywhere, Category = "Config|LevelSequence", meta=(DisplayName="关卡序列播放位置"))
    FTransform LevelSequenceTransform;


    UPROPERTY(EditAnywhere, Category = "Config|Bullet", meta=(DisplayName="天气武器子弹"))
    TSubclassOf<AWeatherWeaponBullet_AS> BulletClass;
    UPROPERTY(EditAnywhere, Category = "Config|Bullet", meta=(DisplayName="子弹发射延时"))
    float FireDelay = 3.33f;
};