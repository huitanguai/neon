enum ETaskItemHandStatus
{
	LeftHand,
    TwoHand,
};

class UTaskItemDefinition : UPrimaryDataAsset
{
    UPROPERTY(Category = "Neon|Name")
    FText DisplayName;
    UPROPERTY(Category = "Neon|HoldStatus")
    ETaskItemHandStatus HandStatus = ETaskItemHandStatus::LeftHand;

    UPROPERTY(Category = "Neon|Montage")
    UAnimMontage PickMontage;
    UPROPERTY(Category = "Neon|Montage")
    UAnimMontage DropMontage;
    UPROPERTY(Category = "Neon|Montage")
    UAnimMontage HoldMontage;
    UPROPERTY(Category = "Neon|Montage")
    UAnimMontage SubmitMontage;

    UPROPERTY(Category = "Neon|Config")
    UStaticMesh ItemMesh;
    UPROPERTY(Category = "Neon|Config")
    FVector ItemMeahOffset;
    UPROPERTY(Category = "Neon|Config")
    FName HandSocketName = n"itemR";
    UPROPERTY(Category = "Neon|Config")
    FName HoldSocketName = n"lowerarm_fwd_l";

    UPROPERTY(Category = "Neon|GameplayCueTag")
    FGameplayTag InHand = GameplayTags::GameplayCue_Interact_TaskItem_Hand;
    UPROPERTY(Category = "Neon|GameplayCueTag")
    FGameplayTag InSocket = GameplayTags::GameplayCue_Interact_TaskItem_Socket;
    UPROPERTY(Category = "Neon|GameplayCueTag")
    FGameplayTag Submit = GameplayTags::GameplayCue_Interact_TaskItem_Submit;
    UPROPERTY(Category = "Neon|Tag")
    FGameplayTag PickGATag = GameplayTags::AbilityTag_Hero_Action_Interact_Interactable_TaskItem_PickUp;
    UPROPERTY(Category = "Neon|Tag")
    FGameplayTag DropGATag = GameplayTags::AbilityTag_Hero_Action_Interact_Interactable_TaskItem_PutDown;


    //后续可扩展
};