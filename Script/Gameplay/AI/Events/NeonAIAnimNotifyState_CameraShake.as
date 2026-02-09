// 相机震动，仅供NeonAICharacter使用
class UNeonAIAnimNotifyState_CameraShake : UAnimNotifyState
{
    UFUNCTION(BlueprintOverride)
    bool NotifyBegin(USkeletalMeshComponent MeshComp, UAnimSequenceBase Animation, float TotalDuration, FAnimNotifyEventReference EventReference) const
    {
        if (!IsValid(Animation))
        {
            Warning(f"UNeonAIAnimNotifyState_CameraShake {GetName()} Animation is not valid");
            return false;
        }

        if (!IsValid(CameraShakeClass))
        {
            Warning(f"UNeonAIAnimNotifyState_CameraShake {Animation.GetName()} CameraShakeClass is not valid");
            return false;
        }

        return TryApplyCameraShake(MeshComp, Animation);
    }

    UFUNCTION(BlueprintOverride)
    bool NotifyEnd(USkeletalMeshComponent MeshComp, UAnimSequenceBase Animation, FAnimNotifyEventReference EventReference) const
    {
        if (bEndCameraShakeOnNotifyEnd)
        {
            ANeonAICharacter NeonAICharacter = Cast<ANeonAICharacter>(MeshComp.GetOwner());
            if (IsValid(NeonAICharacter) && HasAppliedCameraShake(NeonAICharacter))
            {
                EndCameraShake(NeonAICharacter);
            }
        }
        return false;
    }

    UFUNCTION(BlueprintOverride)
    bool NotifyTick(USkeletalMeshComponent MeshComp, UAnimSequenceBase Animation, float FrameDeltaTime, FAnimNotifyEventReference EventReference) const
    {
        // 连续尝试应用相机震动
        if (bContinuousTryApplyCameraShake)
        {
            ANeonAICharacter NeonAICharacter = Cast<ANeonAICharacter>(MeshComp.GetOwner());
            if (IsValid(NeonAICharacter) && !HasAppliedCameraShake(NeonAICharacter))
            {
                return TryApplyCameraShake(MeshComp, Animation);
            }
        }

        return false;
    }

    // 尝试应用相机震动至LocalPlayer
    bool TryApplyCameraShake(USkeletalMeshComponent MeshComp, UAnimSequenceBase Animation) const
    {
        if (!IsValid(MeshComp) || !IsValid(Animation))
        {
            return false;
        }

        ANeonAICharacter NeonAICharacter = Cast<ANeonAICharacter>(MeshComp.GetOwner());
        // 服务器不应用相机震动
        if (!IsValid(NeonAICharacter) || NeonAICharacter.GetWorld().GetNetMode() == ENetMode::NM_DedicatedServer)
        {
            Warning(f"UNeonAIAnimNotifyState_CameraShake {Animation.GetName()} Owner is not a neon ai character");
            return false;
        }

        auto _World = FAngelscriptGameThreadScopeWorldContext(NeonAICharacter.GetWorld());
        APlayerController PlayerController = Gameplay::GetPlayerController(0);
        APlayerCameraManager PlayerCameraManager = Gameplay::GetPlayerCameraManager(0);

        if (IsValid(NeonAICharacter) && IsValid(PlayerController) && IsValid(PlayerCameraManager))
        {
            const FVector SocketLocation = MeshComp.GetSocketLocation(SocketName);
            if (SocketLocation == FVector::ZeroVector)
            {
                Warning(f"UNeonAIAnimNotifyState_CameraShake {Animation.GetName()} Socket({SocketName}) is not valid");
            }

            if (CheckPlayerInShakeRange(SocketLocation, PlayerController))
            {
                ApplyCameraShake(NeonAICharacter, PlayerCameraManager);
                return true;
            }
        }
        return false;
    }

    // 检测玩家是否在震动范围
    bool CheckPlayerInShakeRange(FVector ShakeLocation, APlayerController PlayerController) const
    {
        if (IsValid(PlayerController) && IsValid(PlayerController.GetControlledPawn()))
        {
            auto _World = FAngelscriptGameThreadScopeWorldContext(PlayerController.GetWorld());
            const FVector PlayerLocation = PlayerController.GetControlledPawn().GetActorLocation();
            const FBox Box = FBox(ShakeLocation - BoxExtent, ShakeLocation + BoxExtent);
            const bool bIsInside = Box.IsInside(PlayerLocation);

            if (bDebug)
            {
                System::DrawDebugBox(ShakeLocation, BoxExtent, FLinearColor::White, FRotator(), DebugTime);
                System::DrawDebugPoint(PlayerLocation, 50.f, bIsInside ? FLinearColor::Red : FLinearColor::Green, DebugTime);
            }
            return bIsInside;
        }
        return false;
    }

    // 应用相机震动至LocalPlayer
    void ApplyCameraShake(ANeonAICharacter NeonAICharacter, APlayerCameraManager PlayerCameraManager) const
    {
        if (IsValid(NeonAICharacter) && IsValid(PlayerCameraManager))
        {
            if (bClearOtherCameraShake && NeonAICharacter.CachedCameraShakeToPlayer.IsValid())
            {
                Log(f"UNeonAIAnimNotifyState_CameraShake {NeonAICharacter.GetName()} stop cached camera shake {NeonAICharacter.CachedCameraShakeToPlayer.Get().GetName()}");
                PlayerCameraManager.StopCameraShake(NeonAICharacter.CachedCameraShakeToPlayer);
            }
            
            UCameraShakeBase NewShake = PlayerCameraManager.StartCameraShake(CameraShakeClass, Magnitude, ShakePlaySpace, ShakePlaySpaceRot);
            NeonAICharacter.CachedCameraShakeToPlayer = NewShake;
            
            if (IsValid(NewShake))
            {
                Log(f"UNeonAIAnimNotifyState_CameraShake {NeonAICharacter.GetName()} apply camera shake {NewShake.GetName()}");
            }
            else
            {
                Warning(f"UNeonAIAnimNotifyState_CameraShake {NeonAICharacter.GetName()} failed to apply camera shake");
            }
        }
    }

    // 检查是否已应用相机震动
    bool HasAppliedCameraShake(ANeonAICharacter NeonAICharacter) const
    {
        return IsValid(NeonAICharacter) && NeonAICharacter.CachedCameraShakeToPlayer.IsValid() && NeonAICharacter.CachedCameraShakeToPlayer.Get().GetClass() == CameraShakeClass;

    }

    // 结束相机震动
    void EndCameraShake(ANeonAICharacter NeonAICharacter) const
    {
        if (IsValid(NeonAICharacter))
        {
            auto _World = FAngelscriptGameThreadScopeWorldContext(NeonAICharacter.GetWorld());
            APlayerCameraManager PlayerCameraManager = Gameplay::GetPlayerCameraManager(0);
            if (IsValid(PlayerCameraManager) && HasAppliedCameraShake(NeonAICharacter))
            {
                Log(f"UNeonAIAnimNotifyState_CameraShake {NeonAICharacter.GetName()} stop camera shake {NeonAICharacter.CachedCameraShakeToPlayer.Get().GetName()}");
                PlayerCameraManager.StopCameraShake(NeonAICharacter.CachedCameraShakeToPlayer);
                NeonAICharacter.CachedCameraShakeToPlayer = nullptr;
            }
        }
    }

    // 相机震动class
	UPROPERTY(EditInstanceOnly, Category = "Camera Shake")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

	// 插槽/骨骼名称
	UPROPERTY(EditInstanceOnly,Category = "Camera Shake")
	FName SocketName;

	// 影响范围
	UPROPERTY(EditInstanceOnly,Category = "Camera Shake")
	FVector BoxExtent = FVector(500.f);

    // 震动强度
    UPROPERTY(EditInstanceOnly,Category = "Camera Shake")
    float Magnitude = 1.f;

    // 震动空间
    UPROPERTY(EditInstanceOnly,Category = "Camera Shake")
    ECameraShakePlaySpace ShakePlaySpace = ECameraShakePlaySpace::CameraLocal;

    // 震动空间旋转
    UPROPERTY(EditInstanceOnly,Category = "Camera Shake")
    FRotator ShakePlaySpaceRot = FRotator::ZeroRotator;

    // 是否清除其他相机震动
    UPROPERTY(EditInstanceOnly,Category = "Camera Shake")
    bool bClearOtherCameraShake = true;

    // 是否在NotifyEnd时结束相机震动
    UPROPERTY(EditInstanceOnly,Category = "Camera Shake")
    bool bEndCameraShakeOnNotifyEnd = true;

    // 是否连续尝试应用相机震动
    UPROPERTY(EditInstanceOnly,Category = "Camera Shake")
    bool bContinuousTryApplyCameraShake = true;

    // 是否开启调试
    UPROPERTY(EditInstanceOnly,Category = "Debug")
    bool bDebug = false;

    UPROPERTY(EditInstanceOnly,Category = "Debug")
    float DebugTime = 5.f;
}