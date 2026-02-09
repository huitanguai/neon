#include "AI/NeonAICommon.h"

#include "AIController.h"
#include "DrawDebugHelpers.h"
#include "NeonAISettings.h"
#include "AbilitySystem/Abilities/AI/NeonAIAbilitySettings.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Character/LyraCharacter.h"
#include "Character/NeonAICharacter.h"
#include "Character/NeonAIController.h"
#include "Component/NeonAIHatredComponent.h"
#include "Component/NeonAIInteractionTargetComponent.h"
#include "Component/NeonAIPerceptionComponent.h"
#include "StateManage/NeonAIStateManageComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Player/LyraPlayerController.h"
#include "Tools/NeonLogSetting.h"

const FNeonAIHandle FNeonAIHandle::InvalidHandle = FNeonAIHandle();

// TODO: 优化GetComponentByClass
UNeonAIInteractionTargetComponent* UE::NeonAI::GetInteractionTargetComponent(const AActor* Actor)
{
	if (const AController* Controller = Cast<AController>(Actor))
	{
		if (const APawn* Pawn = Controller->GetPawn())
		{
			return Cast<UNeonAIInteractionTargetComponent>(Pawn->GetComponentByClass(UNeonAIInteractionTargetComponent::StaticClass()));
		}
	}
	else if (const ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor))
	{
		return LyraCharacter->GetAIInteractionTargetComponent();
	}
	else if (IsValid(Actor))
	{
		return Cast<UNeonAIInteractionTargetComponent>(Actor->GetComponentByClass(UNeonAIInteractionTargetComponent::StaticClass()));
	}
	return nullptr;
}

UNeonAIPerceptionComponent* UE::NeonAI::GetPerceptionComponent(AActor* Actor)
{
	if (AAIController* AIController = Cast<AAIController>(Actor))
	{
		return Cast<UNeonAIPerceptionComponent>(AIController->GetAIPerceptionComponent());
	}
	else if (const AController* Controller = Cast<AController>(Actor))
	{
		return Cast<UNeonAIPerceptionComponent>(Controller->GetComponentByClass(UNeonAIPerceptionComponent::StaticClass()));
	}
	else if (const APawn* Pawn = Cast<APawn>(Actor))
	{
		if (AController* PawnController = Pawn->GetController())
		{
			return Cast<UNeonAIPerceptionComponent>(PawnController->GetComponentByClass(UNeonAIPerceptionComponent::StaticClass()));
		}
	}
	return nullptr;
}

UNeonAIHatredComponent* UE::NeonAI::GetHatredComponent(const AActor* Actor)
{
	if (IsValid(Actor))
	{
		if (const AAIController* AIController = Cast<AAIController>(Actor))
		{
			return AIController->GetComponentByClass<UNeonAIHatredComponent>();
		}
		else if (const APawn* Pawn = Cast<APawn>(Actor))
		{
			if (AAIController* PawnController = Cast<AAIController>(Pawn->GetController()))
			{
				return PawnController->GetComponentByClass<UNeonAIHatredComponent>();
			}
		}
	}
	return nullptr;
}

UNeonAIStateManageComponent* UE::NeonAI::GetStateManageComponent(const AActor* Actor)
{
	if (IsValid(Actor))
	{
		if (const ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Actor))
		{
			return AICharacter->GetAIStateManageComponent();
		}
		else if (const AAIController* AIController = Cast<AAIController>(Actor))
		{
			if (APawn* Pawn = AIController->GetPawn())
			{
				return Pawn->GetComponentByClass<UNeonAIStateManageComponent>();
			}
		}
		else
		{
			return Actor->GetComponentByClass<UNeonAIStateManageComponent>();
		}
	}
	return nullptr;
}

UBrainComponent* UE::NeonAI::GetBrainComponent(const AActor* Actor)
{
	if (IsValid(Actor))
	{
		if (const AAIController* AIController = Cast<AAIController>(Actor))
		{
			return AIController->GetBrainComponent();
		}
		else if (const APawn* Pawn = Cast<APawn>(Actor))
		{
			if (AAIController* PawnController = Cast<AAIController>(Pawn->GetController()))
			{
				return PawnController->GetComponentByClass<UBrainComponent>();
			}
		}
	}
	return nullptr;
}

ANeonAIController* UE::NeonAI::GetNeonAIController(const AActor* Actor)
{
	if (IsValid(Actor))
	{
		if (const ANeonAIController* Controller = Cast<ANeonAIController>(Actor))
		{
			return const_cast<ANeonAIController*>(Controller);
		}
		else if (const APawn* Pawn = Cast<APawn>(Actor))
		{
			return Cast<ANeonAIController>(Pawn->GetController());
		}
	}
	return nullptr;
}

ULyraAbilitySystemComponent* UE::NeonAI::GetLyraAbilitySystemComponent(AActor* Actor)
{
	if (IsValid(Actor))
	{
		if (ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor))
		{
			return LyraCharacter->GetLyraAbilitySystemComponent();
		}
		else if (ALyraPlayerController* PlayerController = Cast<ALyraPlayerController>(Actor))
		{
			return PlayerController->GetLyraAbilitySystemComponent();
		}
		else
		{
			IAbilitySystemInterface* AbilitySystemInterface = Cast<IAbilitySystemInterface>(Actor);
			if (AbilitySystemInterface)
			{
				return Cast<::ULyraAbilitySystemComponent>(AbilitySystemInterface->GetAbilitySystemComponent());
			}
		}
	}
	return nullptr;
}

float UE::NeonAI::GetZOffsetBetweenTwoActor(const AActor* ActorA, const AActor* ActorB)
{
	if (!ActorA || !ActorB || ActorA == ActorB)
	{
		return 0.f;
	}
	const ACharacter* CharacterA = Cast<ACharacter>(ActorA);
	const ACharacter* CharacterB = Cast<ACharacter>(ActorB);
	if (CharacterA && CharacterB)
	{
		if (const UCapsuleComponent* CapsuleA = Cast<UCapsuleComponent>(CharacterA->GetCapsuleComponent()))
		{
			if (const UCapsuleComponent* CapsuleB = Cast<UCapsuleComponent>(CharacterB->GetCapsuleComponent()))
			{
				return FMath::Abs(CapsuleA->GetScaledCapsuleHalfHeight() - CapsuleB->GetScaledCapsuleHalfHeight());
			}
		}
	}
	
	if (const UCapsuleComponent* CapsuleA = Cast<UCapsuleComponent>(ActorA->GetComponentByClass(UCapsuleComponent::StaticClass())))
	{
		if (const UCapsuleComponent* CapsuleB = Cast<UCapsuleComponent>(ActorB->GetComponentByClass(UCapsuleComponent::StaticClass())))
		{
			return FMath::Abs(CapsuleA->GetScaledCapsuleHalfHeight() - CapsuleB->GetScaledCapsuleHalfHeight());
		}
	}

	return FMath::Abs(ActorA->GetSimpleCollisionHalfHeight() - ActorB->GetSimpleCollisionHalfHeight());
}

FGameplayTagContainer UE::NeonAI::CombineObservedEventTags(int32 ObservedTypes)
{
	FGameplayTagContainer CombinedTags;
	ENeonAIAbilityEventType ObservedEventTypes = static_cast<ENeonAIAbilityEventType>(ObservedTypes);
	if (EnumHasAllFlags(ObservedEventTypes, ENeonAIAbilityEventType::Injured))
	{
		CombinedTags.AppendTags(UNeonAIAbilitySettings::Get()->InjuredEventTags);
	}
	if (EnumHasAnyFlags(ObservedEventTypes, ENeonAIAbilityEventType::AttackHit))
	{
		CombinedTags.AppendTags(UNeonAIAbilitySettings::Get()->AttackHitEventTags);
	}
	if (EnumHasAnyFlags(ObservedEventTypes, ENeonAIAbilityEventType::AttackStart))
	{
		CombinedTags.AppendTags(UNeonAIAbilitySettings::Get()->AttackStartEventTags);
	}
	return CombinedTags;
}

FGameplayTag UE::NeonAI::GetGameplayTagAtDepth(const FGameplayTag& OriginalTag, int32 DesiredDepth)
{
	// 1. 基本有效性检查
	if (DesiredDepth <= 0)
	{
		// NEON_UE_LOG(this, LogNeonAI, Warning, TEXT("GetGameplayTagAtDepth: DesiredDepth (%d) must be positive."), DesiredDepth);
		return FGameplayTag(); // 深度必须是正数
	}

	if (!OriginalTag.IsValid())
	{
		// NEON_UE_LOG(this, LogNeonAI, Warning, TEXT("GetGameplayTagAtDepth: OriginalTag is invalid."));
		return FGameplayTag(); // 原始 Tag 无效
	}

	// 2. 将 Tag 转换为字符串
	const FString TagString = OriginalTag.ToString();

	// GameplayTag::IsValid() 对于一个空的 FName 构造的 Tag 也会返回 true，但其 ToString() 可能是 "None" 或空
	// 我们需要处理这种情况
	if (TagString.IsEmpty() || TagString.Equals(TEXT("None"), ESearchCase::IgnoreCase))
	{
		return FGameplayTag();
	}

	// 3. 按 '.' 分割字符串
	TArray<FString> Components;
	TagString.ParseIntoArray(Components, TEXT("."), true); // true: 保留空字符串（尽管 GameplayTag 通常不应该有）

	if (Components.Num() == 0)
	{
		// NEON_UE_LOG(this, LogNeonAI, Warning, TEXT("GetGameplayTagAtDepth: Failed to parse components from tag string '%s'."), *TagString);
		return FGameplayTag(); // 分割后没有组件，不应该发生
	}

	// 4. 处理深度
	// 如果 Tag 的实际深度小于或等于期望的深度，直接返回原始 Tag
	// 例如：Tag 是 "AI.Behavior"，期望深度是 3，则返回 "AI.Behavior"
	// 例如：Tag 是 "AI.Behavior"，期望深度是 2，则返回 "AI.Behavior"
	if (Components.Num() <= DesiredDepth)
	{
		return OriginalTag;
	}

	// 否则，我们需要截断到指定的深度
	// 例如：Tag 是 "AI.Behavior.Search.X"，期望深度是 3
	// Components 会是 ["AI", "Behavior", "Search", "X"]
	// 我们需要前 DesiredDepth (3) 个组件: ["AI", "Behavior", "Search"]
	Components.SetNum(DesiredDepth); // 直接截断数组到指定数量的元素

	// 5. 重新组合成新的 Tag 字符串
	const FString ResultTagString = FString::Join(Components, TEXT("."));

	// 6. 从字符串创建新的 GameplayTag
	// 第二个参数 bErrorIfNotFound: 如果为 true 且该 Tag 不在 Tag 字典中，会打印错误。
	// 通常我们希望动态创建的 Tag 能够被添加，所以设为 false。
	return FGameplayTag::RequestGameplayTag(FName(*ResultTagString), false);
}

EInputDirection UE::NeonAI::CalculateInputDirection(const FVector& A, const FVector& B, float* const OutAngle /*= nullptr*/)
{
	FVector NormalizedA = A.GetSafeNormal();
	FVector NormalizedB = B.GetSafeNormal();

	// 计算 A 到 B 的夹角（弧度）
	float AngleRad = FMath::Acos(FVector::DotProduct(NormalizedA, NormalizedB));
	float AngleDeg = FMath::RadiansToDegrees(AngleRad);

	// 计算旋转方向（顺时针/逆时针）
	float CrossZ = NormalizedA.X * NormalizedB.Y - NormalizedA.Y * NormalizedB.X;
	bool bClockwise = (CrossZ < 0);

	// 计算八方向
	float Angle360 = bClockwise ? -AngleDeg : AngleDeg;
	if (OutAngle)
	{
		*OutAngle = Angle360;
	}
	EInputDirection RotationDir;

	if (Angle360 > -22.5f && Angle360 <= 22.5f)
		RotationDir = EInputDirection::Forward;
	else if (Angle360 > 22.5f && Angle360 <= 67.5f)
		RotationDir = EInputDirection::ForwardRight;
	else if (Angle360 > 67.5f && Angle360 <= 112.5f)
		RotationDir = EInputDirection::Right;
	else if (Angle360 > 112.5f && Angle360 <= 157.5f)
		RotationDir = EInputDirection::BackwardRight;
	else if (Angle360 > 157.5f || Angle360 <= -157.5f)
		RotationDir = EInputDirection::Backward;
	else if (Angle360 > -157.5f && Angle360 <= -112.5f)
		RotationDir = EInputDirection::BackwardLeft;
	else if (Angle360 > -112.5f && Angle360 <= -67.5f)
		RotationDir = EInputDirection::Left;
	else
		RotationDir = EInputDirection::ForwardLeft;
	return RotationDir;
}

#pragma region [Grid]

void FNeonHierarchicalGrid2D::Initialize(float BaseCellSize, int32 NumLevels, float LevelScaleFactor)
{
	if (BaseCellSize <= 0 || NumLevels <= 0 || LevelScaleFactor <= 1)
	{
		NEON_UE_LOG(nullptr, LogNeonAI, Error, TEXT("FNeonHierarchicalGrid2D::Initialize: Invalid parameters. BaseCellSize: %f, NumLevels: %d, LevelScaleFactor: %f"), BaseCellSize, NumLevels, LevelScaleFactor);
		return;
	}
	
	Levels.Empty();
	AllObjects.Empty();
	ObjectIndexMap.Empty();

	float CurrentCellSize = BaseCellSize;
	for (int32 i = 0; i < NumLevels; ++i)
	{
		FNeonGridLevel NewLevel;
		NewLevel.CellSize = CurrentCellSize;
		Levels.Add(NewLevel);
		CurrentCellSize *= LevelScaleFactor;
	}
	bInitialized = true;
}

bool FNeonHierarchicalGrid2D::AddObject(AActor* Actor, int32 UniqueID)
{
	if (!bInitialized || !Actor || ObjectIndexMap.Contains(UniqueID)) return false;

	// 1. 创建对象条目
	FNeonGridObject NewObject;
	NewObject.Actor = Actor;
	NewObject.UniqueID = UniqueID;
	// (简化版) 使用Actor的碰撞体计算2D包围盒
	FVector Origin, BoxExtent;
	Actor->GetActorBounds(false, Origin, BoxExtent);
	NewObject.Bounds = FBox2D(FVector2D(Origin) - FVector2D(BoxExtent), FVector2D(Origin) + FVector2D(BoxExtent));

	// 2. 决定对象应该存储在哪一层
	// 规则：选择能将对象完全容纳的最小单元格所在的层级
	int32 TargetLevel = DetermineGridLevelForObject(NewObject.Bounds);
	NewObject.GridLevel = TargetLevel;

	// 3. 计算单元格坐标
	FVector2D CenterPosition = NewObject.Bounds.GetCenter();
	FIntPoint Coords = GetCellCoords(CenterPosition, Levels[TargetLevel].CellSize);
	NewObject.CellCoords = Coords;

	// 4. 将对象添加到中央仓库和映射中
	const int32 NewIndex = AllObjects.Add(NewObject);
	ObjectIndexMap.Add(UniqueID, NewIndex);

	// 5. 将对象的索引添加到对应层级的对应单元格中
	FNeonGridCell& Cell = Levels[TargetLevel].Cells.FindOrAdd(Coords);
	Cell.ObjectIndices.Add(NewIndex);
	return true;
}

bool FNeonHierarchicalGrid2D::RemoveObject(int32 UniqueID)
{
	// if (!ObjectIndexMap.Contains(UniqueID)) return;
	//
	// const int32 IndexToRemove = ObjectIndexMap[UniqueID];
	// const FNeonGridObject& ObjectToRemove = AllObjects[IndexToRemove];
	//
	// // 1. 从单元格中移除
	// FNeonGridCell* Cell = Levels[ObjectToRemove.GridLevel].Cells.Find(ObjectToRemove.CellCoords);
	// if (Cell)
	// {
	// 	Cell->ObjectIndices.Remove(IndexToRemove);
	// }
	//
	// // 2. 从中央仓库中移除 (这里为了简单直接移除，实际项目中为了避免索引失效，
	// // 通常使用一个空闲列表或标记为"dead"，而不是直接RemoveAt)
	// // 为了演示，我们用一个更安全的方式，与最后一个元素交换并pop
	// ObjectIndexMap.Remove(UniqueID);
	// // ... (需要处理AllObjects的移除和索引更新，这部分比较复杂，此处简化)
	// // TODO: 处理索引更新

	// 1. 检查对象是否存在于映射中
	int32* IndexPtr = ObjectIndexMap.Find(UniqueID);
	if (!IndexPtr)
	{
		// 对象不存在，直接返回
		return false;
	}

	const int32 IndexToRemove = *IndexPtr;
	const FNeonGridObject& ObjectToRemove = AllObjects[IndexToRemove];

	// 2. 从其所在的单元格中移除对象的索引
	if (Levels.IsValidIndex(ObjectToRemove.GridLevel))
	{
		FNeonGridCell* Cell = Levels[ObjectToRemove.GridLevel].Cells.Find(ObjectToRemove.CellCoords);
		if (Cell)
		{
			Cell->ObjectIndices.RemoveSingleSwap(IndexToRemove); // 使用RemoveSingleSwap效率更高
		}
	}

	// 3. 从ID到索引的映射中移除当前对象
	ObjectIndexMap.Remove(UniqueID);

	// 4. 执行“Swap and Pop”来从AllObjects数组中移除对象
	const int32 LastIndex = AllObjects.Num() - 1;
	if (IndexToRemove != LastIndex)
	{
		// 如果被移除的不是最后一个元素
		// a. 将最后一个元素移动到被移除元素的位置
		AllObjects[IndexToRemove] = AllObjects[LastIndex];

		// b. 获取被移动的那个元素 (现在位于IndexToRemove)
		const FNeonGridObject& SwappedObject = AllObjects[IndexToRemove];

		// c. 更新被移动元素的ID在映射表中的索引值
		int32* SwappedIndexPtr = ObjectIndexMap.Find(SwappedObject.UniqueID);
		if (SwappedIndexPtr)
		{
			*SwappedIndexPtr = IndexToRemove;
		}

		// d. 在被移动元素原来所在的单元格中，将其旧索引(LastIndex)更新为新索引(IndexToRemove)
		if (Levels.IsValidIndex(SwappedObject.GridLevel))
		{
			FNeonGridCell* SwappedCell = Levels[SwappedObject.GridLevel].Cells.Find(SwappedObject.CellCoords);
			if (SwappedCell)
			{
				// 找到旧索引并替换为新索引
				for (int32& IndexInCell : SwappedCell->ObjectIndices)
				{
					if (IndexInCell == LastIndex)
					{
						IndexInCell = IndexToRemove;
						break; // 假设每个对象只在一个单元格中出现一次
					}
				}
			}
		}
	}

	// 5. 移除数组的最后一个元素 (现在是重复数据或已被标记移除的元素)
	AllObjects.Pop(EAllowShrinking::No); // false表示不收缩数组内存，提高性能
	return true;
}

bool FNeonHierarchicalGrid2D::UpdateObject(AActor* Actor, int32 UniqueID)
{
	// 1. 检查对象是否存在
	int32* IndexPtr = ObjectIndexMap.Find(UniqueID);
	if (!IndexPtr)
	{
		return false;
	}

	// 1.1 如果对象不存在
	if (!Actor)
	{
		RemoveObject(UniqueID);
		return false;
	}

	const int32 ObjectIndex = *IndexPtr;
	FNeonGridObject& ObjectToUpdate = AllObjects[ObjectIndex]; // 需要非const引用，因为我们要修改它

	// 2. 获取对象当前的新包围盒
	FVector Origin, BoxExtent;
	Actor->GetActorBounds(false, Origin, BoxExtent);
	const FBox2D NewBounds = FBox2D(FVector2D(Origin) - FVector2D(BoxExtent), FVector2D(Origin) + FVector2D(BoxExtent));

	// 3. 决定新的目标层级和单元格坐标
	const int32 NewTargetLevel = DetermineGridLevelForObject(NewBounds);
	const FIntPoint NewCoords = GetCellCoords(NewBounds.GetCenter(), Levels[NewTargetLevel].CellSize);

	// 4. 检查对象是否需要移动 (层级或单元格坐标变了)
	if (ObjectToUpdate.GridLevel == NewTargetLevel && ObjectToUpdate.CellCoords == NewCoords)
	{
		// 位置没有改变，只需要更新包围盒数据即可
		ObjectToUpdate.Bounds = NewBounds;
		return true;
	}

	// --- 如果需要移动，执行以下操作 ---

	// 5. 从旧的单元格中移除
	if (Levels.IsValidIndex(ObjectToUpdate.GridLevel))
	{
		FNeonGridCell* OldCell = Levels[ObjectToUpdate.GridLevel].Cells.Find(ObjectToUpdate.CellCoords);
		if (OldCell)
		{
			OldCell->ObjectIndices.RemoveSingleSwap(ObjectIndex);
		}
	}

	// 6. 更新对象自身存储的位置信息和包围盒
	ObjectToUpdate.GridLevel = NewTargetLevel;
	ObjectToUpdate.CellCoords = NewCoords;
	ObjectToUpdate.Bounds = NewBounds;

	// 7. 将对象添加到新的单元格中
	FNeonGridCell& NewCell = Levels[NewTargetLevel].Cells.FindOrAdd(NewCoords);
	NewCell.ObjectIndices.Add(ObjectIndex);
	return true;
}

void FNeonHierarchicalGrid2D::FindNearbyObjects(const FVector2D& Location, float Radius,
	TArray<AActor*>& OutActors) const
{
	OutActors.Empty();
	TSet<int32> FoundObjectIndices; // 使用TSet避免重复添加

	const FBox2D QueryBounds(Location - FVector2D(Radius), Location + FVector2D(Radius));

	// 遍历每一层网格
	for (const FNeonGridLevel& Level : Levels)
	{
		const float CellSize = Level.CellSize;
		// 计算查询范围覆盖的单元格坐标范围
		const FIntPoint MinCoords = GetCellCoords(QueryBounds.Min, CellSize);
		const FIntPoint MaxCoords = GetCellCoords(QueryBounds.Max, CellSize);

		// 遍历这些单元格
		for (int32 y = MinCoords.Y; y <= MaxCoords.Y; ++y)
		{
			for (int32 x = MinCoords.X; x <= MaxCoords.X; ++x)
			{
				const FIntPoint CurrentCoords(x, y);
				if (const FNeonGridCell* Cell = Level.Cells.Find(CurrentCoords))
				{
					// 将该单元格中的所有对象添加到结果集中
					for (const int32 ObjIndex : Cell->ObjectIndices)
					{
						FoundObjectIndices.Add(ObjIndex);
					}
				}
			}
		}
	}

	// 从索引解析出Actor指针
	for (const int32 ObjIndex : FoundObjectIndices)
	{
		if (AllObjects.IsValidIndex(ObjIndex) && AllObjects[ObjIndex].Actor.IsValid())
		{
			// (可选) 进行一次精确的距离检查，因为网格检查是基于包围盒的
			const FNeonGridObject& Obj = AllObjects[ObjIndex];
			if (FVector2D::DistSquared(Location, Obj.Bounds.GetCenter()) <= FMath::Square(Radius + Obj.Bounds.GetExtent().GetMax()))
			{
				OutActors.Add(Obj.Actor.Get());
			}
		}
	}
}

FIntPoint FNeonHierarchicalGrid2D::GetCellCoords(const FVector2D& Position, float CellSize) const
{
	return FIntPoint(
		FMath::FloorToInt(Position.X / CellSize),
		FMath::FloorToInt(Position.Y / CellSize)
	);
}

int32 FNeonHierarchicalGrid2D::DetermineGridLevelForObject(const FBox2D& Bounds) const
{
	const FVector2D Size = Bounds.GetSize();
	const float MaxDim = FMath::Max(Size.X, Size.Y);

	for (int32 i = 0; i < Levels.Num(); ++i)
	{
		if (MaxDim <= Levels[i].CellSize)
		{
			return i; // 找到了能容纳它的最小层级
		}
	}
	// 如果对象太大，所有层级都放不下，则放入最高层级
	return Levels.Num() - 1;
}

void UNeonGridBlueprintFunctionLibrary::InitializeGrid(FNeonHierarchicalGrid2D& Grid, float BaseCellSize, int32 NumLevels,
	float LevelScaleFactor)
{
	Grid.Initialize(BaseCellSize, NumLevels, LevelScaleFactor);
}

bool UNeonGridBlueprintFunctionLibrary::AddObjectToGrid(FNeonHierarchicalGrid2D& Grid, AActor* Actor, int32 UniqueID)
{
	return Grid.AddObject(Actor, UniqueID);
}

bool UNeonGridBlueprintFunctionLibrary::RemoveObjectFromGrid(FNeonHierarchicalGrid2D& Grid, int32 UniqueID)
{
	return Grid.RemoveObject(UniqueID);
}

bool UNeonGridBlueprintFunctionLibrary::UpdateObjectInGrid(FNeonHierarchicalGrid2D& Grid, AActor* Actor, int32 UniqueID)
{
	return Grid.UpdateObject(Actor, UniqueID);
}

void UNeonGridBlueprintFunctionLibrary::FindNearbyObjectsInGrid(FNeonHierarchicalGrid2D& Grid, const FVector2D& Location,
	float Radius, TArray<AActor*>& OutActors)
{
	Grid.FindNearbyObjects(Location, Radius, OutActors);
}

#pragma endregion

#pragma region [Weapon]

static FORCEINLINE uint32 MakeDeterministicSeed(const FNeonAIFireContext& Ctx, const FNeonAIFireConfig& Cfg)
{
	const uint32 ShooterPtr = static_cast<uint32>(UPTRINT(Ctx.Shooter.Get()));
	const uint32 Salt = static_cast<uint32>(Cfg.SeedSalt);
	const uint32 Shot = static_cast<uint32>(Ctx.ShotIndex);
	// 简单且稳定的 XOR/FNV 组合
	return ShooterPtr ^ (Salt * 16777619u) ^ (Shot * 2166136261u);
}

bool UNeonAIFireBlueprintLibrary::ComputeBotFireSolution(
	const UObject* WorldContext,
	const FNeonAIFireContext& Ctx,
	const FNeonAIFireConfig& Cfg,
	FVector& OutMuzzleLoc,
	FVector& OutAimDir,
	bool& OutWillHit,
	ENeonAIFireHitArea& OutArea,
	FName& OutBoneName,
	FVector& OutIntendedPoint, FHitResult& OutActualHitResult)
{
	// Initialize outputs
	OutMuzzleLoc = FVector::ZeroVector;
	OutAimDir = FVector::ForwardVector;
	OutWillHit = false;
	OutArea = ENeonAIFireHitArea::Miss;
	OutBoneName = NAME_None;
	OutIntendedPoint = FVector::ZeroVector;

	// Basic validation
	if (!WorldContext || !Ctx.Shooter || !Ctx.WeaponMesh || Ctx.FireSocket.IsNone())
	{
		return false;
	}

	UWorld* World = Ctx.Shooter->GetWorld();
	if (!World || Cfg.MaxRange <= 0.f)
	{
		return false;
	}

	// Target data
	USkeletalMeshComponent* TargetMesh = nullptr;
	UCapsuleComponent* TargetCapsule = nullptr;
	FVector TargetCenter = FVector::ZeroVector;
	float HalfH = 0.f;
	float Radius = 0.f;
	// Fire socket
	if (Ctx.ShootSocketOffset == FVector::ZeroVector)
	{
		const FTransform MuzzleXform = Ctx.WeaponMesh->GetSocketTransform(Ctx.FireSocket);
		OutMuzzleLoc = MuzzleXform.GetLocation();
	}
	else
	{
		OutMuzzleLoc = Ctx.Shooter->GetActorLocation() + Ctx.ShootSocketOffset;
	}
	
	if (Ctx.FireTargetActor)
	{
		if (!GetTargetCapsuleOrMesh(Ctx.FireTargetActor, TargetMesh, TargetCapsule, TargetCenter, HalfH, Radius))
		{
			return false;
		}
		
		const float Dist = FVector::Dist(OutMuzzleLoc, TargetCenter);
		TArray<TWeakObjectPtr<const AActor>> DefaultActorsToIgnore = GetShootWeaponIgnoreActors(
			Cast<ACharacter>(Ctx.Shooter));

		// Occlusion check (world-only)
		bool bOccluded = false;
		{
			FHitResult Occl;
			FCollisionQueryParams P(SCENE_QUERY_STAT(AIFireOccl), true);
			P.AddIgnoredActors(DefaultActorsToIgnore);
			P.AddIgnoredActor(Ctx.FireTargetActor); // Ignore target so we only see world blockers
			// 使用配置的碰撞通道
			bOccluded = World->LineTraceSingleByChannel(Occl, OutMuzzleLoc, TargetCenter, Cfg.TraceChannel, P) && Occl.
				bBlockingHit;
		}

		// Hit chance with distance curve and occlusion penalty
		float HitChance = EvalHitChance(Dist, Cfg.HitChanceVsDist, Cfg.BaseHitChance);
		if (bOccluded)
		{
			HitChance *= FMath::Clamp(Cfg.OcclusionPenalty, 0.f, 1.f);
		}

		// Deterministic RNG
		FRandomStream Rng(MakeDeterministicSeed(Ctx, Cfg));
		OutWillHit = (Rng.FRand() < HitChance);

		// Decide intended point
		FVector IntendedPoint = TargetCenter;

		if (OutWillHit)
		{
			const bool bUseBone = (Rng.FRand() < FMath::Clamp(Cfg.BoneHitBias, 0.f, 1.f)) && (TargetMesh != nullptr);
			if (bUseBone)
			{
				OutBoneName = PickBoneAndArea(TargetMesh, Cfg.BoneGroups, Dist, OutArea, Rng);
				if (OutBoneName != NAME_None)
				{
					IntendedPoint = TargetMesh->GetSocketLocation(OutBoneName);
					IntendedPoint += Rng.VRand() * Cfg.BoneJitterRadius;
				}
				else
				{
					// Fall back to capsule surface
					OutArea = ENeonAIFireHitArea::Capsule;
					const FVector Up = Ctx.FireTargetActor->GetActorUpVector();
					IntendedPoint = RandomPointOnCapsule(TargetCenter, Up, HalfH, Radius * 0.9f, Rng);
				}
			}
			else
			{
				OutArea = ENeonAIFireHitArea::Capsule;
				const FVector Up = Ctx.FireTargetActor->GetActorUpVector();
				IntendedPoint = RandomPointOnCapsule(TargetCenter, Up, HalfH, Radius * 0.9f, Rng);
			}
		}
		else
		{
			// Miss: choose a direction inside a miss cone around true target direction
			const FVector ToTarget = (TargetCenter - OutMuzzleLoc).GetSafeNormal();
			const float T = FMath::Clamp(Dist / (Cfg.MissConeFarAtMeters * 100.f), 0.f, 1.f);
			const float MissHalfAngle = FMath::Lerp(Cfg.MissConeNearDeg, Cfg.MissConeFarDeg, T);
			const FVector MissDir = RandomInCone(ToTarget, MissHalfAngle, Rng);
			IntendedPoint = OutMuzzleLoc + MissDir * FMath::Min(Dist + 50.f, Cfg.MaxRange);
			OutArea = ENeonAIFireHitArea::Miss;
		}

		// Human-like aim lag and general spread
		{
			const float LagT = FMath::Clamp(0.03f + Rng.FRandRange(-0.01f, 0.02f), 0.f, 0.06f);
			IntendedPoint -= Ctx.TargetVelocity * LagT;

			FVector BaseDir = (IntendedPoint - OutMuzzleLoc).GetSafeNormal();
			if (BaseDir.IsNearlyZero())
			{
				BaseDir = FVector::ForwardVector;
			}
			OutAimDir = RandomInCone(BaseDir, Cfg.SpreadHalfAngleDeg, Rng);
		}
		OutIntendedPoint = IntendedPoint;

		// Final line trace
		const FVector TraceEnd = OutMuzzleLoc + OutAimDir * Cfg.MaxRange;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BotShot), true);
		Params.AddIgnoredActors(DefaultActorsToIgnore);
		Params.bReturnPhysicalMaterial = true;
		Params.bTraceComplex = true;

		// 使用武器的碰撞通道
		const ECollisionChannel WeaponTraceChannel = UNeonBlueprintFunctionLibrary::DetermineBulletCollisionChannel(
			Params, false);


		FHitResult Hit;
		const bool bHit = World->LineTraceSingleByChannel(Hit, OutMuzzleLoc, TraceEnd, WeaponTraceChannel, Params);
		OutActualHitResult.Reset();
		OutActualHitResult = Hit;

		if (OutWillHit)
		{
			bool bAchieved = bHit && Hit.GetActor() == Ctx.FireTargetActor;

			// Soft aim assist (no wallhack)
			if (!bAchieved && Cfg.MagnetRadius > 0.f)
			{
				FHitResult SweepHit;
				FCollisionShape Sphere = FCollisionShape::MakeSphere(Cfg.MagnetRadius);
				FCollisionQueryParams SweepParams = Params;
				const bool bSweep = World->SweepSingleByChannel(
					SweepHit, OutMuzzleLoc, TraceEnd, FQuat::Identity, Cfg.TraceChannel, Sphere, SweepParams);

				if (bSweep && SweepHit.GetActor() == Ctx.FireTargetActor)
				{
					bAchieved = true;
					// 用磁吸结果覆盖
					Hit = SweepHit;
				}
			}

			if (bAchieved)
			{
				OutWillHit = true;

				if (Hit.BoneName != NAME_None)
				{
					OutBoneName = Hit.BoneName;
				}

				if (OutBoneName != NAME_None)
				{
					OutArea = GetAreaFromBoneName(OutBoneName);
				}
			}
			else
			{
				// Respect world blocking: final miss
				OutWillHit = false;
				OutArea = ENeonAIFireHitArea::Miss;
				OutBoneName = NAME_None;
			}
		}
		else
		{
			// Intended miss: allow accidental real hit (rare) to stand
			if (bHit && Hit.GetActor() == Ctx.FireTargetActor)
			{
				OutWillHit = true;
				OutBoneName = Hit.BoneName;

				if (Hit.BoneName != NAME_None)
				{
					const FString BoneLower = Hit.BoneName.ToString().ToLower();
					if (BoneLower.Contains(TEXT("head")))
					{
						OutArea = ENeonAIFireHitArea::Head;
					}
					else if (BoneLower.Contains(TEXT("spine")) || BoneLower.Contains(TEXT("pelvis")))
					{
						OutArea = ENeonAIFireHitArea::Torso;
					}
					else
					{
						OutArea = ENeonAIFireHitArea::Capsule;
					}
				}
				else
				{
					OutArea = ENeonAIFireHitArea::Capsule;
				}
			}
		}

		// Debug draws
		if (Cfg.bDebug)
		{
#if UE_ENABLE_DEBUG_DRAWING
			const FColor Lc = OutWillHit ? FColor::Green : FColor::Red;
			DrawDebugLine(World, OutMuzzleLoc, TraceEnd, Lc, false, 1.f, 0, 0.5f);
			DrawDebugPoint(World, OutIntendedPoint, 8.f, FColor::Yellow, false, 1.f);
			DrawDebugSphere(World, TargetCenter, Radius, 16, FColor::Cyan, false, 1.f, 0, 0.5f);
#endif
		}
	}
	else if (Ctx.FireTargetLocation != FVector::ZeroVector)
	{


		OutAimDir = Ctx.FireTargetLocation - OutMuzzleLoc;
		TArray<TWeakObjectPtr<const AActor>> DefaultActorsToIgnore = GetShootWeaponIgnoreActors(
			Cast<ACharacter>(Ctx.Shooter));
		
		OutIntendedPoint = Ctx.FireTargetLocation;

		// Final line trace
		const FVector TraceEnd = OutMuzzleLoc + OutAimDir * Cfg.MaxRange;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BotShot), true);
		Params.AddIgnoredActors(DefaultActorsToIgnore);
		Params.bReturnPhysicalMaterial = true;
		Params.bTraceComplex = true;

		// 使用武器的碰撞通道
		const ECollisionChannel WeaponTraceChannel = UNeonBlueprintFunctionLibrary::DetermineBulletCollisionChannel(
			Params, false);

		FHitResult Hit;
		const bool bHit = World->LineTraceSingleByChannel(Hit, OutMuzzleLoc, TraceEnd, WeaponTraceChannel, Params);
		OutActualHitResult.Reset();
		OutActualHitResult = Hit;
		OutWillHit = true;

		if (Hit.BoneName != NAME_None)
		{
			OutBoneName = Hit.BoneName;
		}

		if (!bHit)
		{
			OutArea = ENeonAIFireHitArea::Miss;
		}else if (OutBoneName != NAME_None)
		{
			OutArea = GetAreaFromBoneName(OutBoneName);
		}

		// Debug draws
		if (Cfg.bDebug)
		{
#if UE_ENABLE_DEBUG_DRAWING
			const FColor Lc = OutWillHit ? FColor::Green : FColor::Red;
			DrawDebugLine(World, OutMuzzleLoc, TraceEnd, Lc, false, 1.f, 0, 0.5f);
			DrawDebugPoint(World, OutIntendedPoint, 8.f, FColor::Yellow, false, 1.f);
			DrawDebugSphere(World, TargetCenter, Radius, 16, FColor::Cyan, false, 1.f, 0, 0.5f);
#endif
		}
	}

	return true;
}

float UNeonAIFireBlueprintLibrary::EvalHitChance(float Distance, const FRuntimeFloatCurve& Curve, float Base)
{
	const FRichCurve* RC = Curve.GetRichCurveConst();
	const bool bHasKeys = (RC && RC->Keys.Num() > 0);
	const float Mult = bHasKeys ? RC->Eval(Distance) : 1.f;
	return FMath::Clamp(Base * Mult, 0.f, 1.f);
}

FVector UNeonAIFireBlueprintLibrary::RandomInCone(const FVector& Fwd, float HalfAngleDeg, FRandomStream& Rng)
{
	const FVector Dir = Fwd.IsNearlyZero () ? FVector::ForwardVector : Fwd.GetSafeNormal ();
	const float Rad = FMath::DegreesToRadians (FMath::Max (0.f, HalfAngleDeg));
	// FRandomStream 没有直接的 VRandCone 重载，使用其内部随机构造
	// 构造一个随机向量在 Dir 的圆锥内
	// 用 KismetMathLibrary 的 VRandCone 提供 FRandStream 版本
	return UKismetMathLibrary::RandomUnitVectorInConeInDegreesFromStream(Rng, Dir, HalfAngleDeg);
}

bool UNeonAIFireBlueprintLibrary::GetTargetCapsuleOrMesh(AActor* Target, USkeletalMeshComponent*& OutMesh,
	UCapsuleComponent*& OutCapsule, FVector& OutCenter, float& OutHalfH, float& OutRadius)
{
	OutMesh = nullptr;
	OutCapsule = nullptr;
	OutCenter = FVector::ZeroVector;
	OutHalfH = 0.f;
	OutRadius = 0.f;

	if (!Target) return false;

	if (ACharacter* Char = Cast<ACharacter>(Target))
	{
		OutCapsule = Char->GetCapsuleComponent();
		OutMesh = Char->GetMesh();
		if (OutCapsule)
		{
			OutCenter = OutCapsule->GetComponentLocation();
			OutHalfH = OutCapsule->GetScaledCapsuleHalfHeight();
			OutRadius = OutCapsule->GetScaledCapsuleRadius();
			return true;
		}
	}

	// 非 Character：尝试独立的 CapsuleComponent
	if (!OutCapsule)
	{
		OutCapsule = Target->FindComponentByClass<UCapsuleComponent>();
		if (OutCapsule)
		{
			OutCenter = OutCapsule->GetComponentLocation ();
			OutHalfH = OutCapsule->GetScaledCapsuleHalfHeight ();
			OutRadius = OutCapsule->GetScaledCapsuleRadius ();
			// SkeletalMesh 可选
			OutMesh = Target->FindComponentByClass<USkeletalMeshComponent>();
			return true;
		}
	}

	// 尝试 SkeletalMesh，用 Bounds 近似
	OutMesh = Target->FindComponentByClass<USkeletalMeshComponent>();

	// Fallback：用 Actor Bounds 近似一个 “竖直胶囊”
	FVector Origin, Extent;
	Target->GetActorBounds (true, Origin, Extent);
	if (!Extent.IsNearlyZero ())
	{
		OutCenter = Origin;
		OutHalfH = FMath::Max (Extent.Z, 1.f);
		OutRadius = FMath::Max (FMath::Max (Extent.X, Extent.Y), 1.f);
		return true;
	}

	return false;
}

FVector UNeonAIFireBlueprintLibrary::RandomPointOnCapsule(const FVector& Center, const FVector& Up, float HalfH,
	float Radius, FRandomStream& Rng)
{
	const FVector U = Up.IsNearlyZero() ? FVector::UpVector : Up.GetSafeNormal();
	const FVector Any = (FMath::Abs(FVector::DotProduct(U, FVector::UpVector)) < 0.999f) ? FVector::UpVector : FVector::RightVector;
	const FVector X = FVector::CrossProduct(Any, U).GetSafeNormal();
	const FVector Y = FVector::CrossProduct(U, X).GetSafeNormal();

	const float Height = Rng.FRandRange(-HalfH, HalfH);
	const float Angle = Rng.FRandRange(0.f, 2.f * PI);
	const float CosA = FMath::Cos(Angle);
	const float SinA = FMath::Sin(Angle);
	const FVector Radial = (X * CosA + Y * SinA) * Radius;

	return Center + U * Height + Radial;
}

FName UNeonAIFireBlueprintLibrary::PickBoneAndArea(const USkeletalMeshComponent* Mesh,
	const TArray<FNeonAIFireHitBoneGroup>& Groups, float Distance, ENeonAIFireHitArea& OutArea, FRandomStream& Rng)
{
	OutArea = ENeonAIFireHitArea::Torso;
	if (!Mesh || !Mesh->GetSkeletalMeshAsset())
	{
		return NAME_None;
	}

	struct FWeightedGroup
	{
		int32 Index;
		float Weight;
	};
	TArray<FWeightedGroup> Candidates;
	Candidates.Reserve(Groups.Num());

	for (int32 i = 0; i < Groups.Num(); ++i)
	{
		const FNeonAIFireHitBoneGroup& G = Groups[i];
		const FRichCurve* RC = G.WeightVsDist.GetRichCurveConst();
		const bool bHasKeys = (RC && RC->Keys.Num() > 0);
		float W = bHasKeys ? RC->Eval(Distance) : 1.f;
		W = FMath::Max(0.f, W);


		bool bAnyBoneOrSocketValid = false;
		for (const FName& Name : G.Bones) // 虽然变量名叫 Bones，但我们现在把它当做“名称”处理
		{
			if (Mesh->GetBoneIndex(Name) != INDEX_NONE || Mesh->DoesSocketExist(Name))
			{
				bAnyBoneOrSocketValid = true; 
				break;
			}
		}

		if (bAnyBoneOrSocketValid && W > KINDA_SMALL_NUMBER)
		{
			Candidates.Add({ i, W });
		}
	}

	if (Candidates.Num () == 0)
	{
		// 兜底：尝试常见的骨骼名
		static const FName CommonHead (TEXT ("head"));
		const int32 HeadIdx = Mesh->GetBoneIndex (CommonHead);
		if (HeadIdx != INDEX_NONE)
		{
			OutArea = ENeonAIFireHitArea::Head;
			return CommonHead;
		}
		// 再兜底：返回 None，让调用者用胶囊
		OutArea = ENeonAIFireHitArea::Capsule;
		return NAME_None;
	}

	// 轮盘赌挑组
	float TotalW = 0.f;
	for (const auto& C : Candidates) TotalW += C.Weight;
	float Pick = Rng.FRandRange (0.f, TotalW);
	int32 PickedIndex = Candidates.Last ().Index;
	for (const auto& C : Candidates)
	{
		Pick -= C.Weight;
		if (Pick <= 0.f)
		{
			PickedIndex = C.Index;
			break;
		}
	}

	const FNeonAIFireHitBoneGroup& Chosen = Groups[PickedIndex];
	OutArea = Chosen.Area;


	TArray<FName> ValidNames;
	for (const FName& Name : Chosen.Bones)
	{
		// 只要是 Bone 或者 Socket 之一，就加入候选列表
		if (Mesh->GetBoneIndex(Name) != INDEX_NONE || Mesh->DoesSocketExist(Name))
		{
			ValidNames.Add(Name);
		}
	}

	if (ValidNames.Num() > 0)
	{
		const int32 i = Rng.RandRange(0, ValidNames.Num() - 1);
		return ValidNames[i];
	}


	// 没有有效骨骼名（例如模型不同），请求调用方退回胶囊
	OutArea = ENeonAIFireHitArea::Capsule;
	return NAME_None;
}

ENeonAIFireHitArea UNeonAIFireBlueprintLibrary::GetAreaFromBoneName(const FName& BoneName)
{
	ENeonAIFireHitArea OutArea;
	const FString BoneLower = BoneName.ToString().ToLower();
	if (BoneLower.Contains(TEXT("head")))
	{
		OutArea = ENeonAIFireHitArea::Head;
	}
	else if (BoneLower.Contains(TEXT("spine")) || BoneLower.Contains(TEXT("pelvis")) ||
		BoneLower.Contains(TEXT("spine_")) || BoneLower.Contains(TEXT("clavicle")))
	{
		OutArea = ENeonAIFireHitArea::Torso;
	}
	else if (BoneLower.Contains(TEXT("calf")) || BoneLower.Contains(TEXT("thigh")) ||
		BoneLower.Contains(TEXT("foot")) || BoneLower.Contains(TEXT("leg")))
	{
		OutArea = ENeonAIFireHitArea::Leg;
	}
	else if (BoneLower.Contains(TEXT("upperarm")) || BoneLower.Contains(TEXT("lowerarm")) ||
		BoneLower.Contains(TEXT("hand")) || BoneLower.Contains(TEXT("arm")))
	{
		OutArea = ENeonAIFireHitArea::Arm;
	}
	else
	{
		OutArea = ENeonAIFireHitArea::Capsule;
	}
	return OutArea;
}

TArray<TWeakObjectPtr<const AActor>> UNeonAIFireBlueprintLibrary::GetShootWeaponIgnoreActors(
	ACharacter* Character)
{
	TArray<TWeakObjectPtr<const AActor>> ActorsToIgnore;
	if (Character)
	{
		//TODO:其它模块统一add 和 pop的接口
		// ActorsToIgnore.Append(Character->GetGunShootIgnoreActors());
		ActorsToIgnore.AddUnique(Character);
		TArray<AActor*> childrenActor;
		Character->GetAttachedActors(childrenActor);
		ActorsToIgnore.Append(childrenActor);
	}

	return ActorsToIgnore;
}

#pragma endregion
