UCLASS()
class UPCGRuleConfig : UDataAsset
{
    UPROPERTY(EditAnywhere)
    FText Comment;

    UPROPERTY(EditAnywhere, Category="Rules", DisplayName = "SpecificRules")
    TArray<FPCGRuleConfigRow> SpecificRuleSet;
}

// USTRUCT(BlueprintType)
struct FPCGRuleConfigRow
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Comment;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rules", DisplayName = "SpecificRules")
	ESpecificRules SpecificRules;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rules", meta=(Categories="POI"), DisplayName = "POItag")
	FGameplayTag SpawnPointTag;

};

enum ESpecificRules
{
	LeavingMissionStation	= 0			UMETA(DisplayName="撤离任务-车站"),
    LeavingMissionTail	    = 1			UMETA(DisplayName="撤离任务-尾巴阀"),
    RadarStation            = 2			UMETA(DisplayName="雷达站"),
};
