class UGA_SummonMatesAS : UNeonSkillGameplayAbilityBase
{
    // TODO YK
    UPROPERTY(EditDefaultsOnly, Category = "Config")
    UAbilityConfig1004 AbilityConfig1004;

    UPROPERTY(EditDefaultsOnly, Category = "Config")
    FString ActivateFailedText;

    UPROPERTY()
    FVector CCLocation;

    UFUNCTION(BlueprintOverride)
    bool CanActivateAbility(FGameplayAbilityActorInfo ActorInfo, FGameplayAbilitySpecHandle Handle,
                            FGameplayTagContainer& RelevantTags) const
    {
        UNeonCommandCenterSubsystem CCSubsystem = UNeonCommandCenterSubsystem::Get();
        ANeonCommandCenter CommandCenter = CCSubsystem.GetActiveCommandCenter(GetAvatarActorFromActorInfo());
        // 没有激活的指挥中枢, 直接不激活GA TODO YK
        if (!IsValid(CommandCenter))
        {
            // 弹出激活失败提示
            FText ActivationFailedText = NeonL10N::GetCodeText("ActivationFailed_NoCommandCenter");
            FName UIResID = n"T_Skill_Hero004_003";
            ViewUtil::ShowSkillTips(ActivationFailedText, nullptr, UIResID);
            RelevantTags.AddTag(GameplayTags::ActivateFailTags_NoCommandCenter);
            return false;
        }
        return true;
    }

    UFUNCTION(BlueprintOverride)
    void OnAbilityAdded()
    {
        PreloadAudioEvent(AbilityConfig1004.SummonMatesReleaseAudio);
    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        UNeonCommandCenterSubsystem CCSubsystem = UNeonCommandCenterSubsystem::Get();
        ANeonCommandCenter CommandCenter = CCSubsystem.GetActiveCommandCenter(GetAvatarActorFromActorInfo());
        CCLocation = CommandCenter.GetActorLocation();

        // TODO yk refactor
        UNeonScriptAbilityLogicHelperControllerComponent LogicHelperComp = ScriptAbilityLogicHelperControllerComponent::FindScriptAbilityLogicHelperControllerComponent(GetAvatarActorFromActorInfo());
        LogicHelperComp.Set1004Config(AbilityConfig1004);
        auto CC = Cast<ANeonCommandCenterAS>(UNeonCommandCenterSubsystem::Get().GetActiveCommandCenter(GetAvatarActorFromActorInfo()));
        if (IsValid(CC))
        {
            LogicHelperComp.Set1004CC(CC);
            LogicHelperComp.SpawnAntennaEffect();
        }
        
        if (IsLocallyControlled())
        {
            // PreloadAudioEvent(AbilityConfig1004.SummonMatesReleaseAudio);
            AkGameplay::PostEvent(AbilityConfig1004.SummonMatesReleaseAudio, GetAvatarActorFromActorInfo(), 0);
        }

        // FTransform CCTransform = CommandCenter.GetActorTransform();

        // auto RingTransforms = GenerateRingTransforms(CCLocation, 200.f, 3);
        // for (const auto& Transform : RingTransforms)
        // {
        //     LogicHelperComp.SpawnMateAtLocation(Transform);
        // }
    }

    // TODO yk refactor
    void PreloadAudioEvent(TSoftObjectPtr<UAkAudioEvent> AkEvent)
    {
        if (!AkEvent.IsNull() && AkEvent.IsPending())
        {
            AkEvent.LoadAsync(FOnSoftObjectLoaded());
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        if (!bWasCancelled)
        {
            CommitAbility();
        }
    }

    UFUNCTION()
    TArray<FTransform> GenerateRingTransforms(const FVector& Center, float Length, int32 NumPoints)
    {
        TArray<FTransform> Result;

        if (NumPoints <= 0 || Length <= 0.f)
        {
            return Result;
        }

        Result.Reserve(NumPoints);

        const float AngleStepDeg = 360.f / NumPoints;

        for (int32 Index = 0; Index < NumPoints; ++Index)
        {
            const float AngleDeg = AngleStepDeg * Index;
            const float AngleRad = Math::DegreesToRadians(AngleDeg);

            // 在水平面上(XY平面)生成点，忽略Z方向的偏移
            const float X = Math::Cos(AngleRad) * Length;
            const float Y = Math::Sin(AngleRad) * Length;

            FVector PointLocation = Center + FVector(X, Y, 0.f);

            // 计算从 Center 指向 Point 的方向，并忽略 Pitch（只用 Yaw）
            FVector Dir = PointLocation - Center;
            Dir.Z = 0.f; // 忽略高度，保持水平朝向

            FRotator Rot = Dir.Rotation(); // 这里 Rotation() 会返回只有 Yaw 的朝向（Pitch≈0）

            Result.Add(FTransform(Rot, PointLocation));
        }

        return Result;
    }    
};
