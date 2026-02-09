UCLASS()
class UPCGLevelGlobalConfig : UDataAsset
{
    UPROPERTY(EditAnywhere)
    FText Comment;

    UPROPERTY(EditAnywhere, Category = "POIMapScatterConfig", DisplayName = "PCGMapConfig")
    UPCGMapScatterConfig PCGMapConfig;

    UPROPERTY(EditAnywhere, Category = "Atmosphere", DisplayName = "AtmosphereDataAsset")
    UNeonAtmosphereDataAsset AtmosphereDataAsset;

    UPROPERTY(EditAnywhere, Category = "Atmosphere", DisplayName = "AtmosphereTag")
    FAtmosphereTagArray AtmosphereTagArray;
}

struct FPCGLevelGlobalConfigRow
{
    // 这个ID是局外按照模式+地图+难度拼出来的ID，比如102011，详细参考DT_GameModeDifficulty
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 ModeMapDifficultID = -1;

    UPROPERTY(EditAnywhere)
    FText Comment;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowedClasses = "/Script/Angelscript.PCGLevelGlobalConfig"))
	TSoftObjectPtr<UPCGLevelGlobalConfig> PCGLevelGlobalConfig;
}