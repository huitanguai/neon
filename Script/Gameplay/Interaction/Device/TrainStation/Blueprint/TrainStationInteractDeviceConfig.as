UCLASS(Blueprintable)
class UTrainStationInteractDeviceConfig : UInteractStepDeviceConfigBase
{
    UPROPERTY(EditAnywhere, Category = "Config|TrainStation|UI", meta=(DisplayName="起始面板标题Key-第一阶段"))
    FString StartTitleTextKey1;

    UPROPERTY(EditAnywhere, Category = "Config|TrainStation|UI", meta=(DisplayName="起始面板标题Key-第二阶段"))
    FString StartTitleTextKey2;

    UPROPERTY(EditAnywhere, Category = "Config|TrainStation|UI", meta=(DisplayName="起始面板标题下内容Key-第一阶段"))
    FString StartDetailsTextKey1;

    UPROPERTY(EditAnywhere, Category = "Config|TrainStation|UI", meta=(DisplayName="起始面板标题下内容Key-第二阶段"))
    FString StartDetailsTextKey2;

    UPROPERTY(EditAnywhere, Category = "Config|TrainStation|UI", meta=(DisplayName="起始面板进度Key"))
    FString StartProgressTextKey;

    UPROPERTY(EditAnywhere, Category = "Config|TrainStation|UI", meta=(DisplayName="起始面板确认按钮数据"))
    FMO_ConfirmBtnData StartConfirmBtnData;

    UPROPERTY(EditAnywhere, Category = "Config|TrainStation|UI", meta=(DisplayName="回程面板标题Key"))
    FString ReturnTitleTextKey;

    UPROPERTY(EditAnywhere, Category = "Config|TrainStation|UI", meta=(DisplayName="回程面板标题下内容Key-第一阶段"))
    FString ReturnDetailsTextKey1;

    UPROPERTY(EditAnywhere, Category = "Config|TrainStation|UI", meta=(DisplayName="回程面板标题下内容Key-第二阶段"))
    FString ReturnDetailsTextKey2;

    UPROPERTY(EditAnywhere, Category = "Config|TrainStation|UI", meta=(DisplayName="回程面板进度Key"))
    FString ReturnProgressTextKey;

    UPROPERTY(EditAnywhere, Category = "Config|TrainStation|UI", meta=(DisplayName="回程面板确认按钮数据"))
    FMO_ConfirmBtnData ReturnConfirmBtnData;
}
