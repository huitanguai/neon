// A additional payload to wrap FName info in GameplayCue 
UCLASS()
class UNameArrayPayload : UObject
{
    UPROPERTY()
    TArray<FName> Names;
};