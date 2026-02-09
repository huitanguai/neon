UENUM()
enum EMapFogAgentType
{
    Location UMETA(DisplayName = "固定位置"),
    Actor UMETA(DisplayName = "动态Actor"),
};

UCLASS()
class UNeonMapFogAgent : UObject
{
    UPROPERTY()
    EMapFogAgentType Type = EMapFogAgentType::Location;

    UPROPERTY()
    TWeakObjectPtr<AActor> Agent;

    UPROPERTY()
    FVector Location;

    UPROPERTY()
    double Radius = 0.0;

    UPROPERTY()
    double ExploreTime = 0.0;

    double CurrentExploreTime = 0.0;
};
