enum EMarkActor
{
	None            UMETA(DisplayName = "空地点"), 
	Enemy           UMETA(DisplayName = "敌人"), 
	Pickable        UMETA(DisplayName = "可拾取物"),
    Weapon          UMETA(DisplayName = "武器"), 
	Device          UMETA(DisplayName = "设备"),
    Box             UMETA(DisplayName = "箱子"),
    Ammo            UMETA(DisplayName = "弹药"),
    Medical         UMETA(DisplayName = "医疗"),
    Valueable       UMETA(DisplayName = "珍品"),
    TaskLocation    UMETA(DisplayName = "任务地点"),
    TaskProps       UMETA(DisplayName = "任务道具"),
    Supplies        UMETA(DisplayName = "重要物资"),
}

enum EMarkInput
{
    MMBClick         UMETA(DisplayName = "单击"),
    MMBDoubleClick   UMETA(DisplayName = "双击"),
    MMBLongPressed   UMETA(DisplayName = "长按"),
    MMBLongRelease   UMETA(DisplayName = "长按松开")
}

enum EMarkItemWheel
{
    QuickMsg,         //快捷消息
    RespondTeamMate,  //队友应答
}

//标记物描述
struct FMarkActorDesc
{
    //ID
    UPROPERTY()
    int32 ID = 0;
    //名称
    UPROPERTY()
    FText ActorNameTxt = FText();
    //图标资源ID
    UPROPERTY()
    FName UIResID = FName("");
    //浮标挂载位置
    UPROPERTY()
    FName BoneName = FName("Default");
    //蓝图样式
    UPROPERTY()
    TSubclassOf<UUserWidget> BpPath;
    //最小显示距离
    UPROPERTY()
    int32 ShowDistanceMin = 0;
    //最大显示距离
    UPROPERTY()
    int32 ShowDistanceMax = 1000;
    //偏移值
    UPROPERTY()
    int32 OffsetX = 0;
    UPROPERTY()
    int32 OffsetY = 0;
    //锚点
    UPROPERTY()
    float AnchorX = 0.5f;
    UPROPERTY()
    float AnchorY = 0.5f;
    UPROPERTY()
    float AnchorZ = 0.5f;
    //体型
    UPROPERTY()
    ENeonMonsterSizeType SizeType;
}

//十字准心碰撞物描述
USTRUCT()
struct FCrossHairHitActor
{
    AActor Actor = nullptr;
    FString ActorName = "EmptyActor";
    FVector Location = FVector::ZeroVector;
    EMarkActor HitActorType = EMarkActor::None;
}

//标记音频配置
USTRUCT()
struct FMarkVoiceCfg
{
    //输入类型
    UPROPERTY()
    EMarkInput InputType;
    //音频事件ID
    UPROPERTY()
    int EventID = 0;
    //音频源
    UPROPERTY()
    TSoftObjectPtr<UAkAudioEvent> AkEvent = nullptr;
    //标记对象类型
    UPROPERTY()
    EMarkActor ActorType;
    //Actor尺寸类型
    UPROPERTY()
    ENeonMonsterSizeType SizeType;
    //最小距离
    UPROPERTY()
    int32 DistanceMin = 0;
    //最大距离
    UPROPERTY()
    int32 DistanceMax = 50;
    //描述信息
    UPROPERTY()
    FString Desc;
}

//标记系统数值配置
USTRUCT()
struct FMarkValueConfig
{
    UPROPERTY(DisplayName = "标记最远距离(单位厘米)")
    float LineTraceMaxDis = 20000.f;
    UPROPERTY(DisplayName = "标记UI持续时间")
    float Duration = 20.f;
    UPROPERTY(DisplayName = "准心响应标记UI范围")
    float MaxRespondRange = 50.f;
    UPROPERTY(DisplayName = "长按触发时间")
    float LongPressTriggerTime = 0.15f;
    UPROPERTY(DisplayName = "等待双击触发时间")
    float WaitDoubleClickTime = 0.2f;
    UPROPERTY(DisplayName = "远近敌人距离标准")
    float DividingDis = 50.f;
    UPROPERTY(DisplayName = "标记模式0中心|1按下")
    int MarkMode = 0;
    UPROPERTY(DisplayName = "单击间隔限频(单位毫秒)")
    int ClickInterval = 1000.0f;
}

