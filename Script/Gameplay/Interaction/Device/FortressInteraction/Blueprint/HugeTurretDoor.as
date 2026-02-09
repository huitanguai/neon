struct FTurretDoorData
{

};

UCLASS()
class AHugeTurretDoor : ANeonTaskItemActorBase
{
//#region REGION Var
    private USkeletalMeshComponent DoorSKMesh = nullptr;
    
    UPROPERTY(EditAnywhere, Category = "Config", meta=(DisplayName="开门动画"))
    TObjectPtr<UAnimMontage> DoorAnimMontage;
    UPROPERTY(EditAnywhere, Category = "Config", meta=(DisplayName="播放速率"))
    float PlayRate = 1.f;
    UPROPERTY(EditAnywhere, Category = "Config|Section")
    FName OpenSectionName = n"Open";
    UPROPERTY(EditAnywhere, Category = "Config|Section")
    FName CloseSectionName = n"Close";
    UPROPERTY(EditAnywhere, Category="Config|Audio", meta=(DisplayName="巨炮仓门开启警报"))
	TSoftObjectPtr<UAkAudioEvent> DoorOpenAlarmAudio;
	UPROPERTY(EditAnywhere, Category="Config|Audio", meta=(DisplayName="巨炮仓门开启（起始节点）"))
	TSoftObjectPtr<UAkAudioEvent> DoorOpenStartAudio;
    UPROPERTY(EditAnywhere, Category="Config|Audio", meta=(DisplayName="巨炮仓门开启（结束节点）"))
	TSoftObjectPtr<UAkAudioEvent> DoorOpenEndAudio;
    UPROPERTY(EditAnywhere, Category="Config|Audio", meta=(DisplayName="巨炮仓门开启"))
	TSoftObjectPtr<UAkAudioEvent> DoorOpenLoopAudio;
    UPROPERTY(EditAnywhere, Category="Config|Audio", meta=(DisplayName="巨炮仓门开启（起始到循环间隔）"))
    float StartToLoopGap = 1.5f;

    UPROPERTY(Replicated, ReplicatedUsing = OnRep_IsInit)
    bool bIsInit = true;

    UPROPERTY(Replicated, ReplicatedUsing = OnRep_IsOpen)
    bool bIsOpen = false;
//#endregion REGION Var

    private int32 DoorOpenLoopAudioEventID = 0;
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        DoorSKMesh = GetComponent(USkeletalMeshComponent, n"DoorSKMesh");
        if(!IsValid(DoorSKMesh))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "AHugeTurretDoor::BeginPlay: DoorSKMesh is invalid");
            return;
        }

        UHugeTurretDoorAnimInstance AnimIns = Cast<UHugeTurretDoorAnimInstance>(DoorSKMesh.GetAnimInstance());
        if(IsValid(AnimIns))
        {
            AnimIns.OnMontageEnded.AddUFunction(this, n"OnMontageEndedHandle");
        }
        
    }

    void PlaySection(bool InIsOpen)
    {
        UHugeTurretDoorAnimInstance AnimIns = Cast<UHugeTurretDoorAnimInstance>(DoorSKMesh.GetAnimInstance());
        if(IsValid(AnimIns) && IsValid(DoorAnimMontage.Get()))
        {
            AnimIns.StopSlotAnimation();

            float Res = AnimIns.Montage_Play(
                DoorAnimMontage.Get(),
                PlayRate,
                EMontagePlayReturnType::MontageLength
            );

            if(Res != 0.f)
            {
                AnimIns.Montage_JumpToSection(InIsOpen ? OpenSectionName : CloseSectionName, DoorAnimMontage.Get());
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AHugeTurretDoor::PlaySection Monatge:{DoorAnimMontage.Get().GetName()} Section:{InIsOpen ? OpenSectionName : CloseSectionName}");
            }

            if(InIsOpen)
            {
                FLoadData Data;
                Data.CallBackName = n"OnDoorOpenStartAudioLoaded";
                Data.Object = this;
                InteractDeviceUtil::LoadAssetBySoftPtr(DoorOpenStartAudio, Data);
            }
        }
        else
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "AHugeTurretDoor::PlaySection: AnimIns Or DoorAnimMontage is invalid");
    }

    UFUNCTION()
    private void OnDoorOpenStartAudioLoaded(UObject LoadedObject)
    {
        UAkAudioEvent Audio = Cast<UAkAudioEvent>(LoadedObject);
        if(!IsValid(Audio))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "[Audio] AHugeTurretDoor::OnDoorOpenStartAudioLoaded: Audio is invalid");
            return;
        }
        //播放开始音效
        AkGameplay::PostEvent(Audio, this, 0);
        System::SetTimer(this, "OnDoorOpenStartAudioCallBack", StartToLoopGap, false);
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Audio] AHugeTurretDoor::OnDoorOpenStartAudioLoaded: PostEvent Audio:{Audio.GetName()}");
    }

    UFUNCTION()
    private void OnDoorOpenStartAudioCallBack(/**EAkCallbackType CallbackType, UAkCallbackInfo CallbackInfo */)
    {
        //if(CallbackType == EAkCallbackType::EndOfEvent)
        {
            //播放循环音效
            FLoadData Data;
            Data.CallBackName = n"OnDoorOpenLoopAudioLoaded";
            Data.Object = this;
            InteractDeviceUtil::LoadAssetBySoftPtr(DoorOpenLoopAudio, Data);
        }
    }

    UFUNCTION()
    private void OnDoorOpenLoopAudioLoaded(UObject LoadedObject)
    {
        UAkAudioEvent Audio = Cast<UAkAudioEvent>(LoadedObject);
        if(!IsValid(Audio))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "[Audio] AHugeTurretDoor::OnDoorOpenLoopAudioLoaded: Audio is invalid");
            return;
        }
        DoorOpenLoopAudioEventID = AkGameplay::PostEvent(Audio, this, 0);
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Audio] AHugeTurretDoor::OnDoorOpenLoopAudioLoaded: PostEvent Audio:{Audio.GetName()}");
    }

    UFUNCTION()
    void Stop()
    {
        UAnimInstance AnimIns = DoorSKMesh.GetAnimInstance();
        if(IsValid(AnimIns) && IsValid(DoorAnimMontage.Get()))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AHugeTurretDoor::Stop Monatge:{DoorAnimMontage.Get().GetName()} Section:{AnimIns.Montage_GetCurrentSection()}");
            AnimIns.Montage_Pause(DoorAnimMontage.Get());
        }
        else
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "AHugeTurretDoor::Stop: AnimIns Or DoorAnimMontage is invalid");
    }

    UFUNCTION()
    void Continue()
    {
        UAnimInstance AnimIns = DoorSKMesh.GetAnimInstance();
        if(IsValid(AnimIns) && IsValid(DoorAnimMontage.Get()))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, "AHugeTurretDoor::Continue Monatge:{DoorAnimMontage.Get().GetName()} Section:{AnimIns.Montage_GetCurrentSection()}");
            AnimIns.Montage_Resume(DoorAnimMontage.Get());
        }
        else
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "AHugeTurretDoor::Continue: AnimIns Or DoorAnimMontage is invalid");
    }

    UFUNCTION()
    void OnMontageEndedHandle(UAnimMontage Montage, bool bInterrupted)
    {
        UHugeTurretDoorAnimInstance AnimIns = Cast<UHugeTurretDoorAnimInstance>(DoorSKMesh.GetAnimInstance());
        if(Montage == DoorAnimMontage && IsValid(AnimIns))
        {
            FName CurSection = AnimIns.Montage_GetCurrentSection(Montage);
            // if(CurSection == OpenSectionName)
            // {
            //     bIsInit = false;
            //     bIsOpen = true;
            // }
            // else 
            if(CurSection == CloseSectionName)
            {
                UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Interact_Fortress_DoorCloseFinish, FTurretDoorData());
                // bIsInit = false;
                // bIsOpen = false;
            }
        }
    }

    UFUNCTION()
    void PlayOpenEndAudio()
    {
        //结束循环音效
        Neon::StopSoundEvent(DoorOpenLoopAudioEventID);
        //播放结束音效
        FLoadData Data;
        Data.CallBackName = n"OnAudioLoaded";
        Data.Object = this;
        InteractDeviceUtil::LoadAssetBySoftPtr(DoorOpenEndAudio, Data);
    }

    UFUNCTION()
    private void OnAudioLoaded(UObject LoadedObject)
    {
        UAkAudioEvent Audio = Cast<UAkAudioEvent>(LoadedObject);
        if(!IsValid(Audio))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "[Audio] AHugeTurretDoor::OnAudioLoaded: Audio is invalid");
            return;
        }
        AkGameplay::PostEvent(Audio, this, 0);
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Audio] AHugeTurretDoor::OnAudioLoaded: PostEvent Audio:{Audio.GetName()}");
    }

    UFUNCTION()
    void OnRep_IsInit()
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AHugeTurretDoor::OnRep_IsInit bIsInit:{bIsInit}");
    }

    UFUNCTION()
    void OnRep_IsOpen()
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AHugeTurretDoor::OnRep_IsOpen bIsOpen:{bIsOpen}");
    }
}