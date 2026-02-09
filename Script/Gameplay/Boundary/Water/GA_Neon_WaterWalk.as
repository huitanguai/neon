class UScriptGameAbility_WaterWalk_AS : UUNeonGameplayAbility_Water
{
    UPROPERTY(EditAnywhere, Category = "Config", meta =(DisplayName = "浅水区-深水区移速"))
    float ShallowWaterSpeedRatio = 0.65f; 
    UPROPERTY(EditAnywhere, Category = "Config", meta =(DisplayName = "深水区-死亡区移速"))
    float DeepWaterSpeedRatio = 0.4f;
    UPROPERTY(EditAnywhere, Category = "Config", meta =(DisplayName = "默认地表水区深度"))
    float SurfaceWaterDepth = 0.4f; 
    UPROPERTY(EditAnywhere, Category = "Config", meta =(DisplayName = "默认浅水区深度"))
    float ShallowWaterDepth = 1.2f;

    private ACharacter Owner;
    private UNeonCharacterMovementComponentBase CharacterMovementBase;
    UWaterBoundaryComponent_As WaterBoundaryComp = nullptr;
    private bool bIsClient = false;
    
    UFUNCTION(BlueprintOverride)
    void ActivateAbilityWaterGA()
    {
        bIsClient = Neon::IsClientOrStandalone(_GetOwner().GetWorld());
        float CurWaterDepth = GetWaterDepth();
        float CurRatio = CurWaterDepth > GetShallowWaterDepth() ? DeepWaterSpeedRatio : ShallowWaterSpeedRatio;
        Log(f"UScriptGameAbility_WaterWalk_AS ActivateAbility OnBeginAbility=========bIsClient:{bIsClient} CurRatio:{CurRatio} RelativeDepth:{CurWaterDepth}");
        SetSpeedRatio(CurRatio);
	}

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        Log(f"UScriptGameAbility_WaterWalk_AS ActivateAbility OnEndAbility bIsClient：{bIsClient}");
        SetSpeedRatio(1.f);
    }

    private ACharacter _GetOwner()
    {
        if(!IsValid(Owner))
        {
            Owner = Cast<ACharacter>(GetOwningActorFromActorInfo());
        }
        
        return Owner;
    }

    private void _ResetCharacterMovementBase()
    {
        if(!IsValid(CharacterMovementBase))
        {
            if(IsValid(_GetOwner()))
            {
                ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(_GetOwner());
                UCharacterMovementComponent CharacterMovement = LyraCharacter.CharacterMovement;
                if (CharacterMovement.IsValid_())
                {
                    CharacterMovementBase = Cast<UNeonCharacterMovementComponentBase>(CharacterMovement);
                }
            }
        }
    }

    void SetSpeedRatio(float InSpeedRatio = 1.f)
    {
        _ResetCharacterMovementBase();
        if(IsValid(CharacterMovementBase))
        {
            CharacterMovementBase.SetSpeedScale(InSpeedRatio);
        }
    } 

    /**地表水深度 */
    float GetSurfaceWaterDepth()
    {
        if(IsValid(GetUWaterBoundaryComponent()))
        {
            return GetUWaterBoundaryComponent().SurfaceWaterDepth;
        }

        return SurfaceWaterDepth;
    }

    /**浅水区深度 */
    float GetShallowWaterDepth()
    {
        if(IsValid(GetUWaterBoundaryComponent()))
        {
            return GetUWaterBoundaryComponent().ShallowWaterDepth;
        }

        return ShallowWaterDepth;
    }

    private UWaterBoundaryComponent_As GetUWaterBoundaryComponent()
    {
        if(WaterBoundaryComp == nullptr)
        {
            WaterBoundaryComp = _GetOwner().GetComponentByClass(UWaterBoundaryComponent_As);
        }
        return WaterBoundaryComp;
    }
}