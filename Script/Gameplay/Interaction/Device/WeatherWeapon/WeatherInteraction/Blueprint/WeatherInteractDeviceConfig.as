struct FWeatherOperatorData
{
    UPROPERTY(EditAnywhere, meta=(DisplayName="天气操作状态"))
    ETaskItemState State;

    UPROPERTY(EditAnywhere, meta=(DisplayName="天气操作说明"))
    FString Description;
}

struct FSocketPinTypeDesc
{
    UPROPERTY(EditAnywhere, meta=(DisplayName="文本"))
    FString TextKey;
}

UCLASS(Blueprintable)
class UWeatherInteractDeviceConfig : UInteractStepDeviceConfigBase
{
// #region REGION UI
    UPROPERTY(EditAnywhere, Category = "Config|UI")
    TArray<FMO_TaskStartData> TaskStartData;
// #endregion REGION UI

// #region REGION Other
    UPROPERTY(EditAnywhere, Category = "Config|Other", meta=(DisplayName="插座ActorID"))
    int32 SocketActorID = 111104;
    UPROPERTY(EditAnywhere, Category = "Config|Other", meta=(DisplayName="插销ActorID"))
    int32 SocketPinActorID = 222222;
    UPROPERTY(EditAnywhere, Category = "Config|Other", meta=(DisplayName="天气对象ActorID"))
    int32 WeatherActorActorID = 333333;
    UPROPERTY(EditAnywhere, Category = "Config|Other", meta=(DisplayName="可破坏物体ActorID"))
    int32 DestroyableActorID = 444444;
    UPROPERTY(EditAnywhere, Category = "Config|Other", meta=(DisplayName="天气武器ActorID"))
    int32 WeaponActorID = 555555;
// #endregion REGION Other

//#region REGION 交互步骤-检测预表演
    UPROPERTY(EditAnywhere, Category = "Config|Step_PreCheck", meta=(DisplayName="预表演调试标题信息"))
    FWW_ProgressPromptData PromptData_PreCheck;
    UPROPERTY(EditAnywhere, Category = "Config|Step_PreCheck", meta=(DisplayName="检测读条时长(秒)"))
    float ProgressBarAimTime_PreCheck = 10.f;
    UPROPERTY(EditAnywhere, Category = "Config|Step_PreCheck", meta=(DisplayName="读条中断点时间"))
    float StopCheckTime_PreCheck = 3.f;
    UPROPERTY(EditAnywhere, Category = "Config|Step_PreCheck", meta=(DisplayName="检测完成文本"))
    FString CheckCompleteTipText_PreCheck = "Device_Weather_CheckComplete";
//#endregion REGION 交互步骤

//#region REGION 交互步骤-故障检测
    UPROPERTY(EditAnywhere, Category = "Config|Step_CheckBreakdown", meta=(DisplayName="可破坏物体数量"))
    int32 DestroyableNum = 4;
//#endregion REGION 交互步骤
   
//#region REGION 交互步骤-插销检测
    UPROPERTY(EditAnywhere, Category = "Config|Step_Socket", meta=(DisplayName="天气码数量"))
    int32 WeatherCodeCount = 2;
    UPROPERTY(EditAnywhere, Category = "Config|Step_Socket", meta=(DisplayName="天气码对应的信息"))
    TArray<FWeatherOperatorData> WeatherOperatorDataArr;
    UPROPERTY(EditAnywhere, Category = "Config|Step_Socket", meta=(DisplayName="插销确认输入信息"))
    FMO_ConfirmBtnData ConfirmBtnData;
    UPROPERTY(EditAnywhere, Category = "Config|Step_Socket", meta=(DisplayName="插销类型相关信息"))
    TMap<int32, FSocketPinTypeDesc> TypeToDescDic;
//#endregion REGION 交互步骤

//#region REGION 交互步骤-装填表演
    UPROPERTY(EditAnywhere, Category = "Config|Step_Install", meta=(DisplayName="装填标题信息"))
    FWW_ProgressPromptData PromptData_Install;
    UPROPERTY(EditAnywhere, Category = "Config|Step_Install", meta=(DisplayName="装填读条时长(秒)"))
    float ProgressBarAimTime_Install = 5.f;
    UPROPERTY(EditAnywhere, Category = "Config|Step_Install", meta=(DisplayName="装填完成文本"))
    FString CheckCompleteTipText_Install = "Device_Weather_InstallComplete";
//#endregion REGION 交互步骤

//#region REGION 交互步骤-天气武器瞄准
    UPROPERTY(EditAnywhere, Category = "Config|Step_Aiming", meta=(DisplayName="瞄准文本信息"))
    FMO_PositionData PositionData_Aim;
    UPROPERTY(EditAnywhere, Category = "Config|Step_Aiming", meta=(DisplayName="瞄准输入信息"))
    TArray<FMO_ConfirmBtnData> ConfirmBtnData_Aim;
    UPROPERTY(EditAnywhere, Category = "Config|Step_Aiming", meta=(DisplayName="发射标题信息"))
    FWW_ProgressPromptData PromptData_Aim;
    UPROPERTY(EditAnywhere, Category = "Config|Step_Aiming", meta=(DisplayName="是否随机瞄准坐标"))
    bool bIsUseRandom_Aim = false;
    UPROPERTY(EditAnywhere, Category = "Config|Step_Aiming", meta=(DisplayName="瞄准坐标随机范围(Min_X, Max_X, Min_Y, Max_Y)", EditCondition = bIsUseRandom_Aim, EditConditionHides))
    FVector4f CoordRandomRange_Aim = FVector4f(-670.f, 670.f, -670.f, 670.f);
    UPROPERTY(EditAnywhere, Category = "Config|Step_Aiming", meta=(DisplayName="正确坐标", EditCondition = "!bIsUseRandom_Aim", EditConditionHides))
    FVector2D FinalCoord_Aim = FVector2D(397.0, -279.0);
    UPROPERTY(EditAnywhere, Category = "Config|Step_Aiming", meta=(DisplayName="瞄准点活动半径"))
    float MoveRidus_Aim = 670.f;
    UPROPERTY(EditAnywhere, Category = "Config|Step_Aiming", meta=(DisplayName="发射读条时长(秒)"))
    float ProgressBarAimTime_Aim = 5.f;
    UPROPERTY(EditAnywhere, Category = "Config|Step_Aiming", meta=(DisplayName="开始读条发射延时时长(秒)"))
    float FireDelayTime_Aim = 5.f;
    UPROPERTY(EditAnywhere, Category = "Config|Step_Aiming", meta=(DisplayName="发射完成文本"))
    FString CheckCompleteTipText_Aim = "Device_Weather_FireComplete";

    //ZYY TODO: 冲击波
    //UPROPERTY(EditAnywhere, Category = "Config|Step_Aiming|Fire", meta=(DisplayName="发射冲量"))
    float ImpulseValue_Aim = 999.f;
    //UPROPERTY(EditAnywhere, Category = "Config|Step_Aiming|Fire", meta=(DisplayName="发射冲量应用范围"))
    float ApplyImpulseRidus_Aim = 2000.f;
//#endregion REGION 交互步骤
};