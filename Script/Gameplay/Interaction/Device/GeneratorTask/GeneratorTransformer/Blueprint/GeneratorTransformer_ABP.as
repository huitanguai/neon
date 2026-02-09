class UGeneratorTransformer_ABP : UAnimInstance
{
    UPROPERTY()
    bool bIsGameSuccess = false;
    UPROPERTY(BlueprintReadWrite)
    ALyraCharacter CurrentPlayer;
    UPROPERTY(BlueprintReadWrite)
    bool bNeedAdd = false;

    UPROPERTY(BlueprintReadWrite)
    FRotator ResultRotator;

    AGeneratorTransformer_AS Device;

    UFUNCTION(BlueprintOverride)
    void BlueprintBeginPlay()
    {
        Device = Cast<AGeneratorTransformer_AS>(GetOwningActor());
        if(!IsValid(Device))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"{this.GetName()} ::AGeneratorTransformer_AS ABP Error Owner Net:{GetWorld().GetNetMode()}");
        }
    }

    UFUNCTION(BlueprintOverride)
    void BlueprintUpdateAnimation(float DeltaTimeX)
    {
        if(IsValid(CurrentPlayer) && bNeedAdd)
        {//itemL
            FVector HoldHandLocation = CurrentPlayer.Mesh.GetSocketLocation(n"index_03_l") + CurrentPlayer.Mesh.GetSocketLocation(n"thumb_03_half_l");
            HoldHandLocation = HoldHandLocation/2;
            if(IsValid(Device))
            {
                FVector HoldHand = Device.GetActorTransform().InverseTransformPositionNoScale(HoldHandLocation);
                FVector Hold = Device.GetActorTransform().InverseTransformPositionNoScale(Device.AnimMesh.GetSocketLocation(n"joystick_l"));
                ResultRotator = Neon::FindLookAtRotation(Hold, HoldHand);
            }
        }
    }
};