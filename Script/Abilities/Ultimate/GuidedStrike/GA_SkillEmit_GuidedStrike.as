class UScriptNeonkillGuidedStrikeEmit : UNeonGameplayAbility_GuidedStrikeEmit
{
    default IsTickOnBegin = true;
    default IsTickEveryFrame = true;

    UPROPERTY(BlueprintReadWrite,Category = "Config")
    FDataRegistryId SkillData;

    UPROPERTY(BlueprintReadWrite,Category = "Config")
    FDataRegistryId BeaconData;

    UPROPERTY(BlueprintReadWrite,Category = "Config")
    float TraceMaxDistance;
    UPROPERTY(BlueprintReadWrite,Category = "Config")
    float BeamMaxDistance;
    UPROPERTY(BlueprintReadWrite,Category = "Config")
    UNiagaraSystem BeamNiagara;

    UPROPERTY(BlueprintReadWrite,Category = "Runtime")
    FTrainLaunchPolicyInstanceHandle PolictyHandle;

    UPROPERTY(BlueprintReadWrite,Category = "Runtime")
    UNiagaraComponent BeamComponent;

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        if(IsValid(Neon::GetTrainActor()))
        {
            Neon::GetTrainActor().OnUltimateLaunchPolicyRegister.AddUFunction(this,n"OnUltimateLaunchPolicyRegister");
        }
        FHitResult AimResult = GetAimTraceResult();
        if(AimResult.GetbBlockingHit())
        {
            TryLaunch(AimResult.Location);
        }
        else
        {
            if(IsLocallyControlled())
            { 
                FText TipsText = NeonL10N::GetCodeText("UltimateSkill_InValidLocationChoose");
                FName UIResID = n"T_Skill_110004";
                ViewUtil::ShowSkillTips(TipsText,nullptr,UIResID);
            }
        }
        StartTick();
        if(IsLocallyControlled())
        {
            if(!IsValid(BeamComponent))
            {
                BeamComponent = Niagara::SpawnSystemAttached(BeamNiagara,GetLyraCharacterFromActorInfo().Mesh,n"WeaponR_Socket",GetLyraCharacterFromActorInfo().GetActorLocation(),FRotator(0),EAttachLocation::KeepRelativeOffset,false);
                BeamComponent.SetRelativeLocation(FVector(0));
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnBarDisActive()
    {
        if(AbilitySystem::IsGameplayAbilityActive(this))
        {
            PopEquipmentAfterEmit();
            EndAbility();
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnTick(float DeltaTime)
    {   
        FHitResult AimResult = GetAimTraceResult();
        if(UltimateSkill::IsValidInstanceHandle(PolictyHandle) && AimResult.GetbBlockingHit())
        {
            UNeonUltimateLaunchPolicyBase PolicyInstance = UltimateSkill::GetLaunchPolicyInstanceByHandle(PolictyHandle);
            if(IsValid(PolicyInstance))
            {
                TArray<AUltimateLaunchInstanceBase> AllLaunchInstance = PolicyInstance.GetAllLaunchInstance();
                if(AllLaunchInstance.IsValidIndex(0))
                {
                    ANeonScriptGuidedMissile GuidedMissile = Cast<ANeonScriptGuidedMissile>(AllLaunchInstance[0]);
                    if(IsValid(GuidedMissile))
                    {
                        GuidedMissile.UpdateTargetLocation(AimResult.Location);
                    }
                }
            }
        }
        else if(AimResult.GetbBlockingHit())
        {
           TryLaunch(AimResult.Location);
        }

        if(IsValid(BeamComponent))
        {
            FVector StartLocation = AimResult.TraceStart;
            FVector TraceEnd = AimResult.GetbBlockingHit()? AimResult.Location : AimResult.TraceEnd;
            FVector TraceDir = (TraceEnd - StartLocation).GetSafeNormal();
            
            BeamComponent.SetVectorParameter(n"BeamTarget",StartLocation + TraceDir * BeamMaxDistance);
        }
    }

    UFUNCTION(BlueprintOverride)
    void WaitInputReleaseCallBack(float TimeHeld)
    {
        CancelAbility();
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        if(IsValid(BeamComponent))
        {
            BeamComponent.Deactivate();
            BeamComponent.DestroyComponent();
            BeamComponent = nullptr;
        }
    }


    UFUNCTION()
    void OnUltimateLaunchPolicyRegister(UNeonUltimateLaunchPolicyBase Instance)
    {
        if(IsValid(Instance) && Instance.GetCurrentUserCharacter() == GetOwningActorFromActorInfo())
        {
            Instance.OnLaunchPolicyStateChange.AddUFunction(this,n"OnPolicyStateChange");
        }
    }
    UFUNCTION()
    void OnPolicyStateChange(FUltimateLaunchPolicyStateEventData InNewStateData)
    {
        if(InNewStateData.NewState == EUltimateLaunchPolicyStateType::Completed)
        {
            if(HasAuthority())
            {
                CommitAbility();
            }
            if(IsBarActive())
            {
                PopEquipmentAfterEmit();
                if(AbilitySystem::IsGameplayAbilityActive(this))
                {
                    EndAbility();
                }
            }
        }
    }

    UFUNCTION()
    void TryLaunch(FVector TargetPoint)
    {
        if(HasAuthority())
        {
            if(!UltimateSkill::IsValidInstanceHandle(PolictyHandle))
            {
                if(IsValid(Neon::GetTrainActor()))
                {
                    ALyraPlayerController PlayerController = Cast<ALyraPlayerController>(GetControllerFromActorInfo());
                    if(IsValid(PlayerController))
                    {
                        TArray<FVector> TargetPointArray;
                        TargetPointArray.Add(TargetPoint);
                        PolictyHandle = Neon::GetTrainActor().ConfirmLaunchActive(TaskUtil::GetPlayerUID(PlayerController),SkillData,TargetPointArray);
                    }
                 }
            }
        }
    }

    UFUNCTION()
    FHitResult GetAimTraceResult() const
    {
        FVector CameraPos = FVector::ZeroVector;
	    FVector	CameraDir = FVector::ZeroVector;
        NeonAbilitySystem::GetCameraPositionAndDirection(GetLyraCharacterFromActorInfo(), CameraPos,CameraDir);

        FHitResult OutData;
        TArray<AActor>IgnoreActors;
        IgnoreActors.Add(GetLyraCharacterFromActorInfo());
        System::SphereTraceSingle(CameraPos,CameraPos + CameraDir * TraceMaxDistance,10,NeonAbilitySystem::ConvertToTraceType(ECollisionChannel::ECC_Visibility),false,IgnoreActors,EDrawDebugTrace::None,OutData,true);
        return OutData;
    }
}