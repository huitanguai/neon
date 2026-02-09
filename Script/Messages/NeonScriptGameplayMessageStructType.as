USTRUCT()
struct FNeonMessageWithController
{
	UPROPERTY(BlueprintReadWrite, Category = Gameplay)
	FGameplayTag Channel;

	UPROPERTY(BlueprintReadWrite, Category = Gameplay)
	TObjectPtr<APlayerController> PlayerController = nullptr;
}