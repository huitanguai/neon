// 状态枚举：控制交互流程
enum EStationState
{
    Idle,           // 待机：等待玩家靠近并按下第一次F
    None,
    Active,
    Scanning,       // 扫描中：显示连线和扇区，倒计时中，等待第二次F
    Unlocking,      // 成功：正在播放解锁等待动画
    Opened,         // 已打开：任务完成
    Transitioning,
    Sleep,          // 超时，进入休眠，等待冷却时间重新进入Idle
    Locked          // 空投仓已经放下，设备无法交互
}

UCLASS(Blueprintable)
class UAirDropInteractDeviceConfig : UInteractStepDeviceConfigBase
{
    //#region 1. 配置 (Config)
    UPROPERTY(Category = "Config | Rules",DisplayName = ("要求交互解锁次数"))
    int TargetSuccessCount = 3;

    UPROPERTY(Category = "Config | Rules",DisplayName = "准许交互时间")
    float MaxTime = 15.0f;   

    UPROPERTY(Category = "Config | Rules",DisplayName ="验证失败惩罚时间")
    float PenaltyTime = 3.0f;    

    UPROPERTY(Category = "Config | Rules",DisplayName ="休眠冷却时间")
    float CooldownTime = 10.0f;

    UPROPERTY(Category = "Config | Rules",DisplayName = "扇形区域切分数")
    int NumSectors = 4;          

    UPROPERTY(Category = "Config | Rules", DisplayName = "内径(禁止贴脸)")
    float InnerRadius = 50.0f; 

    UPROPERTY(Category = "Config | Rules", DisplayName = "外径(最大距离)")
    float OuterRadius = 150.0f;

    UPROPERTY(Category = "Config | Rules", DisplayName = "高度限制(Z轴)")
    float HeightLimit = 200.0f; 

    UPROPERTY(Category = "Config | Rules", DisplayName = "碰撞球的缓冲距离")
    float TriggerBuffer = 50.0f;

    UPROPERTY(Category = "Config | Rules",DisplayName = "空投仓解锁延迟时间")
    float UnlockDuration = 2.0f; 

    UPROPERTY(Category = "Config | Visuals",DisplayName = "碰撞球体半径")
    float RingRadius = 120.0f;   // 我们会把这个值赋给父类的 TriggerSphere

    UPROPERTY(Category = "Config | Visuals",DisplayName = "光环连接骨骼名称")
    FName HeaderSocketName = n"Head"; 

    UPROPERTY(Category = "Config | Visuals",DisplayName = "投影材质球")
    UMaterialInterface VolMaterial; 

    UPROPERTY(EditAnywhere, Category = "Config|Game", DisplayName = "与空投仓交互按键Tag")
    FGameplayTag PlayTag = GameplayTags::InputTag_Interact_Device_F;

    UPROPERTY(EditAnywhere, Category="InteractDevice|Config")
    int32 InteractDeviceConfigID = 0;

    //#endregion
};