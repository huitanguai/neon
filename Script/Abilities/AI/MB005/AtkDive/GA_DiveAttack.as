
//俯冲攻击
UCLASS()
class UGA_DiveAttack : UNeonGameplayAbility_Advance
{


    //资产配置表
    UPROPERTY(EditDefaultsOnly,Category = "Skill Config | DataAsset")
    TObjectPtr<UDiveDataAsset> DivehDataAsset;

    UPROPERTY()
    AActor TargetActor;

    UPROPERTY()
    AActor StartPositionActor;

    UPROPERTY()
    AActor SelectPositionActor;


    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        if(DivehDataAsset.Get().AdvanceMontage.Get() != nullptr && DivehDataAsset.Get().DiveCurve.Get() != nullptr)
        {
            
            SelectPositionActor = SpawnActor(DivehDataAsset.Get().ReturnPointClass,FVector(0,0,1000.f));
            StartPositionActor = SpawnActor(DivehDataAsset.Get().ReturnPointClass,GetOwningActorFromActorInfo().GetActorLocation());
            //SelectPositionActor.SetActorLocation(FVector(0,0,1000.f));
            
            //暂时先走到player0，后面在锁定一仇
            TargetActor = Gameplay::GetPlayerCharacter(0);

            //转向
            GetOwningActorFromActorInfo().SetActorRotation(FindLookAtRotation_AS(GetOwningActorFromActorInfo().GetActorLocation(),TargetActor.GetActorLocation()));

            //俯冲蒙太奇
            UNeonAbilityTask_PlayMontageAndWaitWithNotify DiveMontageTask = CreatePlayMontageAndWait_AS(this,n"DiveTask_PlayMontageAndWaitWithNotify",DivehDataAsset.Get().AdvanceMontage);
            DiveMontageTask.OnNotifyBegin.AddUFunction(this,n"DiveTask_OnNotifyBegin");
            DiveMontageTask.OnCompleted.AddUFunction(this,n"DiveTask_OnCompleted");
            DiveMontageTask.ReadyForActivation();
          
            

            UAbilityTask_ApplyRootMotionMoveToActorForce DiveMoveTask = ApplyRootMotionMoveToActorForce_AS(
                this,n"DiveTask_ApplyRootMotionMoveToActorForce",TargetActor,FVector(0,0,0),
                ERootMotionMoveToActorTargetOffsetType::AlignFromTargetToSource,DivehDataAsset.Get().AdvanceMontage.Get().SequenceLength,nullptr,nullptr,
                false,EMovementMode::MOVE_None,true,DivehDataAsset.Get().DiveCurve.Get(),nullptr,ERootMotionFinishVelocityMode::SetVelocity,
                FVector(0,0,0),0.f,true,50.f);
            DiveMoveTask.OnFinished.AddUFunction(this,n"DiveMoveTask_OnFinished");
            DiveMoveTask.ReadyForActivation();
           

        } 


    }


    //call backs
    UFUNCTION()
    void DiveTask_OnNotifyBegin(FName NotifyName)
    {

        Print(NotifyName.ToString());

        //trace character
        TArray<AActor> HitCharacters;
        FVector HitLoc = GetOwningActorFromActorInfo().GetActorLocation() + GetOwningActorFromActorInfo().GetActorForwardVector() * 100;
        HitCharacters = SpawnDamageTraceCollision(HitLoc,100.f,true);

        for(auto HitPlayer : HitCharacters)
        {
            
            ACharacter HitPawn = Cast<ACharacter>(HitPlayer);
            if(!HitCharacters.IsEmpty() && IsValid(HitPawn))
            {

                //apply result
                //Print(f"{ HitPawn.GetName()}",20.f);
                FNeonDamageContext DamageContext;
                DamageContext.Damage = DivehDataAsset.Get().DiveDamage;
                UNeonHitCommon::ApplyDamage(HitPawn,DamageContext);

                //震屏效果
                // if(IsValid(HitPlayer.GetController()) && IsValid(FlashDataAsset.Get().CameraShake))
                // {
                //     if(Neon::IsPlayer(HitPawn))
                //     {
                //         Cast<ANeonPlayerController>(HitPawn.GetController()).ClientStartCameraShake(FlashDataAsset.Get().CameraShake);
                //         //HitPawn.GetController().ClientStartCameraShake(CameraShake);
                //     }
                // }
            }

        }


    }

    UFUNCTION()
    void DiveTask_OnCompleted(FName NotifyName)
    {

        Print("DiveTask_OnCompleted");


    }

    UFUNCTION()
    void DiveMoveTask_OnFinished(bool DestinationReached, bool TimedOut, FVector FinalTargetLocation)
    {
        
        if(DestinationReached)
        {
            //到达指定位置

            //转向
            GetOwningActorFromActorInfo().SetActorRotation(FindLookAtRotation_AS(GetOwningActorFromActorInfo().GetActorLocation(),SelectPositionActor.GetActorLocation()));

            UNeonAbilityTask_PlayMontageAndWaitWithNotify ArriveMontageTask = CreatePlayMontageAndWait_AS(this,n"DiveTask_PlayMontageAndWaitWithNotify",DivehDataAsset.Get().AdvanceMontage);
           
            ArriveMontageTask.ReadyForActivation();
          
            

            UAbilityTask_ApplyRootMotionMoveToActorForce ArriveMoveTask = ApplyRootMotionMoveToActorForce_AS(
                this,n"DiveTask_ApplyRootMotionMoveToActorForce",SelectPositionActor,FVector(0,0,0),
                ERootMotionMoveToActorTargetOffsetType::AlignFromTargetToSource,DivehDataAsset.Get().AdvanceMontage.Get().SequenceLength,nullptr,nullptr,
                false,EMovementMode::MOVE_Flying,true,DivehDataAsset.Get().DiveCurve.Get(),nullptr,ERootMotionFinishVelocityMode::SetVelocity,
                FVector(0,0,0),0.f,true,500.f);
            
            ArriveMoveTask.OnFinished.AddUFunction(this,n"DiveFinish");
           
            ArriveMoveTask.ReadyForActivation();
        }
        else
        {
            //没有到达指定位置（被阻挡）

            //转向
            GetOwningActorFromActorInfo().SetActorRotation(FindLookAtRotation_AS(GetOwningActorFromActorInfo().GetActorLocation(),StartPositionActor.GetActorLocation()));

            UNeonAbilityTask_PlayMontageAndWaitWithNotify ArriveMontageTask = CreatePlayMontageAndWait_AS(this,n"DiveTask_PlayMontageAndWaitWithNotify",DivehDataAsset.Get().AdvanceMontage);
           
            ArriveMontageTask.ReadyForActivation();
          
            

            UAbilityTask_ApplyRootMotionMoveToActorForce ArriveMoveTask = ApplyRootMotionMoveToActorForce_AS(
                this,n"DiveTask_ApplyRootMotionMoveToActorForce",StartPositionActor,FVector(0,0,0),
                ERootMotionMoveToActorTargetOffsetType::AlignFromTargetToSource,DivehDataAsset.Get().AdvanceMontage.Get().SequenceLength,nullptr,nullptr,
                false,EMovementMode::MOVE_Flying,true,DivehDataAsset.Get().DiveCurve.Get(),nullptr,ERootMotionFinishVelocityMode::SetVelocity,
                FVector(0,0,0),0.f,true,50.f);

            ArriveMoveTask.OnFinished.AddUFunction(this,n"DiveFinish");
            ArriveMoveTask.ReadyForActivation();


        }

    }

    UFUNCTION()
    void DiveFinish(bool DestinationReached, bool TimedOut, FVector FinalTargetLocation)
    {
        EndAbility();
    }



}