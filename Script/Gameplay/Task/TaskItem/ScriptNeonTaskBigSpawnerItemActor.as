// 大型生成器
//		可选小生成器，也可以选物品，但不会管这么多，只会把选择的小生成器触发生成和销毁其生成物
//		返回的Actor是大生成器选择的非小生成器，以及选择的小生成器生成的生成物
UCLASS()
class AScriptNeonTaskBigSpawnerItemActor : ANeonTaskContainerActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent DefaultSceneRoot;

	UPROPERTY(Category = "任务|大生成器", DisplayName = "是否覆盖小生成器参数")
	bool bIsCover = true;

	UPROPERTY(Meta = (EditCondition = "bIsCover"), Category = "任务|大生成器", DisplayName = "覆盖生成器生成类")
    TSubclassOf<ANeonTaskItemActorBase> SpawnClass;

	UPROPERTY(Meta = (EditCondition = "bIsCover"), Category = "任务|大生成器", DisplayName = "覆盖生成器生成物ID")
	int32 SpawnedActorId;


	UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
		Log(n"LogStateTree", "AScriptNeonTaskBigSpawnerItemActor::OnStateChanged");
		switch(GetTaskItemState())
		{
			case ETaskItemState::State1:
				OnInitInternal();
				break;
			case ETaskItemState::State2:
				OnSpawnInternal();
				break;
			case ETaskItemState::State3:
				OnDestroyInternal();
				break;
			default :
				Warning(n"LogStateTree", "AScriptNeonTaskBigSpawnerItemActor::OnStateChanged : unknown state!");
				break;
		}
	}

	void OnInitInternal()
	{
		if (!Neon::IsDedicatedServerOrStandalone(this))
		{
			return;
		}

		for (auto It : GetAllTaskItemActorSafe())
		{
			It.SetOwnerSpawnerActorId(GetActorLocationId());
		}

		if (bIsCover)
		{
			for (auto It : GetAllSpawnerSafe())
			{
				It.SpawnClass = SpawnClass;
				It.SpawnedActorId = SpawnedActorId;
			}
		}
	}

	void OnSpawnInternal()
	{
		if (!Neon::IsDedicatedServerOrStandalone(this))
		{
			return;
		}

		for (auto It : GetAllSpawnerSafe())
		{
			It.SetTaskItemState(ETaskItemState::State2);
		}
	}

	void OnDestroyInternal()
	{
		if (!Neon::IsDedicatedServerOrStandalone(this))
		{
			return;
		}

		for (auto It : GetAllSpawnerSafe())
		{
			It.SetTaskItemState(ETaskItemState::State3);
		}
	}

	// 获取所有生成器
	TArray<AScriptNeonTaskSpawnerItemActor> GetAllSpawnerSafe()
	{
		TArray<AScriptNeonTaskSpawnerItemActor> OutData;
		for (auto It : SpawnerBox)
		{
			auto Spawner = Cast<AScriptNeonTaskSpawnerItemActor>(It.Get());
			if (IsValid(Spawner))
			{
				OutData.Add(Spawner);
			}
		}

		return OutData;
	}

	// 获取所有任务物件
	// 		若为生成器，则获取其生成物
	//		若为任务物件，直接获取
	TArray<ANeonTaskItemActorBase> GetAllTaskItemActorSafe()
	{
		TArray<ANeonTaskItemActorBase> OutData;
		for (auto It : SpawnerBox)
		{
			if (!It.IsValid())
			{
				continue;
			}

			if (It.Get().IsA(AScriptNeonTaskSpawnerItemActor))
			{
				auto Spawner = Cast<AScriptNeonTaskSpawnerItemActor>(It.Get());
				if (IsValid(Spawner.SpawnedActor))
				{
					OutData.Add(Spawner.SpawnedActor);
				}
				continue;
			}

			OutData.Add(It.Get());
		}

		return OutData;
	}
}