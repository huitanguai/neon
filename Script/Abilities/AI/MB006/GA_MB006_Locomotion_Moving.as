UCLASS(meta = (DisplayName = "006跳跃移动", Category = "NeonAI|Ability"))
class UGA_MB006_Locomotion_Moving : UGA_AI_Locomotion_Moving
{
    default IsTickEveryFrame = true;

	float MaxUpMovementValue;

    
    UPROPERTY(EditDefaultsOnly, Category = "跳跃移动")
    FName UpMovementCurveName = n"UpMovement";
    bool bHasChangeAnimTickOption;
    EVisibilityBasedAnimTickOption CachedVisibilityBasedAnimTickOption;

    void EnableServerCharacterMeshRefreshBones()
    {
        if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            return;
        }
        USkeletalMeshComponent Mesh = GetActorInfo().SkeletalMeshComponent;
        bHasChangeAnimTickOption = true;
        CachedVisibilityBasedAnimTickOption = Mesh.VisibilityBasedAnimTickOption;
        Mesh.VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    }

    void DisableServerCharacterMeshRefreshBones()
    {
        if (GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            return;
        }

        bHasChangeAnimTickOption = false;
        // 关闭DS 蒙太奇动画骨骼更新
        {
            USkeletalMeshComponent Mesh = GetActorInfo().SkeletalMeshComponent;
            {
                Mesh.VisibilityBasedAnimTickOption = CachedVisibilityBasedAnimTickOption;
            }
        }
    }

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
        UNeonMonster_AnimInstance AnimInst = GetAnimInstanceFromActorInfo_Safe();
        if (!IsValid(AnimInst))
        {
            return;
        }
        GetAICharacterMovementCompSafe().SetJumpTargetLocation(FVector::ZeroVector);
		StartTick();
        EnableServerCharacterMeshRefreshBones();
	}

	UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
	{
        GetAICharacterMovementCompSafe().SetJumpTargetLocation(FVector::ZeroVector);
        EndTick();
        DisableServerCharacterMeshRefreshBones();
	}

	UFUNCTION(BlueprintOverride)
	void OnTick(float DeltaTime)
	{
        // float   test = AnimInst.GetCurveValue(UpMovementCurveName);
        if(HasAuthority())
        {
            //下落的时候进行warpring
            if(GetAICharacterMovementCompSafe().Velocity.Z < 0.f)
            {
                FVector CharacterLocation = GetAvatarActorFromActorInfo().GetActorLocation();
                FVector OutLocation;
            	if (UNavigationSystemV1::ProjectPointToNavigation(
                    CharacterLocation, 
                    OutLocation, 
                    nullptr, 
                    nullptr, 
                    FVector(20.f, 20.f, 1000.f)))
                {
                    UNeonMonster_AnimInstance AnimInst = GetAnimInstanceFromActorInfo_Safe();
                    float   UpMovementValue = AnimInst.GetCurveValue(UpMovementCurveName);
                    MaxUpMovementValue = Math::Max(MaxUpMovementValue, UpMovementValue);
                    float   Height = CharacterLocation.Z - OutLocation.Z;
                    //高度差大于动画跳跃高度，才有下落的价值
                    if(Height > UpMovementValue && MaxUpMovementValue > KINDA_SMALL_NUMBER)
                    {
                        float DeltaZ = Height - UpMovementValue;
                        float LerpValue = Math::Lerp(1.f, 0.f, UpMovementValue / MaxUpMovementValue);
                        FHitResult HitResult;
                        GetAvatarActorFromActorInfo().AddActorWorldOffset(FVector(0.f, 0.f, -LerpValue*DeltaZ),true,HitResult,false);
                        GetAICharacterMovementCompSafe().SetJumpTargetLocation(GetAvatarActorFromActorInfo().GetActorLocation());
                    }
                }
                else{
                    EndTick();
                }

            }
        }else
        {
            if(GetAICharacterMovementCompSafe().GetJumpTargetLocation() != FVector::ZeroVector)
            {
                        FHitResult HitResult;
                GetAvatarActorFromActorInfo().SetActorLocation(GetAICharacterMovementCompSafe().GetJumpTargetLocation(),true,HitResult,false);
            }
        }
    };

};