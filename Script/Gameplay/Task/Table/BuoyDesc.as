//浮标表
struct FBuoyDesc
{
    //ID
    UPROPERTY()
    int32 ID = 0;

    //图标
    UPROPERTY()
    UTexture2D Icon;

    //蓝图样式
    UPROPERTY()
    TSubclassOf<UUserWidget> BpPath;

    //最小显示距离
    UPROPERTY()
    int32 ShowDistanceMin;

    //最大显示距离
    UPROPERTY()
    int32 ShowDistanceMax;

    //偏移值
    UPROPERTY()
    FVector Offset;

};