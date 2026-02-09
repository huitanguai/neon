event void FNeonMapPlayerMarkerDataChanged(TArray<FNeonPlayerMapMarkerData> MarkerDatas);

event void FNeonMapTaskItemEvent(TObjectPtr<UUserWidget> ItemWidget); //悬停在地图的子UI上时触发，需要手动实现广播

event void FNeonMapPlayerDeathDropEvent(TArray<FNeonMapDroppedData> DroppedDatas); //玩家死亡掉落

event void FNeonMapHighlightPOI();//雷达点亮poi


USTRUCT()
struct FNeonMapIconClassificationTags
{
    UPROPERTY(DisplayName = "图标分类Tag",Meta = (Categories = "POI.Gameplay"))
    TArray<FGameplayTag> IconClassificationTags;
}

class UNeonMapCommonDataAsset : UDataAsset
{

//region REGION 技术配置
    UPROPERTY(EditDefaultsOnly,Category = "技术",DisplayName = "默认玩家图标")
    TObjectPtr<UTexture2D> DefaultPlayerIcon = nullptr;

    UPROPERTY(EditDefaultsOnly,Category = "技术",DisplayName = "队友位置参数集合")
    UMaterialParameterCollection TeammateLocationParamCollection; 

    UPROPERTY(EditDefaultsOnly,Category = "技术|敌人红区",DisplayName = "小地图红区RT")
    UTextureRenderTarget2D MiniMapRedZoneRenderTarget;

    UPROPERTY(EditDefaultsOnly,Category = "技术|敌人红区",DisplayName = "大地图红区RT")
    UTextureRenderTarget2D LargeMapRedZoneRenderTarget;

    UPROPERTY(EditDefaultsOnly,Category = "技术|敌人红区",DisplayName = "红区材质实例")
    UMaterialInstance RedZoneMaterial;

    UPROPERTY(EditDefaultsOnly,Category = "技术|标记系统",DisplayName = "场景标记UI")
    TSubclassOf<UUserWidget> MapMarkerWidgetClass;

//endregion ENDREGION 技术配置


//region REGION 策划配置
    UPROPERTY(EditDefaultsOnly,Category = "策划|POI",DisplayName = "POI图标分类",ToolTip = "POI图标分类识别标签")
    TMap<ENeonMapPOIType,FNeonMapIconClassificationTags> POITypeToClassificationTags;

    UPROPERTY(EditDefaultsOnly,Category = "策划|小地图|贴边配置",DisplayName = "贴边图标最大数量")
    TMap<ENeonMapPOIType,int32> MiniMapTaskEdgeMaxNums;

    UPROPERTY(EditDefaultsOnly,Category = "策划|标记系统",DisplayName = "标记音效")
    TObjectPtr<UAkAudioEvent> MapMarkerAudio;

    UPROPERTY(EditDefaultsOnly,Category = "策划|标记系统",DisplayName = "标记语音")
    TObjectPtr<UAkAudioEvent> MapMarkerVoice;

    UPROPERTY(EditDefaultsOnly,Category = "策划|战争迷雾",DisplayName = "战争迷雾探索范围,单位米")
    float FogOfWarScanRadius = 100.f;

    UPROPERTY(EditDefaultsOnly,Category = "策划|死亡掉落",DisplayName = "最大掉落箱图标数量")
    int32 MaxDroppedBoxIconNum = 1;
//endregion ENDREGION 策划配置
    
};

UENUM()
enum ENeonMapPOIType
{
    None UMETA(Hidden),
    MainTask UMETA(DisplayName = "主线"),
    BranchTask UMETA(DisplayName = "支线"),
    Search UMETA(DisplayName = "搜索"),
    Threat UMETA(DisplayName = "威胁"),
    Special UMETA(DisplayName = "特殊"),
    Evacuation UMETA(DisplayName = "撤离"),
    Max UMETA(Hidden)
};

USTRUCT()
struct FNeonMapTaskInfo
{
    UPROPERTY(EditDefaultsOnly,DisplayName = "任务ID")
    int32 TaskId;

    UPROPERTY(EditDefaultsOnly,DisplayName = "任务名称")
    FText Name;

    UPROPERTY(EditDefaultsOnly,DisplayName = "任务图标")
    TObjectPtr<UTexture2D> TaskIcon;

    UPROPERTY(EditDefaultsOnly,DisplayName = "开局显示任务图标")
    bool bTaskIconShowOnStart = false;

    UPROPERTY(EditDefaultsOnly,DisplayName = "任务威胁度")
    TaskStateTreeType::ETaskDifficulty TaskDiff = TaskStateTreeType::ETaskDifficulty::None;

    UPROPERTY(EditDefaultsOnly,DisplayName = "任务预览图片")
    TObjectPtr<UTexture2D> TaskPreviewPicture;

    UPROPERTY(EditDefaultsOnly,DisplayName = "任务描述")
    FText TaskDesc;

    UPROPERTY(EditDefaultsOnly,DisplayName = "任务奖励描述")
    FText AwardDesc;

    UPROPERTY(EditDefaultsOnly,DisplayName = "奖励描述颜色")
    FLinearColor AwardColor = FLinearColor(1,1,1,1);

    UPROPERTY(EditDefaultsOnly,DisplayName = "显示敌人红区")
    bool bEnemyThreatAreaShow = false;

    UPROPERTY(EditDefaultsOnly,DisplayName = "开局显示敌人红区")
    bool bEnemyThreatAreaShowOnStart = false;

    UPROPERTY(EditDefaultsOnly,DisplayName = "雷达扫描范围")
    float RadarScanRange = 75.f;

    bool IsValid()
    {
        return TaskId > 0;
    }
}



//地图系统需要的玩家相关数据
struct FNeonMapPlayerMovementData
{
    UPROPERTY(BlueprintReadWrite)
    TWeakObjectPtr<ALyraCharacter> Player = nullptr;

    UPROPERTY(BlueprintReadWrite)
    FVector Position = FVector::ZeroVector;

    UPROPERTY(BlueprintReadWrite)
    double FacingDirection = 0.f;
}

//地图系统需要的怪物相关数据
struct FNeonMapMonsterData
{
    UPROPERTY(BlueprintReadWrite)
    TWeakObjectPtr<ANeonAICharacter> Monster = nullptr;

    UPROPERTY(BlueprintReadWrite)
    FVector Location = FVector::ZeroVector;

    //TODO : 配置项，用于在地图上图标显示，可能为怪物体型，可能为怪物Tag
}

struct FNeonMapPlayerData
{
    UPROPERTY(BlueprintReadWrite)
    TWeakObjectPtr<ALyraCharacter> Player = nullptr;

    UPROPERTY(BlueprintReadWrite)
    UTexture2D Icon = nullptr;

    UPROPERTY(BlueprintReadWrite)
    FLinearColor PlayerColor = FLinearColor::White;
}

//玩家的标记点信息
struct FNeonPlayerMapMarkerData
{
    UPROPERTY()
    FGuid MarkerGuid;

    UPROPERTY()
    int64 PlayerUID = 0;

    UPROPERTY()
    FVector WorldLocation = FVector::ZeroVector;

    UPROPERTY()
    FLinearColor MarkerColor = FLinearColor::White;
}

//玩家死亡后的掉落点信息
struct FNeonMapDroppedData
{
    UPROPERTY()
    FGuid DropMarkerId; //地图掉落点ID

    UPROPERTY()
    int64 PlayerUID = 0;

    UPROPERTY()
    FVector DropLocation = FVector::ZeroVector;

    UPROPERTY()
    bool bIsLastDrop = false; //是否是最后一次掉落点
}

struct FNeonMapTerrainData
{
    UPROPERTY(EditDefaultsOnly)
    FString LevelName;

    UPROPERTY(EditDefaultsOnly)
    FString Description;
    
    UPROPERTY(EditDefaultsOnly)
    UTexture2D MiniMapTexture = nullptr;

}

struct FPOIStatus{
    bool bScanedAniPlayed = false;
};

struct FNeonMapScanInfo{
    FVector Location;
    bool bPlayed;
    TMap<FGuid, FPOIStatus> POIStatusMap;
}

struct FMapPOIDistanceCandidate
{
	FGuid Guid;
	float DistSquared;

	FMapPOIDistanceCandidate(FGuid InGuid, float InDistSq)
	{
		Guid = InGuid;
		DistSquared = InDistSq;
	}

	int opCmp(const FMapPOIDistanceCandidate& Other) const
	{
		if (DistSquared < Other.DistSquared)
			return -1;
		if (DistSquared > Other.DistSquared)
			return 1;
		return 0;
	}
};

UENUM()
enum ENeonLargeMapRenderActorType
{
    None,
    Common,
    LargeMap,
    Resurrection,
    Max
};

USTRUCT()
struct FNeonMapActorList
{
    UPROPERTY()
    TArray<AActor> ActorList;
}

struct FNeonMapRedZoneData
{
    FGuid TaskGuid;
}




namespace MapSystemUtil
{
    FString RenderActorTypeToString(ENeonLargeMapRenderActorType ActorType)
    {
        switch(ActorType)
        {
            case ENeonLargeMapRenderActorType::None:
                return "ENeonLargeMapRenderActorType:None";
            case ENeonLargeMapRenderActorType::Common:
                return "ENeonLargeMapRenderActorType:Common";
            case ENeonLargeMapRenderActorType::LargeMap:
                return "ENeonLargeMapRenderActorType:LargeMap";
            case ENeonLargeMapRenderActorType::Resurrection:
                return "ENeonLargeMapRenderActorType:Resurrection";
            default:
                return "ENeonLargeMapRenderActorType:Unknown";
        }
    }

    FString MapPOITypeToString(ENeonMapPOIType Type)
    {
        switch(Type)
        {
            case ENeonMapPOIType::None:
                return "ENeonMapPOIType:None";
            case ENeonMapPOIType::MainTask:
                return "ENeonMapPOIType:MainTask";
            case ENeonMapPOIType::BranchTask:
                return "ENeonMapPOIType:BranchTask";
            case ENeonMapPOIType::Search:
                return "ENeonMapPOIType:Search";
            case ENeonMapPOIType::Threat:
                return "ENeonMapPOIType:Threat";
            case ENeonMapPOIType::Special:
                return "ENeonMapPOIType:Special";
            case ENeonMapPOIType::Evacuation:
                return "ENeonMapPOIType:Evacuation";
            default:
                return "ENeonMapPOIType:Unknown";
        }
    }
}