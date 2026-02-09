
	// 获取爆炸范围内的所有Actor
	// TArray<AActor> TraceMonsters = GlobalFunctionLibrary::GetActorsInSphere(ECollisionChannel::ECC_Pawn, GetActorLocation(), ElectromagneticAnchorDataAsset.Get().Radius);



class AElectromagneticAnchor : ANeonAOEActorBase
{
	UPROPERTY(EditDefaultsOnly,Category = "config")
    TObjectPtr<UElectromagneticAnchorDataAsset> ElectromagneticAnchorDataAsset;

	// UPROPERTY(DefaultComponent,Attach = Root)
	// USphereComponent TraceCompeonent;

	UPROPERTY(DefaultComponent,Attach = Root)
	UUSkillRadialForceComponent RadialForceComponent;
	

	UPROPERTY(DefaultComponent,Attach = Root)
	USkeletalMeshComponent AnchorMeshComponent;

	TArray<AActor> TraceMonsters;
	//当前actor的坐标
	FVector ActorPos = FVector::ZeroVector;

	TMap<ANeonAICharacter,UNiagaraComponent> ChainEffectMap;
	// 已经设置过怪物覆盖材质的集合（服务端去重用）
	TSet<TWeakObjectPtr<AActor>> MonsterOverlayAppliedSet;
	// 怪物覆盖材质到期时间（服务端清理用，不做续时）
	TMap<TWeakObjectPtr<AActor>, float> MonsterOverlayExpiryTimes;
	
	int32 LooppingSoundEventID = -1;

	AActor OwnerActor = nullptr;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		InitRadialForceComponent();
		RadialForceComponent.Activate();
		ExpandAnchorMesh();
		if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
		{	
			//落地生成烟雾特效
			if(ElectromagneticAnchorDataAsset.Get().FogEffect != nullptr)
			{
				Niagara::SpawnSystemAtLocation(ElectromagneticAnchorDataAsset.Get().FogEffect, GetActorLocation(), FRotator::ZeroRotator);
			}
		}
		//绑定接受伤害通知
        if(HasAuthority())
        {
            UNeonDamageManagerSubsystem DamageManagerSubsystem = UNeonDamageManagerSubsystem::Get();
            if (IsValid(DamageManagerSubsystem))
            {
                DamageManagerSubsystem.OnDamageApplied.AddUFunction(this, n"OnDamageAppliedEvent");
            }
        }
		//落地展开音效
		if(ElectromagneticAnchorDataAsset.Get().LandAndOpenSoundEvent != nullptr)
        {
            AkGameplay::PostEventAtLocation(ElectromagneticAnchorDataAsset.Get().LandAndOpenSoundEvent, GetActorLocation(), FRotator::ZeroRotator);
        }
		if(ElectromagneticAnchorDataAsset.Get().LooppingSoundEvent != nullptr)
        {
            LooppingSoundEventID = AkGameplay::PostEventAtLocation(ElectromagneticAnchorDataAsset.Get().LooppingSoundEvent, GetActorLocation(), FRotator::ZeroRotator);
        }
	}

	//这里赋值时序是最晚的，会cover组件的默认赋值
	UFUNCTION()
	void InitRadialForceComponent()
	{
		RadialForceComponent.Radius = ElectromagneticAnchorDataAsset.Get().Radius;
		RadialForceComponent.ForceStrength = ElectromagneticAnchorDataAsset.Get().DrawStrength;
		RadialForceComponent.bImpulseVelChange = false;
		RadialForceComponent.ConnectionVFXSystem = ElectromagneticAnchorDataAsset.Get().AnchorChainEffect;
		RadialForceComponent.VFXTargetParameterName = ElectromagneticAnchorDataAsset.Get().AnchorChainEffectSocketName;	
		RadialForceComponent.AnchorCurveFloat = ElectromagneticAnchorDataAsset.Get().DrawStrengthCurve;
		//设置吸引的怪物数量上限
		RadialForceComponent.MaxAffectedMonsters = 0;
		RadialForceComponent.IgnoreAILevelThreshold = ElectromagneticAnchorDataAsset.Get().MinIgnoreAILevel;
		OwnerActor = GetOwner();

	}

	//展开Mesh
	UFUNCTION()
	void ExpandAnchorMesh()
	{
		if(AnchorMeshComponent != nullptr)
		{
			if(AnchorMeshComponent.GetSkeletalMeshAsset() != nullptr)
			{
				AnchorMeshComponent.PlayAnimation(ElectromagneticAnchorDataAsset.Get().AnchorExpandAnimation.Get(),false);
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	void Destroyed()
	{

		//停止循环音效
		if(LooppingSoundEventID != -1)
		{
			Neon::StopSoundEvent(LooppingSoundEventID);
		}
		if(ElectromagneticAnchorDataAsset.Get().EndSoundEvent != nullptr)
		{
			AkGameplay::PostEventAtLocation(ElectromagneticAnchorDataAsset.Get().EndSoundEvent, GetActorLocation(), FRotator::ZeroRotator);
		}
		
		//解绑伤害通知
		if(HasAuthority())
        {
            UNeonDamageManagerSubsystem DamageManagerSubsystem = UNeonDamageManagerSubsystem::Get();
            if (DamageManagerSubsystem != nullptr)
            {
                DamageManagerSubsystem.OnDamageApplied.UnbindObject(this);
            }

        }
		System::ClearTimer(this, "ClearOverlayMaterial");
		System::ClearTimer(this, "TickMonsterOverlayMaterials");
		MonsterOverlayAppliedSet.Empty();
		MonsterOverlayExpiryTimes.Empty();
		RadialForceComponent.DestroyComponent();

		
	}

	UFUNCTION()
    void OnDamageAppliedEvent(AActor Target, const FNeonDamageContext&in DamageContext, const FNeonDamageResult&in DamageResult)
    {
		//判断非玩家受到伤害
		ALyraCharacter PlayerCharacter = Cast<ALyraCharacter>(Target);
		if(PlayerCharacter != nullptr) return;
		//过滤本锚点造成的转伤，避免递归
		if(DamageContext.DamageCauser == this) return;
		if(DamageContext.DamageCauser.IsValid() && DamageContext.DamageCauser.Get().GetClass().IsChildOf(AElectromagneticAnchor)) return;
		//判断是否在范围内
		bool bIsInRange = false;
		for(auto Monster : RadialForceComponent.ConnectedMonsters)
		{
			if(Monster.Get() == Target)
			{
				bIsInRange = true;
				break;
			}
		}
		if(!bIsInRange) return;
		if(OwnerActor == nullptr) return;
		//if(!HasAuthority()) return;
		if(DamageContext.DamageCauser.IsValid() && DamageContext.DamageCauser.Get() == this)
		{
			//避免转伤再触发特效
		}
		else
		{
			MulticastSpawnDamageTransferFX(Target, GetActorLocation());
		}
		if(HasAuthority())
		{
			TryApplyMonsterOverlayMaterial(Target);
		}
		for(auto Monster : RadialForceComponent.ConnectedMonsters)
		{
			if(DamageContext.Instigator == this) continue;
			if(DamageContext.Instigator.IsValid() && DamageContext.Instigator.Get().GetClass().IsChildOf(AElectromagneticAnchor)) continue;
			if(Monster.Get() == Target) continue;
			MulticastSpawnDamageTransferFX(this, Monster.Get().GetActorLocation());
			MulticastSpawnLightningFX(Monster.Get());
			if(HasAuthority())
			{
				TryApplyMonsterOverlayMaterial(Monster.Get());
			}
			FNeonDamageContext MonsterDamageContext;
			MonsterDamageContext.Damage = DamageContext.Damage * ElectromagneticAnchorDataAsset.Get().DamageTransferScal;
			MonsterDamageContext.Instigator = OwnerActor;
			MonsterDamageContext.DamageCauser = this;
            UNeonHitCommon::ApplyDamage(Monster.Get(),MonsterDamageContext);
		}
		//传导伤害时，生成电磁锚覆盖材质
		if(HasAuthority())
		{
			MulticastSetOverlayMaterial();
			System::ClearTimer(this, "ClearOverlayMaterial");
			//设置材质存在时间
			System::SetTimer(this, "ClearOverlayMaterial", 1.f, false);
		}
    }

	UFUNCTION()
	void ClearOverlayMaterial()
	{
		if(HasAuthority())
		{
			MulticastClearOverlayMaterial();
		}
	}

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSetOverlayMaterial()
	{
		if(AnchorMeshComponent != nullptr)
		{
			AnchorMeshComponent.SetOverlayMaterial(ElectromagneticAnchorDataAsset.Get().LightingOverlayMaterial.Get());
		}
	}

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastClearOverlayMaterial()
	{
		if(AnchorMeshComponent != nullptr)
		{
			AnchorMeshComponent.SetOverlayMaterial(nullptr);
		}
	}

	UFUNCTION()
	void TryApplyMonsterOverlayMaterial(AActor TargetActor)
	{
		if(TargetActor == nullptr) return;
		if(ElectromagneticAnchorDataAsset.Get().MonsterLightingOverlayMaterial == nullptr) return;
		if(MonsterOverlayAppliedSet.Contains(TargetActor))
		{
			// 已经有该材质时不重复叠加
			return;
		}

		if(GetWorld() == nullptr) return;

		const float RemoveTime = Math::Max(0.01f, ElectromagneticAnchorDataAsset.Get().MonsterLightingOverlayMaterialRemoveTime);
		const float ExpiryTime = GetWorld().GetTimeSeconds() + RemoveTime;

		MonsterOverlayAppliedSet.Add(TargetActor);
		MonsterOverlayExpiryTimes.Add(TargetActor, ExpiryTime);
		MulticastSetMonsterOverlayMaterial(TargetActor);
		System::SetTimer(this, "TickMonsterOverlayMaterials", 0.1f, true);
	}

	UFUNCTION()
	void TickMonsterOverlayMaterials()
	{
		if(!HasAuthority()) return;
		if(GetWorld() == nullptr) return;

		const float CurrentTime = GetWorld().GetTimeSeconds();
		TArray<TWeakObjectPtr<AActor>> ActorsToClear;
		for(auto Elem : MonsterOverlayExpiryTimes)
		{
			if(!Elem.GetKey().IsValid() || Elem.GetValue() <= CurrentTime)
			{
				ActorsToClear.Add(Elem.GetKey());
			}
		}

		for(auto ActorPtr : ActorsToClear)
		{
			if(ActorPtr.IsValid())
			{
				MulticastClearMonsterOverlayMaterial(ActorPtr.Get());
			}
			MonsterOverlayAppliedSet.Remove(ActorPtr);
			MonsterOverlayExpiryTimes.Remove(ActorPtr);
		}

		if(MonsterOverlayExpiryTimes.Num() == 0)
		{
			System::ClearTimer(this, "TickMonsterOverlayMaterials");
		}
	}

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSetMonsterOverlayMaterial(AActor TargetActor)
	{
		if(GetWorld().GetNetMode() == ENetMode::NM_DedicatedServer) return;
		if(TargetActor == nullptr) return;
		if(ElectromagneticAnchorDataAsset.Get().MonsterLightingOverlayMaterial == nullptr) return;

		USkeletalMeshComponent TargetMesh = Cast<USkeletalMeshComponent>(TargetActor.GetComponentByClass(USkeletalMeshComponent));
		if(TargetMesh == nullptr) return;

		TargetMesh.SetOverlayMaterial(ElectromagneticAnchorDataAsset.Get().MonsterLightingOverlayMaterial.Get());
	}

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastClearMonsterOverlayMaterial(AActor TargetActor)
	{
		if(GetWorld().GetNetMode() == ENetMode::NM_DedicatedServer) return;
		if(TargetActor == nullptr) return;

		USkeletalMeshComponent TargetMesh = Cast<USkeletalMeshComponent>(TargetActor.GetComponentByClass(USkeletalMeshComponent));
		if(TargetMesh == nullptr) return;

		TargetMesh.SetOverlayMaterial(nullptr);
	}

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSpawnLightningFX(AActor TargetActor)
	{
		if(GetWorld().GetNetMode() == ENetMode::NM_DedicatedServer) return;
		if(TargetActor == nullptr) return;
		if(ElectromagneticAnchorDataAsset.Get().LightningEffect == nullptr) return;

		USceneComponent AttachComp = TargetActor.GetComponentByClass(USkeletalMeshComponent);
		if(AttachComp == nullptr)
		{
			AttachComp = TargetActor.GetRootComponent();
		}
		if(AttachComp == nullptr) return;

		UNiagaraComponent LightningComp = Niagara::SpawnSystemAttached(ElectromagneticAnchorDataAsset.Get().LightningEffect, AttachComp, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true);
		if(LightningComp != nullptr)
		{
			LightningComp.Activate(true);
		}
	}

    UFUNCTION(NetMulticast, Unreliable)
    void MulticastSpawnDamageTransferFX(AActor StartActor, FVector TargetLocation)
    {
        if(GetWorld().GetNetMode() == ENetMode::NM_DedicatedServer) return;
        if(GetWorld() != nullptr)
        {
            Log("DamageTransferFX NetMode: " + GetWorld().GetNetMode());
        }
        if(ElectromagneticAnchorDataAsset.Get().DamageTransfer == nullptr)
        {
            Log("DamageTransferFX: DamageTransfer is null");
            return;
        }
		if(StartActor == nullptr)
        {
            Log("DamageTransferFX: StartActor is null");
            return;
        }

		USceneComponent AttachComp = StartActor.GetComponentByClass(USkeletalMeshComponent);
		if(AttachComp == nullptr)
		{
			AttachComp = StartActor.GetRootComponent();
		}
		if(AttachComp == nullptr)
        {
            Log("DamageTransferFX: AttachComp is null for StartActor " + StartActor.GetName());
            return;
        }

        UNiagaraComponent NiagaraComp = Niagara::SpawnSystemAttached(ElectromagneticAnchorDataAsset.Get().DamageTransfer, AttachComp, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true);
        if(NiagaraComp != nullptr)
        {
			NiagaraComp.SetVectorParameter(n"TargetPosition", TargetLocation);
        }
		// //牵引的怪物感电特效
        // Niagara::SpawnSystemAttached(ElectromagneticAnchorDataAsset.Get().LightningEffect.Get(), AttachComp, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true);
		
    }
};


