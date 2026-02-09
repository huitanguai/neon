UCLASS(Meta = (DisplayName = "Neon Camera Post Process", ShowWorldContextPin))
class UNeonAnimNotifyState_CameraPostProcess_AS : UAnimNotifyState
{
    // 镜头后处理效果Tag
    UPROPERTY(Meta = (GameplayTagFilter = "CameraPostProcess"), Category = "Config")
    FGameplayTag PostProcessEffectTag;

    UFUNCTION(BlueprintOverride)
    bool NotifyBegin(USkeletalMeshComponent MeshComp, UAnimSequenceBase Animation, float TotalDuration, const FAnimNotifyEventReference&in EventReference) const
    {
        if (!IsValid(MeshComp.GetOwner()))
        {
            return false;
        }

        if ((MeshComp.GetOwner().HasAuthority() && Neon::IsDedicatedServerByObject(MeshComp)))
        {
            return false;
        }
        
        UNeonCameraPostProcessMgrComponent MgrComponent = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(Neon::GetLocalPlayerController(MeshComp));

        if (!IsValid(MgrComponent))
        {
            return false;
        }
        
        MgrComponent.StartCameraPostProcessByTag(PostProcessEffectTag);
        return true;
    }

    UFUNCTION(BlueprintOverride)
    bool NotifyEnd(USkeletalMeshComponent MeshComp, UAnimSequenceBase Animation, const FAnimNotifyEventReference&in EventReference) const
    {
        if (!IsValid(MeshComp.GetOwner()))
        {
            return false;
        }

        if ((MeshComp.GetOwner().HasAuthority() && Neon::IsDedicatedServerByObject(MeshComp)))
        {
            return false;
        }
        
        UNeonCameraPostProcessMgrComponent MgrComponent = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(Neon::GetLocalPlayerController(MeshComp));

        if (!IsValid(MgrComponent))
        {
            return false;
        }
        
        MgrComponent.EndCameraPostProcessByTag(PostProcessEffectTag);
        return true;
    }

    UFUNCTION(BlueprintOverride)
    FString GetNotifyName() const
    {
        FString NotifyName;
        NotifyName.Append(f"Neon Camera Post Process");
        NotifyName.Append(" ");
        NotifyName.Append(PostProcessEffectTag.ToString());
        return NotifyName;
    }
}