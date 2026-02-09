


class UNeonAIAnimNotifyState_Trample_AS : UNeonAIAnimNotifyState_Trample
{
	

	//相机震动class
	UPROPERTY(EditInstanceOnly,Category = "Trample Config")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;
	//插槽/骨骼名称（绑定时千万看好组件中是否添加好了，否则会崩溃！！！）
	UPROPERTY(EditInstanceOnly,Category = "Trample Config")
	FName SocketName;
	//影响范围
	UPROPERTY(EditInstanceOnly,Category = "Trample Config")
	float Distance;
	//编辑器开始后是否绘制胶囊体(测试用)
	UPROPERTY(EditInstanceOnly,Category = "Trample Config")
	bool bCapsuleVisiable = false;
	//胶囊体参数
	UPROPERTY(EditInstanceOnly,Category = "Trample Config")
	FCapsuleParams Params;
	
	// 践踏伤害 
	UPROPERTY(EditInstanceOnly,Category = "Trample Config")
	float TrampleDamage;
	//击退强度(数值为倍数关系，默认为1)
	UPROPERTY(EditInstanceOnly,Category = "Trample Config")
	float RepelIntensity;
	//是否开启击退效果
	UPROPERTY(EditInstanceOnly,Category = "Trample Config")
	bool bIsRepel;
	//是否开启调试显示
	UPROPERTY(EditInstanceOnly,Category = "Trample Config")
	bool bIsVisibleDebug = false;

	UFUNCTION(BlueprintOverride)
	bool NotifyBegin(USkeletalMeshComponent MeshComp, UAnimSequenceBase Animation, float TotalDuration,
					 FAnimNotifyEventReference EventReference) const
	{
		auto _World = FAngelscriptGameThreadScopeWorldContext(MeshComp.GetWorld());
		//UNeonTrampleTraceComponent TrampleTraceComp = MeshComp.GetOwner().FindComponentByClass<UNeonTrampleTraceComponent>();
		if(IsValid(MeshComp.GetOwner()))
		{
			UNeonTrampleTraceComponent TrampleTraceComp = FindComponentByClass_AS(MeshComp.GetOwner());
			if (IsValid(TrampleTraceComp))
			{
				if (!SocketName.ToString().IsEmpty())
				{
					TrampleTraceComp.CapsuleParams = Params;
					TrampleTraceComp.SetTrampleInfo(TrampleDamage,RepelIntensity,bIsRepel);
					TrampleTraceComp.TrampleTrace_Start(SocketName,bCapsuleVisiable);
				}
			}
		}
		return false;
	}


	

	UFUNCTION(BlueprintOverride)
	bool NotifyEnd(USkeletalMeshComponent MeshComp, UAnimSequenceBase Animation,
				   FAnimNotifyEventReference EventReference) const
	{
		auto _World = FAngelscriptGameThreadScopeWorldContext(MeshComp.GetWorld());
		//UNeonTrampleTraceComponent TrampleTraceComp = MeshComp->GetOwner().FindComponentByClass<UNeonTrampleTraceComponent>();
		UNeonTrampleTraceComponent TrampleTraceComp = FindComponentByClass_AS(MeshComp.GetOwner());
		if (IsValid(TrampleTraceComp))
		{
			if (!SocketName.ToString().IsEmpty())
			{
				Print(f"NotifyEnd TrampleTraceComp IsValid = {IsValid(TrampleTraceComp)}");
				TrampleTraceComp.TrampleTrace_Stop(SocketName,bCapsuleVisiable);
				TArray<ACharacter> Players= TrampleTraceComp.GetAllControlledPlayer();
				if (Players.Num() > 0)
				{
					if (MeshComp.GetOwner().HasAuthority())
					{
					}
					else
					{
						TrampleTraceComp.SetPlayerCameraShake(Players,CameraShakeClass,Distance);
					}
				}
			}
		}
		return false;
	}

	UFUNCTION(BlueprintOverride)
	bool NotifyTick(USkeletalMeshComponent MeshComp, UAnimSequenceBase Animation, float FrameDeltaTime,
					FAnimNotifyEventReference EventReference) const
	{
		if(bIsVisibleDebug == false)
		{
			return false;
		}
		auto _World = FAngelscriptGameThreadScopeWorldContext(MeshComp.GetWorld());
		FVector Loc1 = MeshComp.GetSocketRotation(SocketName).GetForwardVector() * Params.InLocOffset.X;
		FVector Loc2 = MeshComp.GetSocketRotation(SocketName).GetRightVector() * Params.InLocOffset.Y;
		FVector Loc3 = MeshComp.GetSocketRotation(SocketName).GetUpVector() * Params.InLocOffset.Z;
		FVector Loc = MeshComp.GetSocketLocation(SocketName) + Loc1 + Loc2 + Loc3;
		if(IsValid(MeshComp.GetOwner()))
		{
			UNeonTrampleTraceComponent TrampleTraceComp = FindComponentByClass_AS(MeshComp.GetOwner());
			//	System::DrawDebugCapsule(MeshComp.GetOwner().GetActorLocation(),TrampleTraceComp.CapsuleParams.InHalfHeight,TrampleTraceComp.CapsuleParams.InRadius,FRotator(TrampleTraceComp.CapsuleParams.InPitchAngle,0,0),FLinearColor::Blue,1.f,0.f);
			if(!IsValid(TrampleTraceComp) )
			{
				FRotator Rot = MeshComp.GetSocketRotation(SocketName) + Params.InRotate;
				System::DrawDebugCapsule(Loc,Params.InHalfHeight,Params.InRadius,Rot,FLinearColor::Blue,1.f,0.f);
			}
		}
		return false;
	}



};