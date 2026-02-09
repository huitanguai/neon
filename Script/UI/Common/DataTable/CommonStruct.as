enum EItemTypeSystemCategory
{
    None UMETA(DisplayName = "None"),
    Depot UMETA(DisplayName = "仓库"),
    Equipment UMETA(DisplayName = "装备"),
    Production UMETA(DisplayName = "制造"),
}

struct FItemTypeCategoryData
{
    UPROPERTY()
    FText Name;
    UPROPERTY()
    FString L10NName;
    UPROPERTY()
    TArray<EItemDetailType> DetailTypeMap;
}

struct FSysConfigData
{
    UPROPERTY()
    EItemTypeSystemCategory Category;
    
    UPROPERTY()
    TArray<int32> ShowItemTypeCategoryIndex;
}