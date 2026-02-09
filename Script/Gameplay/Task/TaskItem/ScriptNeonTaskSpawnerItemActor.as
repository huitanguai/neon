UCLASS()
class AScriptNeonTaskSpawnerItemActor : ANeonTaskItemActorBase
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent DefaultSceneRoot;

	UPROPERTY(Category = "任务|生成器")
    TSubclassOf<ANeonTaskItemActorBase> SpawnClass;

	UPROPERTY(Category = "任务|生成器")
	int32 SpawnedActorId;

	ANeonTaskItemActorBase SpawnedActor;

	TArray<FGameplayMessageListenerHandle> HandleList;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Log(n"LogStateTree", "AScriptNeonTaskSpawnerItemActor::BeginPlay");
		HandleList.Add(UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Item_BeginPlay,this,n"OnActorBeginPlay",FTaskMessageStruct()));
	}

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		Log(n"LogStateTree", "AScriptNeonTaskSpawnerItemActor::EndPlay");
		for (auto It : HandleList)
		{
			UGameplayMessageSubsystem::Get().UnregisterListener(It);
		}
	}

	UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
		Log(n"LogStateTree", "AScriptNeonTaskSpawnerItemActor::OnStateChanged");
		switch(GetTaskItemState())
		{
			case ETaskItemState::State1:
				SpawnedActor = nullptr;
				break;
			case ETaskItemState::State2:
				if (Neon::IsDedicatedServerOrStandalone(this))
				{
					HandleActorSpawnInternal();
				}
				else
				{
					if (!IsValid(SpawnedActor))
					{
						float32 OutDis;
						SpawnedActor = Cast<ANeonTaskItemActorBase>(TaskUtil_ST::GetNearestLocationActor(GetActorLocation(), SpawnedActorId, OutDis));
					}
				}
				break;
			case ETaskItemState::State3:
				if (Neon::IsDedicatedServerOrStandalone(this))
				{
					HandleActorDestroyInternal();
				}
				else
				{
					SpawnedActor = nullptr;
				}
				break;
			default :
				Warning(n"LogStateTree", "AScriptNeonTaskSpawnerItemActor::OnStateChanged : unknown state!");
				break;
		}
	}

	void HandleActorSpawnInternal()
	{
		Log(n"LogStateTree", "AScriptNeonTaskSpawnerItemActor::OnActorSpawnInternal");
		if (!SpawnClass.IsValid())
		{
			Warning(n"LogStateTree", "AScriptNeonTaskSpawnerItemActor::OnActorSpawn : if (!SpawnClass.IsValid())");
			return;
		}

		if (IsValid(SpawnedActor))
		{
			Warning(n"LogStateTree", "AScriptNeonTaskSpawnerItemActor::OnActorSpawn : if (IsValid(SpawnedActor))");
			return;
		}

		SpawnedActor = SpawnActor(SpawnClass, GetActorLocation(), GetActorRotation());
		SpawnedActor.ResetLocationId(SpawnedActorId);
		SpawnedActor.SetOwnerSpawnerActorId(GetActorLocationId());
		SpawnedActor.OnDestroyed.AddUFunction(this, n"OnActorDestroy");
	}

	void HandleActorDestroyInternal()
	{
		Log(n"LogStateTree", "AScriptNeonTaskSpawnerItemActor::OnActorDestroyInternal");
		if (!IsValid(SpawnedActor))
		{
			return;
		}

		SpawnedActor.DestroyActor();	
	}

	UFUNCTION()
	void OnActorDestroy(AActor DestroyedActor)
	{
		SpawnedActor = nullptr;
		//SetTaskItemState(ETaskItemState::State3);
	}

	UFUNCTION()
	void OnActorBeginPlay(FGameplayTag GameTag, FTaskMessageStruct Msg)
	{
		if (GetTaskItemState() != ETaskItemState::State2)
		{
			return;
		}

		if (Msg.ItemActorId != SpawnedActorId)
		{
			return;
		}

		if (IsValid(SpawnedActor))
		{
			return;
		}

		float32 OutDis = 0.f;
		auto Actor = TaskUtil_ST::GetNearestLocationActor(GetActorLocation(), SpawnedActorId, OutDis);
		if (OutDis > 1.f || !IsValid(Actor))
		{
			return;
		}
		SpawnedActor = Cast<ANeonTaskItemActorBase>(Actor);
	}
}