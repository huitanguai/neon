class UBeaconDeviceCfg : UDataAsset
{

    UPROPERTY(EditAnywhere, Category = "UI ",DisplayName = "波形移动速度")
    float MoveSpeed = 0.05;

    UPROPERTY(EditAnywhere, Category = "UI ",DisplayName = "校准误差")
    float ErrorRange = 0.01;

    UPROPERTY(EditAnywhere, Category = "UI ",DisplayName = "主UMG")
    TSubclassOf<URadarBeacon_Band> MainUMGClass;

    UPROPERTY(Category = "UI", DisplayName = "位置大小")
    FTransform UMGTransform = FTransform(FRotator(0,0,0), FVector(-633.0,-10,41.0), FVector(0.08,0.08,0.08));

    UPROPERTY(Category = "UI", DisplayName = "绘制大小")
    FVector2D UMGDrawSize = FVector2D(2442,1280);

    UPROPERTY(EditDefaultsOnly,DisplayName = "任务进度")
    TMap<EBeaconInteractState,int32> ProgressConfig;

    UPROPERTY(EditAnywhere, Category = "UI | Step1",DisplayName = "最大振幅_S1",Meta =(ClampMin="0.4", ClampMax="1.0", Tooltip="最大振幅值 X1"))
    float SampleMaxAmplitude_S1 = 1;

    UPROPERTY(EditAnywhere, Category = "UI | Step1",DisplayName = "最小振幅_S1",Meta =(ClampMin="0.4", ClampMax="1.0", Tooltip="最小振幅值 X1"))
    float SampleMinAmplitude_S1 = 0.5;

    UPROPERTY(EditAnywhere, Category = "UI | Step1",DisplayName = "最大频率_S1",Meta =(ClampMin="0.3", ClampMax="2.5", Tooltip="最大频率值 Y1"))
    float SampleMaxFrequency_S1 = 1.0;

    UPROPERTY(EditAnywhere, Category = "UI | Step1",DisplayName = "最小频率_S1",Meta =(ClampMin="0.3", ClampMax="2.5", Tooltip="最小频率值 Y1"))
    float SampleMinFrequency_S1 = 0.6;

    
    UPROPERTY(EditAnywhere, Category = "UI | Step1",DisplayName = "振幅差值_S1",Meta =(ClampMin="0.2", ClampMax="0.7", Tooltip="振幅差值 X2>=X1 +- 0.2 中的0.2"))
    float ControlAmplitudeOffset_S1 = 0.2;

    UPROPERTY(EditAnywhere, Category = "UI | Step2",DisplayName = "最大频率_S2",Meta =(ClampMin="0.3", ClampMax="2.5", Tooltip="最大频率值 Y3"))
    float SampleMaxFrequency_S2 = 2.2;

    UPROPERTY(EditAnywhere, Category = "UI | Step2",DisplayName = "最小频率_S2",Meta =(ClampMin="0.3", ClampMax="2.5", Tooltip="最小频率值 Y3"))
    float SampleMinFrequency_S2 = 0.5;

    // ### 1. 一阶段：调整三次高度（振幅）
    // 程序随机生成不同Amplitude的SampleWave

    // | 阶段一：| A值 | F值 |
    // | ---- | ---- | ---- |
    // | SampleWave | X1=0.5~1 | Y1=0.6~1 |
    // | ControlWave | X2>=X1±0.2 | Y2=Y1 |


    // ### 2. 二阶段：调整宽度（频率）
    // 程序控制Frequency随机生成SampleWave

    // | 阶段二：| A值 | F值 |
    // | ---- | ---- | ---- |
    // | SampleWave | X3=X2=X1 | Y3=0.5~2.2 |
    // | ControlWave | X4=X3=X2 | Y4=Y2=Y1 |


    // ### 3. 玩家控制ControlWave

    //第一阶段的Mission Common表现数据
    UPROPERTY(EditAnywhere, Category = "UI | Step1",DisplayName = "MissionCom_Progress_S1")
    FMO_ProgressData CommonProgressData_S1;

    //第二阶段的Mission Common表现数据
    UPROPERTY(EditAnywhere, Category = "UI | Step2",DisplayName = "MissionCom_Progress_S2")
    FMO_ProgressData CommonProgressData_S2;

    //第三阶段的Mission Common表现数据
    UPROPERTY(EditAnywhere, Category = "UI | Step3",DisplayName = "MissionCom_Progress_S3")
    FMO_ProgressData CommonProgressData_S3;

    UPROPERTY(EditAnywhere, Category = "Niagara | Start", Meta=(DisplayName="Start特效播放时长"))
    TArray<float> StartNSTime;

    UPROPERTY(EditAnywhere,Category = "Audio",Meta = (Tooltip = "灯塔启用时基座升起的音效"))
    TObjectPtr<UAkAudioEvent> ActivationSound;

    UPROPERTY(EditAnywhere,Category = "Audio",Meta = (Tooltip = "单根刀片天线升起时的音效，需要可变调"))
    TObjectPtr<UAkAudioEvent> AmpRiseSound;

    UPROPERTY(EditAnywhere,Category = "Audio")
    TObjectPtr<UAkAudioEvent> AmpOpenSound;
    
    UPROPERTY(EditAnywhere,Category = "Audio",Meta = (Tooltip = "塔顶三叶草结构升起的音效"))
    TObjectPtr<UAkAudioEvent> CloverSound;

    UPROPERTY(EditAnywhere,Category = "Audio",Meta = (Tooltip = "三叶草天线升起后的音效"))
    TObjectPtr<UAkAudioEvent> AntennaRadarSound;

    UPROPERTY(EditAnywhere,Category = "Audio|UI",Meta = (Tooltip = "灯塔开机音效"))
    TObjectPtr<UAkAudioEvent> StartSound;

    UPROPERTY(EditAnywhere,Category = "Audio|UI",Meta = (Tooltip = "按键A音效"))
    TObjectPtr<UAkAudioEvent> SineASound;

    UPROPERTY(EditAnywhere,Category = "Audio|UI",Meta = (Tooltip = "按键D音效"))
    TObjectPtr<UAkAudioEvent> SineDSound;
    
    UPROPERTY(EditAnywhere,Category = "Audio|UI",Meta = (Tooltip = "按键S音效"))
    TObjectPtr<UAkAudioEvent> SineSSound;
    
    UPROPERTY(EditAnywhere,Category = "Audio|UI",Meta = (Tooltip = "按键W音效"))
    TObjectPtr<UAkAudioEvent> SineWSound;
    
    UPROPERTY(EditAnywhere,Category = "Audio|UI",Meta = (Tooltip = "按键Stop音效"))
    TObjectPtr<UAkAudioEvent> SineStopSound;

    UPROPERTY(EditAnywhere,Category = "Audio|UI",Meta = (Tooltip = "阶段切换音效"))
    TObjectPtr<UAkAudioEvent> PopSound;

    UPROPERTY(EditAnywhere,Category = "Audio|UI",Meta = (Tooltip = "最终弹出音效"))
    TObjectPtr<UAkAudioEvent> PopFinalSound;
    
    UPROPERTY(EditAnywhere,Category = "Audio|UI",Meta = (Tooltip = "Pass音效"))
    TObjectPtr<UAkAudioEvent> PassSound;
    
    UPROPERTY(EditAnywhere,Category = "Audio|UI",Meta = (Tooltip = "确认音效"))
    TObjectPtr<UAkAudioEvent> ConfirmSound;
};