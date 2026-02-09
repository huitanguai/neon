
//蓄力被打爆GA
UCLASS()
class UGA_MonsterExplode : UNeonGameplayAbility_Advance
{

    UPROPERTY(EditDefaultsOnly,Category = "Skill Config | DataAsset")
    TObjectPtr<UFlashDataAsset> FlashDataAsset;

    // //被打爆的被击动画
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | Montage")
    // TSoftObjectPtr<UAnimMontage> ExplodeMontage;
    // //相机抖动类
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | CameraShake")
    // TSubclassOf<UCameraShakeBase> CameraShake;
    // //爆炸范围
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | ExplodeRange")
    // float ExplodeRange = 3000.f;
    // //爆炸伤害
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | ExplodeRange")
    // float ExplodeDamage = 10.f;
    // //是否绘制检测体
    // UPROPERTY(EditDefaultsOnly,Category = "Skill Config | DrawDebugCollision")
    // bool bIsDrawCollision = false;


    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        //Print("爆炸GA+++");

        if(IsValid(FlashDataAsset.Get().ExplodeMontage.Get()))
        {

            //播放爆炸蒙太奇
            UAbilityTask_PlayMontageAndWait ExplodeTask_PlayMontageAndWait = AngelscriptAbilityTask::PlayMontageAndWait(this,n"Task_PlayMontageAndWait_Explode",FlashDataAsset.Get().ExplodeMontage.Get());
            ExplodeTask_PlayMontageAndWait.OnCompleted.AddUFunction(this,n"ExplodeTaskOnCompleted");
            ActivateTask_PlayMontageAndWait(ExplodeTask_PlayMontageAndWait);

        }


        //trace character
        TArray<AActor> HitCharacters;
        HitCharacters = SpawnDamageTraceCollision(GetOwningActorFromActorInfo().GetActorLocation(),FlashDataAsset.Get().ExplodeRange,FlashDataAsset.Get().bIsDrawCollision);

        for(auto HitActor : HitCharacters)
        {
            ACharacter HitPawn = Cast<ACharacter>(HitActor);
            if(!HitCharacters.IsEmpty() && IsValid(HitPawn))
            {

                //apply result
                //Print(f"{ HitPawn.GetName()}",20.f);
                FNeonDamageContext DamageContext;
                DamageContext.Damage = FlashDataAsset.Get().ExplodeDamage;
                UNeonHitCommon::ApplyDamage(HitPawn,DamageContext);

                //震屏效果
                if(IsValid(HitPawn.GetController()) && IsValid(FlashDataAsset.Get().CameraShake))
                {
                    if(Neon::IsPlayer(HitPawn))
                    {
                        Cast<ANeonPlayerController>(HitPawn.GetController()).ClientStartCameraShake(FlashDataAsset.Get().CameraShake);
                        //HitPawn.GetController().ClientStartCameraShake(CameraShake);
                    }
                }
            }
        }
    }



    //call back functions

    //爆炸后蒙太奇完成
    UFUNCTION()
    void ExplodeTaskOnCompleted()
    {
        EndTaskByInstanceName(n"Task_PlayMontageAndWait_Explode");
    }




}