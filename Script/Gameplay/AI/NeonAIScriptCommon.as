
namespace Contrast
{
	UENUM()
	enum EContrastOperator
	{
		Equal UMETA(DisplayName = "=="),
		NotEqual UMETA(DisplayName = "!="),
		MoreThan UMETA(DisplayName = ">"),
		MoreThanOrEqual UMETA(DisplayName = ">="),
		LessThan UMETA(DisplayName = "<"),
		LessThanOrEqual UMETA(DisplayName = "<="),

	}

	bool GetContrastInfo(float Original, float ContrastValue, EContrastOperator Operator)
	{
		switch (Operator)
		{
			case EContrastOperator::Equal:
				return Original == ContrastValue;

			case EContrastOperator::NotEqual:
				return Original != ContrastValue;

			case EContrastOperator::MoreThan:
				return Original > ContrastValue;

			case EContrastOperator::MoreThanOrEqual:
				return Original >= ContrastValue;

			case EContrastOperator::LessThan:
				return Original < ContrastValue;

			case EContrastOperator::LessThanOrEqual:
				return Original <= ContrastValue;
		}
	}
};

// AI怪物地图信息
// struct FNeonAIMonsterMapInfo
// {
// 	FGameplayTag AIType;

// 	FVector Location;
// }

// // 收集所有怪物的地图信息
// mixin TArray<FNeonAIMonsterMapInfo>
// CollectSpawnedMonsterMapInfos(UNeonAISpawnSubsystem SpawnSubsystem)
// {
// 	const auto& EntityMap = SpawnSubsystem.GetSpawnedEntityMap();
// 	TArray<FNeonAIMonsterMapInfo> MonsterMapInfos;
// 	MonsterMapInfos.Reserve(EntityMap.Num());

// 	for (const auto& Pair : EntityMap)
// 	{
// 		const auto& EntityInfo = Pair.GetValue();
// 		FNeonAIMonsterMapInfo MapInfo;
// 		MapInfo.AIType = EntityInfo.AIType;
// 		MapInfo.Location = EntityInfo.Location;
// 		MonsterMapInfos.Add(MapInfo);
// 	}
// 	return MonsterMapInfos;
// }
// // 怪物地图信息使用示例：
// // UNeonAISpawnSubsystem SpawnSubsystem = UNeonAISpawnSubsystem::Get();
// // if (IsValid(SpawnSubsystem))
// // {
// //     auto MonsterMapInfos = SpawnSubsystem.CollectSpawnedMonsterMapInfos();
// //     for (const auto& MapInfo : MonsterMapInfos)
// //     {
// //         FGameplayTag AIType = MapInfo.AIType;
// //         FVector AILocation = MapInfo.Location;
// //     }
// // }

struct FNeonAIInvasionTriggerInfo
{
	AActor TriggerActor = nullptr;
	FTransform TriggerTransform = FTransform::Identity;
}

mixin bool
IsValid(FNeonAIInvasionTriggerInfo TriggerInfo)
{
	return IsValid(TriggerInfo.TriggerActor) || (TriggerInfo.TriggerTransform.IsValid());
}

struct FNeonAIInvasionInstigatorInfo
{
	AActor InstigatorActor = nullptr;
	FTransform InstigatorTransform = FTransform::Identity;
}

mixin bool
IsValid(FNeonAIInvasionInstigatorInfo InstigatorInfo)
{
	return IsValid(InstigatorInfo.InstigatorActor) || (InstigatorInfo.InstigatorTransform.IsValid());
}

namespace NeonAIScriptCommon
{

	// 触发AI入侵事件: InvasionEvent 入侵事件标签 TriggerInfo 触发者信息 InstigatorInfo Instigator 发起者信息 Magnitude 事件强度
	bool TriggerInvasionEvent(UWorld World, FGameplayTag InvasionEvent, FNeonAIInvasionTriggerInfo TriggerInfo, FNeonAIInvasionInstigatorInfo InstigatorInfo, float Magnitude)
	{
		if (!IsValid(World) || World.GetNetMode() == ENetMode::NM_Client)
		{
			Warning(f"TriggerInvasionEvent World is invalid or net mode is client");
			return false;
		}

		if (!TriggerInfo.IsValid() || !InstigatorInfo.IsValid())
		{
			Warning(f"TriggerInvasionEvent TriggerInfo or InstigatorInfo is invalid");
			return false;
		}

		FNeonAIInvasionEventData EventData;
		EventData.EventTag = InvasionEvent;
		EventData.Trigger = TriggerInfo.TriggerActor;
		EventData.Instigator = InstigatorInfo.InstigatorActor;
		EventData.Magnitude = Magnitude;
		EventData.TriggerTransform = TriggerInfo.TriggerTransform;
		EventData.InstigatorTransform = InstigatorInfo.InstigatorTransform;
		EventData.StartTime = World.GetTimeSeconds();
		UGameplayMessageSubsystem GameplayMessageSubsystem = UGameplayMessageSubsystem::Get();
		if (IsValid(GameplayMessageSubsystem))
		{
			GameplayMessageSubsystem.BroadcastMessage(EventData.EventTag, EventData);
			return true;
		}
		Log(f"TriggerInvasionEvent Failed");
		return false;
	}

	FString GetGameplayTagsDebugString(FGameplayTagContainer Tags)
	{
		FString TagsString = "";
		int32 TagNum = Tags.Num();
		TagsString += f"TagNum: {TagNum}, Tags: ";
		for (int i = 0; i < TagNum; i++)
		{
			TagsString += Tags.GameplayTags[i].ToString();
			if (i < TagNum - 1)
			{
				TagsString += ", ";
			}
		}
		return TagsString;
	}

	UNiagaraComponent SpawnNiagaraSystem(
		AActor MyTarget,
		UNiagaraSystem Template,
		FName SocketName,
		FVector LocationOffset = FVector::ZeroVector,
		FRotator RotationOffset = FRotator::ZeroRotator,
		FVector Scale = FVector::OneVector,
		bool bAutoDestroy = true,
		bool bAttachToSocket = true,
		EAttachLocation AttachRule = EAttachLocation::KeepWorldPosition,
		bool bKeepLocationAbsolute = false,
		bool bKeepRotationAbsolute = false)
	{
		ACharacter TargetCharacter = Cast<ACharacter>(MyTarget);
		if (!IsValid(TargetCharacter))
		{
			return nullptr;
		}

		UWorld World = TargetCharacter.GetWorld();
		ENetMode NetMode = World.GetNetMode();
		if (!IsValid(World) || NetMode == ENetMode::NM_DedicatedServer)
		{
			return nullptr;
		}

		if (!IsValid(Template))
		{
			return nullptr;
		}

		Log(f"NeonAIScriptCommon SpawnNiagaraSystem, NetMode: {NetMode}");

		auto AttachComponent = TargetCharacter.Mesh;
		if (!IsValid(AttachComponent))
		{
			return nullptr;
		}

		if (SocketName.IsNone())
		{
			Error(f"NeonAIScriptCommon AttachSocketName is None.");
			return nullptr;
		}

		FVector SpawnLocation = AttachComponent.GetSocketLocation(SocketName);
		SpawnLocation += LocationOffset;

		// 默认特效为Z轴正方向
		FRotator SpawnRotation;
		SpawnRotation += RotationOffset;

		UNiagaraComponent SpawnedNiagaraSystem = nullptr;

		if (bAttachToSocket)
		{
			SpawnedNiagaraSystem = Niagara::SpawnSystemAttached(
				Template,
				AttachComponent,
				SocketName,
				SpawnLocation,
				SpawnRotation,
				EAttachLocation::KeepWorldPosition,
				bAutoDestroy);

			if (bKeepLocationAbsolute)
			{
				SpawnedNiagaraSystem.SetRelativeLocation(SpawnLocation);
			}

			if (bKeepRotationAbsolute)
			{
				SpawnedNiagaraSystem.SetRelativeRotation(SpawnRotation);
			}
			SpawnedNiagaraSystem.SetAbsolute(bKeepLocationAbsolute, bKeepRotationAbsolute);
		}
		else
		{
			SpawnedNiagaraSystem = Niagara::SpawnSystemAtLocation(
				Template,
				SpawnLocation,
				SpawnRotation,
				Scale,
				bAutoDestroy);
		}

		if (IsValid(SpawnedNiagaraSystem))
		{
			Log(f"NeonAIScriptCommon SpawnNiagaraSystem, result: {SpawnedNiagaraSystem.GetName()}");
		}
		else
		{
			Warning(f"NeonAIScriptCommon SpawnNiagaraSystem, result is null, template: {Template.GetName()}");
		}

		return SpawnedNiagaraSystem;
	}

	// 收集对当前 SpawnType 生效的剔除点
	TArray<ANeonAIPoint_SpawnExclude> CollectSpawnExcludePoints(UObject WorldContextObject, ENeonAISpawnType SpawnType, FVector SearchLocation = FVector::ZeroVector, float SearchRange = -1.f)
	{
		TArray<ANeonAIPoint_SpawnExclude> Result;
		if (!IsValid(WorldContextObject))
		{
			return Result;
		}

		auto _World = FAngelscriptGameThreadScopeWorldContext(WorldContextObject);
		UNeonAIPointSubsystem PointSubsystem = UNeonAIPointSubsystem::Get();
		if (!IsValid(PointSubsystem))
		{
			return Result;
		}

		TArray<ANeonAIPointBase> AllPoints = PointSubsystem.FindPoints(SearchLocation, SearchRange, ANeonAIPoint_SpawnExclude);
		for (auto& Point : AllPoints)
		{
			ANeonAIPoint_SpawnExclude ExcludePoint = Cast<ANeonAIPoint_SpawnExclude>(Point);
			if (IsValid(ExcludePoint) && ExcludePoint.ExcludeSpawnTypes.Contains(SpawnType))
			{
				Result.Add(ExcludePoint);
			}
		}

		return Result;
	}

	// 判断位置是否落在任意剔除点范围内
	bool IsLocationInSpawnExcludePoints(const FVector& Location, const TArray<ANeonAIPoint_SpawnExclude>& ExcludePoints, ANeonAIPoint_SpawnExclude& OutPoint)
	{
		if (ExcludePoints.IsEmpty())
		{
			return false;
		}

		for (ANeonAIPoint_SpawnExclude ExcludePoint : ExcludePoints)
		{
			if (!IsValid(ExcludePoint))
			{
				continue;
			}

			float Radius = ExcludePoint.GetExcludeRadius();
			if (Radius <= 0.f)
			{
				continue;
			}

			const float DistSq = (Location - ExcludePoint.GetActorLocation()).SizeSquared2D();
			if (DistSq <= Radius * Radius)
			{
				OutPoint = ExcludePoint;
				return true;
			}
		}
		return false;
	}

	//获取 热区
	TArray<ANeonAIPoint_HeatArea> CollectHeatAreaPoints(UObject WorldContextObject)
	{
		TArray<ANeonAIPoint_HeatArea> Result;
		if (!IsValid(WorldContextObject))
		{
			return Result;
		}

		auto _World = FAngelscriptGameThreadScopeWorldContext(WorldContextObject);
		UNeonAIPointSubsystem PointSubsystem = UNeonAIPointSubsystem::Get();
		if (!IsValid(PointSubsystem))
		{
			return Result;
		}

		TArray<ANeonAIPointBase> AllPoints = PointSubsystem.FindPoints(FVector::ZeroVector, -1.0f, ANeonAIPoint_HeatArea);
		for (auto& Point : AllPoints)
		{
			ANeonAIPoint_HeatArea ExcludePoint = Cast<ANeonAIPoint_HeatArea>(Point);
			if (IsValid(ExcludePoint))
			{
				Result.Add(ExcludePoint);
			}
		}

		return Result;
	}

	// 判断位置是否在热区内
	bool IsLocationInHeatAreaPoints(const FVector& Location, const TArray<ANeonAIPoint_HeatArea>& HeatAreaPoints, ANeonAIPoint_HeatArea& OutPoint)
	{
		if (HeatAreaPoints.IsEmpty())
		{
			return false;
		}

		for (ANeonAIPoint_HeatArea ExcludePoint : HeatAreaPoints)
		{
			if (!IsValid(ExcludePoint))
			{
				continue;
			}

			if (!ExcludePoint.IsHeatAreaValid())
			{
				continue;
			}

			float Radius = ExcludePoint.GetAreaRadius();
			if (Radius <= 0.f)
			{
				continue;
			}

			const float DistSq = (Location - ExcludePoint.GetActorLocation()).SizeSquared2D();
			if (DistSq <= Radius * Radius)
			{
				OutPoint = ExcludePoint;
				return true;
			}
		}
		return false;
	}
}