

// MBBoss001 激光扩散
UCLASS(meta = (DisplayName = "MBBoss001激光扩散"))
class UScriptGameplayAbility_Boss001LaserDiffuse_AS : UNeonAIAbilityMontageBase
{

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "远程技能资源")
	TSubclassOf<AScriptNeonAISkill_Laser_AS> RangeSkill;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "收到喷射激光的EventTag")
	FGameplayTagContainer StartLaserSectionTag;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光总数量")
	int32 TotaLaserNum = 12;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光转动固定角度")
	float RotateAngle = 10.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光地面的起点离中心的距离2D")
	float LaserStartDist = 500.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "激光地面的终点离中心的距离2D")
	float LaserEndDist = 2500.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "地面碰撞类型")
	TArray<EObjectTypeQuery> ObjectTypes;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "是否开启射线检测 描绘激光正确方向")
	EDrawDebugTrace DebugType = EDrawDebugTrace::None;

	UPROPERTY()
	ANeonAICharacter Owner = nullptr;

	// 远程技能的实体
	UPROPERTY()
	TMap<FName, FLaserPool> RangeSkillEntitys;

	UPROPERTY()
	UNeonAIMBBoss001Component BossComponent = nullptr;

	TMap<FName, FPartInfo> EyesRanges;

	float CurRotateAngle = .0f;

	UScriptGameplayAbility_Boss001LaserDiffuse_AS()
	{
	}

	UFUNCTION()
	void OnPartStateChange(FName PartName, bool State)
	{
		if (!State)
		{
			FLaserPool LaserPool;
			if (RangeSkillEntitys.Find(PartName, LaserPool))
			{
				for (auto& Ele : LaserPool.LaserPool)
				{
					if (IsValid(Ele))
					{
						Ele.DestroyActor();
					}
				}
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	void ActivateAbility()
	{
		AActor AbilityActor = GetAvatarActorFromActorInfo();
		if (!IsValid(AbilityActor))
		{
			return;
		}
		ANeonAICharacter AbilityCharacter = Cast<ANeonAICharacter>(AbilityActor);

		if (!IsValid(AbilityCharacter))
		{
			return;
		}

		Owner = AbilityCharacter;
		BossComponent = Owner.GetComponentByClass(UNeonAIMBBoss001Component);
		if (!IsValid(BossComponent))
		{
			EndAbility();
			return;
		}
		EyesRanges = BossComponent.GetAllEyesInfo();
		BossComponent.PartStateChangeDelegate.AddUFunction(this, FName("OnPartStateChange"));
		RangeSkillEntitys.Reset();
		CurRotateAngle = .0f;
	}

	UFUNCTION(BlueprintOverride)
	void OnReceivedGameplayEvent(FGameplayTag EventTag, FGameplayEventData EventData)
	{
		if (!Owner.HasAuthority())
		{
			return;
		}

		if (StartLaserSectionTag.HasTag(EventTag))
		{
			FVector FootLocation = Neon::GetTargetFootLocation(Owner);
			// 动态分配每个眼睛的角度

			float BaseYaw = Owner.GetActorRotation().Yaw + CurRotateAngle;
			CurRotateAngle += RotateAngle;

			float DeltaYaw = 360.0f / TotaLaserNum;

			for (int32 Index = 0; Index < TotaLaserNum; ++Index)
			{
				float RelativeYaw = Index * DeltaYaw;
				FName PartName;
				FName AttackSocket;
				// 计算分配的眼睛
				for (auto& Ele : EyesRanges)
				{
					if (Ele.GetValue().StartYaw > Ele.GetValue().EndYaw)
					{
						if ((RelativeYaw >= Ele.GetValue().StartYaw && RelativeYaw <= 360.0f) || (RelativeYaw >= .0f && RelativeYaw <= Ele.GetValue().EndYaw))
						{
							PartName = Ele.GetKey();
							AttackSocket = Ele.GetValue().PartCenterSocket;
							break;
						}
					}
					else
					{
						if (RelativeYaw >= Ele.GetValue().StartYaw && RelativeYaw <= Ele.GetValue().EndYaw)
						{
							// 在此范围内
							PartName = Ele.GetKey();
							AttackSocket = Ele.GetValue().PartCenterSocket;
							break;
						}
					}
				}

				if (PartName.IsNone() || AttackSocket.IsNone())
				{
					// 配置有问题
					continue;
				}
				if (BossComponent.GetPartIsValid(PartName))
				{
					// 眼睛能用
					float WorldYaw = BaseYaw + RelativeYaw;
					if (WorldYaw > 360.0f)
					{
						WorldYaw = WorldYaw - 360.0f;
					}

					AScriptNeonAISkill_Laser_AS RangeSkillEntity = SpawnActor(RangeSkill, FVector(), FRotator());
					if (!IsValid(RangeSkillEntity))
					{
						return;
					}

					FVector SocketLocation = Owner.Mesh.GetSocketLocation(AttackSocket);
					RangeSkillEntity.SetActorLocation(SocketLocation);

					FRotator Temp = FRotator(.0f, WorldYaw, .0f);

					FVector FocusStart = FootLocation + Temp.Vector() * LaserStartDist;
					FVector FocusEnd = FootLocation + Temp.Vector() * LaserEndDist;

					RangeSkillEntity.InitData(Owner, GetTargetActor(), FocusStart, FocusEnd);

					FLaserPool& Pool = RangeSkillEntitys.FindOrAdd(PartName);
					Pool.LaserPool.Add(RangeSkillEntity);
				}
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	void OnEndAbility(bool bWasCancelled)
	{
		EndTick();
		BossComponent.PartStateChangeDelegate.Unbind(this, FName("OnPartStateChange"));
	}
};