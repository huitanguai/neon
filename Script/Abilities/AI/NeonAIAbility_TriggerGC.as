//对一定角度范围内的玩家 客户端 施加效果
UCLASS(meta = (DisplayName = "TriggerGC", Category = "NeonAI|Ability"))
class UNeonAIAbility_TriggerGC : UNeonAIAbilityMontageBase
{

    UPROPERTY(EditDefaultsOnly, Category = "Config", meta=(Categories="GameplayCue"), DisplayName = "GCTag")
    FGameplayTag GCTag;

    UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "效果范围距离")
    float EffectDist = 500.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "效果范围夹角")
    float EffectAngle = 180.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "开始愤怒的EventTag")
	FGameplayTag StartAngerTag;

    UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "筛选玩家的TraceType")
    ETraceTypeQuery TraceType = ETraceTypeQuery::Lyra_TraceChannel_Weapon;

    UPROPERTY(EditDefaultsOnly, Category = "Config", DisplayName = "DebugDraw类型")
    EDrawDebugTrace DebugTrace = EDrawDebugTrace::None;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CameraShake", DisplayName = "相机抖动")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

    UPROPERTY(EditDefaultsOnly, Category = "Config|CameraShake")
    float InnerRadius = .0f;

    UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CameraShake")
    float OuterRadius = 2500.0f;

    UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CameraShake")
    float FallOff = 0.5f;

    UFUNCTION(BlueprintOverride)
	void OnReceivedGameplayEvent(FGameplayTag EventTag, FGameplayEventData EventData)
	{
        if (StartAngerTag == EventTag)
        {
            AActor AbilityActor = GetAvatarActorFromActorInfo();
            TArray<AActor> ActorsToIgnores;
            ActorsToIgnores.Add(AbilityActor);
            TArray<FHitResult> HitResults;

            System::SphereTraceMulti(AbilityActor.GetActorLocation(), AbilityActor.GetActorLocation(), EffectDist, TraceType, false, ActorsToIgnores, DebugTrace, HitResults, false);
            
            TSet<AActor> Temp;
            for (auto& Ele : HitResults)
            {
                Temp.Add(Ele.GetActor());
            }

            for (auto Ele : Temp)
            {
                ALyraCharacter Hero = Cast<ALyraCharacter>(Ele);
                if (IsValid(Hero))
                {
                    FVector TempLocation = Hero.GetActorLocation();
                    TempLocation.Z = AbilityActor.GetActorLocation().Z;

                    FVector Dir = (TempLocation - AbilityActor.GetActorLocation()).GetSafeNormal();
                    FVector ForwardDir = AbilityActor.GetActorForwardVector();
                    float CrossValue = Dir.DotProduct(ForwardDir);
                    float Radian = Math::Acos(CrossValue);
                    float Angle = Math::RadiansToDegrees(Radian);
                    
                    if (Angle <= EffectAngle * 0.5)
                    {
                        // 附加效果
                        ULyraAbilitySystemComponent AbilityComponent = Hero.GetLyraAbilitySystemComponent();
                        FGameplayCueParameters GameplayCueParameters;
                        GameplayCueParameters.SetInstigator(Hero);
                        GameplayCueParameters.Location = AbilityActor.GetActorLocation();
                        AbilityComponent.AddGameplayCueWithParameters(GCTag, GameplayCueParameters);
                    }
                }
            }

            if (IsValid(CameraShakeClass))
            {
                Gameplay::PlayWorldCameraShake(CameraShakeClass, AbilityActor.GetActorLocation(), InnerRadius, OuterRadius, FallOff);
            }
        }
    }

}