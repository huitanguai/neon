UCLASS()
class AWeatherPin_PickItem : APickItemBase
{
    UPROPERTY(EditAnywhere, Category = "Config")
    private int32 PinType; //插销类型 （0 ~ WeatherWeaponUtil::SocketPinTypeNum-1）

    /** 获取插销类型 */
    int32 GetPinType()
    {
        return PinType;
    }
}