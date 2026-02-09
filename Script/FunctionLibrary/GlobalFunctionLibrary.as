const int32 INVALID_IDX = -1;

// #region REGION Mixin
mixin bool IsValid_(const UObject Object)
{
	return IsValid(Object);
}

mixin bool IsNull_(UObject Obj)
{
	return Obj == nullptr;
}

mixin bool IsValidMulti(const UObject Object, const UObject Object1) 
{
    return IsValid(Object) && IsValid(Object1);
}

mixin bool IsValidMulti(const UObject Object, const UObject Object1, const UObject Object2)
{
    return IsValid(Object) && IsValid(Object1) && IsValid(Object2);
}

mixin bool IsValidMulti(const UObject Object, const UObject Object1, const UObject Object2, const UObject Object3)
{
    return IsValid(Object) && IsValid(Object1) && IsValid(Object2) && IsValid(Object3);
}

mixin bool IsValidMulti(const UObject Object, const UObject Object1, const UObject Object2, const UObject Object3, const UObject Object4)
{
    return IsValid(Object) && IsValid(Object1) && IsValid(Object2) && IsValid(Object3) && IsValid(Object4);
}

mixin bool IsNetMode(const UObject Actor, ENetMode NetMode)
{
	if(IsValid(Actor))
	{
		UWorld World = Actor.GetWorld();
		if(IsValid(World) && World.GetNetMode() == NetMode)
		{
			return true;
		}
	}
	return false;
}

// #endregion Mixin

namespace GlobalFunctionLibrary
{
// #region REGION Decal
	UFUNCTION(BlueprintCallable, Category = "Decal")
	void SpawnTreeDecalComps(UMaterialInterface TreeDecalClass, FVector DecalSize, TArray<UDecalComponent>&out DecalComps)
	{
		DecalComps.Empty();
		for (int i = 0; i <= 2; i++)
		{
			UDecalComponent DecalComp = Gameplay::SpawnDecalAtLocation(
				TreeDecalClass,
				DecalSize,
				FVector(0, 0, 0),
				FRotator(0, -90, 0));

			DecalComp.SetVisibility(false);
			DecalComps.AddUnique(DecalComp);
		}
	}
// #endregion Decal

// #region REGION Train
	UFUNCTION(BlueprintCallable)
	void CacheTrainActor(ANeonTrainBase&out TrainActor)
	{
		TrainActor = nullptr;
		TArray<AActor> TrainActors;
		Gameplay::GetAllActorsOfClass(ANeonTrainBase, TrainActors);
		if (!TrainActors.IsEmpty())
		{
			TrainActor = Cast<ANeonTrainBase>(TrainActors[0]);
		}
	}
// #endregion Train

// #region REGION OverlapDetect
	/**
	 * 获取长方体范围内的Actor
	 * @param BoxCenter 		检测中心点, 例如ActorLocation
	 * @param BoxExtents 		检测范围
	 * @param BoxRotation 		Box的旋转
	 * @param Range				检测距离
	 * @param Width				检测宽度
	 * @param Height			检测高度
	*/
	UFUNCTION(BlueprintCallable, Category = "Explosion")
	bool GetActorsInOrientedBox(TArray<AActor>& OutActors, TArray<EObjectTypeQuery> ObjectTypes, FVector BoxCenter, FVector BoxExtents, FRotator BoxRotation, TArray<AActor> ActorsToIgnore = TArray<AActor>(), bool bDrawDebug = false)
	{
		bool bOverlapped = System::BoxOverlapActorsWithOrientation(
			BoxCenter,
			BoxExtents,
			BoxRotation,
			ObjectTypes,
			AActor,
			ActorsToIgnore,
			OutActors
		);

		if (bDrawDebug)
		{
			System::DrawDebugBox(
				BoxCenter,
				BoxExtents,
				FLinearColor::Red,
				BoxRotation,
				5,
				10.0f
			);
		}
		return bOverlapped;
	}

	/** 获取爆炸范围内的Actors */
	UFUNCTION(BlueprintCallable, Category = "Explosion")
	TArray<AActor> GetActorsInSphere(ECollisionChannel CollisionChannel, FVector ExplosionLocation, float ExplosionRadius, TArray<AActor> ActorsToIgnore = TArray<AActor>())
	{
		TArray<EObjectTypeQuery> ObjectTypes;
		ObjectTypes.Add(NeonAbilitySystem::ConvertToObjectType(CollisionChannel));

		TArray<AActor> OutActors;
		System::SphereOverlapActors(
			ExplosionLocation,
			ExplosionRadius,
			ObjectTypes,
			AActor,
			ActorsToIgnore,
			OutActors);

		return OutActors;
	}

// #endregion OverlapDetect

// #region REGION Explosion & Damage
	float GetRangePct(float MinValue, float MaxValue, float InValue)
	{
		const float Divisor = MaxValue - MinValue;
		if (Math::IsNearlyZero(Divisor))
		{
			return InValue >= MaxValue ? 1.0f : 0.0f;
		}
		return (InValue - MinValue) / Divisor;
	}

	/**
	 * 对爆炸范围内的Actor进行射线检测
	 *
	 * @param Target			检测的Actor
	 * @param OutHitResult		射线检测结果
	 * @param InActorsToIgnore  忽略检测的Actor
	 */
	UFUNCTION(BlueprintCallable, Category = "Explosion")
	bool CheckLineOfSight(AActor Target, FVector StartPos, FVector EndPos, ECollisionChannel CollisionChannel, EDrawDebugTrace DebugType, FHitResult& OutHitResult, TArray<AActor> InActorsToIgnore, bool bIgnoreSelf = true)
	{
		TArray<AActor> ActorsToIgnore = InActorsToIgnore;
		// 将当前Actor从忽略Actors中排除
		ActorsToIgnore.Remove(Target);

		// 检测ECC_Visibility通道, 那么Actor如果在墙体之后会被挡住
		const bool bHit = System::LineTraceSingle(
			StartPos,
			EndPos,
			NeonAbilitySystem::ConvertToTraceType(CollisionChannel),
			true,
			ActorsToIgnore,
			DebugType,
			OutHitResult,
			bIgnoreSelf);

		if (bHit && OutHitResult.GetActor() == Target)
		{
			return true;
		}

		return false;
	}
// #endregion Explosion & Damage

	/**
	 * 设置目标（Character) mesh的材质值
	 */
	UFUNCTION(BlueprintCallable, Category = "Material")
	void UpdateTargetMaterialParam(const AActor& Target, FName ParamName, float Value)
    {
		if (!IsValid(Target)) return;
		auto Character = Cast<ACharacter>(Target);
		if (!IsValid(Character)) return;
		auto MeshComp = Character.Mesh;
		if (!IsValid(MeshComp)) return;
		int32 MatIndex = MeshComp.GetMaterialIndex(n"MI_MB002_Body");
		
		// for(int32 MatIndex = 0; MatIndex < MeshComp.GetNumMaterials(); ++MatIndex)
		// {
		UMaterialInstanceDynamic DynamicMaterial = Cast<UMaterialInstanceDynamic>(MeshComp.GetMaterial(MatIndex));
		if (!IsValid(DynamicMaterial))
		{
			DynamicMaterial = MeshComp.CreateDynamicMaterialInstance(MatIndex);
		}

		if(IsValid(DynamicMaterial))
		{
			float CurrentValue = DynamicMaterial.GetScalarParameterValue(ParamName);
			if (!Math::IsNearlyEqual(CurrentValue, Value))
			{
				DynamicMaterial.SetScalarParameterValue(ParamName, Value);
			}
		}
		// }
	}
	
	// 找到屏幕准心方向的hit
	FVector FindCrossHairHit(float Distance = 10000.f)
	{
		auto PC = Gameplay::GetPlayerController(0);
		if (IsValid(PC))
		{
			int32 ViewportX = 0, ViewportY = 0;
			PC.GetViewportSize(ViewportX, ViewportY);

			FVector2D CrosshairScreenPosition(ViewportX / 2.f, ViewportY / 2.f);
			FVector WorldLocation;
			FVector WorldDirection;
			if (PC.DeprojectScreenPositionToWorld(CrosshairScreenPosition.X, CrosshairScreenPosition.Y, WorldLocation, WorldDirection))
			{
				FVector Start = WorldLocation;
        		FVector End = Start + (WorldDirection * Distance);

				// System::DrawDebugLine(Start, End, FLinearColor::Blue, 10.0f, 1);

				FHitResult Hit;
				FCollisionQueryParams Params;
				Params.AddIgnoredActor(PC.GetControlledPawn()); 

				if (System::LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_Visibility, Params))
				{
					// System::DrawDebugSphere(Hit.Location, 8.f, 12, FLinearColor::Green, 10.f, 1.0f);
					return Hit.Location;
				}
				return End;
			}
		}
		return FVector::ZeroVector;
	}
	
	int32 GetActiveGameplayEffectStackCount(UAbilitySystemComponent AbilitySystemComponent, FGameplayTagContainer EffectTags)
	{
		if (!AbilitySystemComponent.IsValid_())
			return INVALID_IDX;

		TArray<FActiveGameplayEffectHandle> ActiveGameplayEffectHandles = AbilitySystemComponent.GetActiveEffectsWithAllTags(EffectTags);
		if (!ActiveGameplayEffectHandles.IsEmpty())
		{
			FActiveGameplayEffectHandle ActiveGameplayEffectHandle = ActiveGameplayEffectHandles[0];
			return AbilitySystem::GetActiveGameplayEffectStackCount(ActiveGameplayEffectHandle);
		}
		
		return INVALID_IDX;
	}

	UFUNCTION()
	void HideProjectileMesh(AActor Target, TArray<FName> BoneNames)
    {
        if (!IsValid(Target))
            return;

        auto Character = Cast<ACharacter>(Target);
        if (!IsValid(Character))
            return;

        auto MeshComp = Character.Mesh;
        if (!IsValid(MeshComp))
            return;
        
        for (auto BoneName : BoneNames)
        {
            MeshComp.HideBoneByName(BoneName, EPhysBodyOp::PBO_None);
        }
    } 

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
    ANeonCommandCenter GetActiveCommandCenter(AActor Actor)
	{
		UNeonCommandCenterSubsystem CommandCenterSubsystem = UNeonCommandCenterSubsystem::Get();
        if (!Actor.IsValid_() || !CommandCenterSubsystem.IsValid_())
        {
            return nullptr;
        }

        ANeonCommandCenter CommandCenter = CommandCenterSubsystem.GetActiveCommandCenter(Actor);
        if (!CommandCenter.IsValid_())
        {
            return nullptr;
        }
		return CommandCenter;
	}

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
    ANeonCommandCenter GetActiveCommandCenterFromPS(APlayerState PS)
	{
		UNeonCommandCenterSubsystem CommandCenterSubsystem = UNeonCommandCenterSubsystem::Get();
        if (!PS.IsValid_() || !CommandCenterSubsystem.IsValid_())
        {
            return nullptr;
        }

		ANeonCommandCenter CommandCenter = CommandCenterSubsystem.GetActiveCommandCenter(PS);
        if (!CommandCenter.IsValid_())
        {
            return nullptr;
        }
		return CommandCenter;
	}

	UFUNCTION(BlueprintPure)
	bool IsDataRegistryValid(FDataRegistryId RegistryId)
	{
		FDataRegistryType RegistryType = RegistryId.RegistryType;
		return RegistryType.Name != NAME_None && RegistryId.ItemName != NAME_None;
	}
}
