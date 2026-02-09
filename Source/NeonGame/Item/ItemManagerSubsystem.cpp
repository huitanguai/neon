// Copyright Epic Games, Inc. All Rights Reserved.

#include "ItemManagerSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "Item/NeonItemGlobalGameSetting.h"
#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "Item/ItemInteract/InteractAction/InteractActionDataAsset.h"
#include "Item/ItemInteractData.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(ItemManagerSubsystem)

class FSubsystemCollectionBase;
class UClass;

void UItemManagerSubsystem::Tick(float DeltaTime)
{
	if (TickRemaining > 0.f)
	{
		TickRemaining -= DeltaTime;

		//在不处理检测的时候清理空闲的网格
		if (CleanRemaining > 0.f)
		{
			CleanRemaining -= DeltaTime;
		}
		else
		{
			//清理空网格
			CleanEmptyGrids();
			CleanRemaining = CleanInterval;
		}
		//return;
	}
	else
	{
		TickRemaining = TickInterval;
		DoCheckOverlap();
	}

	if (0 != InteracTraversalSkipFrame)
	{
		InteracTraversalSkipFrame >>= 1;
		return;
	}
	DoSelectInteract();

}

void UItemManagerSubsystem::DoCheckOverlap()
{
	UWorld* World = GetTickableGameObjectWorld();
	if (!World) return;
	ACharacter* Character = UGameplayStatics::GetPlayerCharacter(World, 0);
	if (!IsValid(Character)) return;
	TArray<TWeakObjectPtr<ANeonItemInteractBase>> NearbyList = GetItemInstsInAroundGrids(Character->GetActorLocation());
	InteractList.Reset();
	for (const TWeakObjectPtr<ANeonItemInteractBase>& WeakItem : NearbyList)
	{
		ANeonItemInteractBase* Item = WeakItem.Get();
		if (!IsValid(Item)) continue;
		const ECheckInteractResult Result = Item->CheckOverlap(Character);
		if (Result == ECheckInteractResult::InInteract)
		{
			InteractList.Add(WeakItem);
		}
		else if (LastInteractActor.IsValid() && LastInteractActor.Get() == Item)
		{
			LastInteractActor = nullptr;
		}
	}
}

void UItemManagerSubsystem::DoSelectInteract()
{
	if (InteractList.Num() < 1)
	{
		return;
	}
	UWorld* World = GetTickableGameObjectWorld();
	if (!World) return;
	ACharacter* Character = UGameplayStatics::GetPlayerCharacter(World, 0);
	if (!IsValid(Character)) return;
	//按距离排个序先
	InteractList.Sort([Character](const TWeakObjectPtr<ANeonItemInteractBase> &A, const TWeakObjectPtr<ANeonItemInteractBase> &B)
	{
		if(!A.IsValid())
		{
			return false;
		}
		if(!B.IsValid())
		{
			return true;
		}
		return FVector::DistSquared2D(A->GetActorLocation(), Character->GetActorLocation()) <= FVector::DistSquared2D(B->GetActorLocation(), Character->GetActorLocation());
	});
	
	//相邻去重,InteractList经过层层筛选后，此时里面的元素极少
	for (int32 i = InteractList.Num() - 1; i > 0;  --i)
	{
		if (InteractList[i]  == InteractList[i - 1]) InteractList.RemoveAt(i);
	}

	//选择距离屏幕中心近的
	/*
	APlayerController *PlayerController = Cast<APlayerController>(Character->GetController());
	if (!IsValid(PlayerController)) return;
	int32 ScreenCenterX{ 0 };
	int32 ScreenCenterY{ 0 };
	PlayerController->GetViewportSize(ScreenCenterX, ScreenCenterY);
	FVector2D ScreenCenter{ ScreenCenterX /2.f, ScreenCenterY / 2.f };
	int32 SelectIndex = -1;
	float CenterDist{ FLT_MAX };

	for (int32 i = 0; i < InteractList.Num(); i++)
	{
		if (!IsValid(InteractList[i])) continue;
		FVector2D ScreenPosition{ 0.f, 0.f };
		bool result = PlayerController->ProjectWorldLocationToScreen(InteractList[i]->GetActorLocation(), ScreenPosition);
		if (!result) continue;
		float DistSq = FVector2D::DistSquared(ScreenPosition, ScreenCenter);
		if (CenterDist > DistSq)
		{
			CenterDist = DistSq;
			if (SelectIndex >= 0) InteractList[SelectIndex]->OnInteractOverlapEnd(Character);
			SelectIndex = i;
		}
		else
		{
			InteractList[i]->OnInteractOverlapEnd(Character);
		}
	}
	*/
	
	//选择与摄像机方向夹角最小的
	APlayerController* PlayerController = Cast<APlayerController>(Character->GetController());
	if (!IsValid(PlayerController)) return;
	if (!IsValid(PlayerController->PlayerCameraManager)) return;
	FVector CFDir = PlayerController->PlayerCameraManager->GetCameraRotation().RotateVector(FVector(1, 0, 0));
	const FVector& CPos = PlayerController->PlayerCameraManager->GetCameraLocation();
	float DotValue{ -2.f };
	int32 SelectIndex{ -1 };

	for (int32 i = 0; i < InteractList.Num(); i++)
	{
		if (!InteractList[i].IsValid()) continue;
		float CosineLowvalue{ -1.f };
		float CosineUpvalue{ 1.f };
		InteractList[i]->GetAngleCosineValueRange(CosineLowvalue, CosineUpvalue);
		float result = (InteractList[i]->GetActorLocation() - CPos).GetSafeNormal() | CFDir;
		if (result < CosineLowvalue || result > CosineUpvalue)
		{
			continue;
		}
		if (result > DotValue)
		{
			DotValue = result;
			if (SelectIndex >= 0) InteractList[SelectIndex]->OnInteractOverlapEnd(Character);
			SelectIndex = i;
		}
		else
		{
			InteractList[i]->OnInteractOverlapEnd(Character);
		}
	}

	if (InteractList.IsValidIndex(SelectIndex) && LastInteractActor != InteractList[SelectIndex])
	{
		
		if (InteractList[SelectIndex]->OnInteractOverlapBegin(Character))
		{
			LastInteractActor = InteractList[SelectIndex];
		}
	}
}


ETickableTickType UItemManagerSubsystem::GetTickableTickType() const
{
	return ETickableTickType::Conditional;
}

bool UItemManagerSubsystem::IsTickable() const
{
	// 目前只需要客户端Tick
	/*UGameInstance* GameInstance = GetGameInstance();*/
	UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	return (GameInstance && GameInstance->GetGameViewportClient());
}

TStatId UItemManagerSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UItemManagerSubsystem, STATGROUP_Tickables);
}

UWorld* UItemManagerSubsystem::GetTickableGameObjectWorld() const
{
	return /* GetGameInstance()->*/GetWorld();
}

UItemManagerSubsystem* UItemManagerSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);
	check(World);
	UItemManagerSubsystem* Router = /*UGameInstance:: */ World->GetSubsystem<UItemManagerSubsystem>(/*World->GetGameInstance()*/);
	check(Router);
	return Router;
}

void UItemManagerSubsystem::AddItemInst(uint32 Guid, ANeonItemInteractBase* ItemInst)
{
	TWeakObjectPtr<ANeonItemInteractBase> WeakItemInst = MakeWeakObjectPtr(ItemInst);
	ItemInstMap.Add(Guid, WeakItemInst);
	AddItemInstToGrid(Guid, WeakItemInst);
}

void UItemManagerSubsystem::RemoveItemInst(uint32 Guid)
{
	RemoveItemInstFromGrid(Guid);
	ItemInstMap.Remove(Guid);
}

ANeonItemInteractBase* UItemManagerSubsystem::GetItemInstance(uint32 Guid)
{
	if (ItemInstMap.Contains(Guid) && ItemInstMap[Guid].IsValid())
	{
		return ItemInstMap[Guid].Get();
	}
	return nullptr;
}

ANeonItemInteractBase* UItemManagerSubsystem::GetInteractItemInstance(int64 Guid)
{
	return GetItemInstance(Guid);
}

uint32 UItemManagerSubsystem::GeneratorInstanceIndex()
{
	return ++InstanceIndexGenerator;
}

UItemInteractDataBase* UItemManagerSubsystem::GetItemInteractData(int64 PlayerUID, int32 ConfigID)
{
	if (PlayerItemInteractDates.Contains(PlayerUID) && PlayerItemInteractDates[PlayerUID].ItemInteractDates.Contains(ConfigID))
	{
		return PlayerItemInteractDates[PlayerUID].ItemInteractDates[ConfigID];
	}
	return nullptr;
}

void UItemManagerSubsystem::SetItemInteractData(int64 PlayerUID, int32 ConfigID, UItemInteractDataBase* ItemInteractData)
{
	if (!PlayerItemInteractDates.Contains(PlayerUID))
	{
		FPlayerItemInteractData Temp;
		PlayerItemInteractDates.Add(PlayerUID, MoveTemp(Temp));
	}
	PlayerItemInteractDates[PlayerUID].ItemInteractDates.Add(ConfigID, ItemInteractData);
}

void UItemManagerSubsystem::AddItemInstToGrid(uint32 Guid, TWeakObjectPtr<ANeonItemInteractBase> ItemInst)
{
	FVector Pos = ItemInst->GetActorLocation();
	float RadiationSize = GetItemInstRadiationRange(ItemInst);
	FVector PosBottomLeft{ Pos.X - RadiationSize,  Pos.Y - RadiationSize, Pos.Z };
	FVector PosTopRight{ Pos.X + RadiationSize,  Pos.Y + RadiationSize, Pos.Z };
	FIntVector2 GridCoordBottomLeft = GetGridCoordinate(PosBottomLeft);
	FIntVector2 GridCoordTopRight = GetGridCoordinate(PosTopRight);
	for (int32 x = GridCoordBottomLeft.X; x <= GridCoordTopRight.X; x++)
	{
		for (int32 y = GridCoordBottomLeft.Y; y <= GridCoordTopRight.Y; y++)
		{
			FIntVector2 GridCoord{ x, y };
			if (!ItemInstGridMap.Contains(GridCoord))
			{
				ItemInstGridMap.Add(GridCoord, TArray<TWeakObjectPtr<ANeonItemInteractBase>>());
			}
			ItemInstGridMap[GridCoord].Add(ItemInst);
		}
	}
}

void UItemManagerSubsystem::AddItemInstInfoToGrid(uint32 Guid)
{
	FServerItemInstInfo * res = ServerItemInstMap.Find(Guid);
	if (nullptr == res) return;
	FIntVector2 GridCoord = GetGridCoordinate((*res).Position);
	if (!ItemInstGridMap.Contains(GridCoord))
	{
		ItemInstGridMap.Add(GridCoord, TArray<TWeakObjectPtr<ANeonItemInteractBase>>());
	}
}

void UItemManagerSubsystem::RemoveItemInstFromGrid(uint32 Guid)
{
	TWeakObjectPtr<ANeonItemInteractBase>* res = ItemInstMap.Find(Guid);
	if (nullptr == res) return;

	FVector Pos = (*res)->GetActorLocation();

	float RadiationSize = GetItemInstRadiationRange(*res);
	FVector PosBottomLeft{ Pos.X - RadiationSize,  Pos.Y - RadiationSize, Pos.Z };
	FVector PosTopRight{ Pos.X + RadiationSize,  Pos.Y + RadiationSize, Pos.Z };
	FIntVector2 GridCoordBottomLeft = GetGridCoordinate(PosBottomLeft);
	FIntVector2 GridCoordTopRight = GetGridCoordinate(PosTopRight);
	for (int32 x = GridCoordBottomLeft.X; x <= GridCoordTopRight.X; x++)
	{
		for (int32 y = GridCoordBottomLeft.Y; y <= GridCoordTopRight.Y; y++)
		{
			FIntVector2 GridCoord{ x, y };
			TArray<TWeakObjectPtr<ANeonItemInteractBase>>* list = ItemInstGridMap.Find(GridCoord);
			if (nullptr == list) return;
			(*list).Remove(*res);;
		}
	}
}

void UItemManagerSubsystem::RemoveItemInstInfoFromGrid(uint32 Guid)
{
	FServerItemInstInfo* res = ServerItemInstMap.Find(Guid);
	if (nullptr == res) return;
	FIntVector2 GridCoord = GetGridCoordinate((*res).Position);

	TArray<TWeakObjectPtr<ANeonItemInteractBase>>* list = ItemInstGridMap.Find(GridCoord);
	if (nullptr == list) return;
}

FIntVector2 UItemManagerSubsystem::GetGridCoordinate(const FVector& WorldLocation)
{
	int32 X = FMath::FloorToInt(WorldLocation.X / GridSize);
	int32 Y = FMath::FloorToInt(WorldLocation.Y / GridSize);
	return FIntVector2(X, Y);
}

TArray<TWeakObjectPtr<ANeonItemInteractBase>> UItemManagerSubsystem::GetItemInstsInAroundGrids(const FVector& Pos)
{
	TArray<TWeakObjectPtr<ANeonItemInteractBase>> list;
	FIntVector2 CenterGrid = GetGridCoordinate(Pos);

	// 玩家跨网格
	if (LocalPlayerLastCenterGrid != CenterGrid)
	{
		//把原来的格子的也加进来判断
		//左右3个
		for (int32 X = -1; X < 2; ++X)
		{
			//上下3个
			for (int32 Y = -1; Y < 2; ++Y)
			{
				//去掉重复的格子
				if (FMath::IsWithinInclusive(LocalPlayerLastCenterGrid.X + X, CenterGrid.X - 1, CenterGrid.X + 1) && FMath::IsWithinInclusive(LocalPlayerLastCenterGrid.Y + Y, CenterGrid.Y - 1, CenterGrid.Y + 1))
				{
					continue;
				}
				FIntVector2 CurrentGrid(LocalPlayerLastCenterGrid.X + X, LocalPlayerLastCenterGrid.Y + Y);
				TArray<TWeakObjectPtr<ANeonItemInteractBase>>* res = ItemInstGridMap.Find(CurrentGrid);
				if (nullptr == res) continue;
				list.Append(*res);
			}
		}
	}

	//新格子的都加进来的检测
	//左右3个
	for (int32 X = -1; X < 2; ++X)
	{
		//上下3个
		for (int32 Y = -1; Y < 2; ++Y)
		{
			FIntVector2 CurrentGrid(CenterGrid.X + X, CenterGrid.Y + Y);
			TArray<TWeakObjectPtr<ANeonItemInteractBase>>* res = ItemInstGridMap.Find(CurrentGrid);
			if (nullptr == res) continue;
			list.Append(*res);
		}
	}
	LocalPlayerLastCenterGrid = CenterGrid;
	return list;
}

void UItemManagerSubsystem::UpdateItemInstsGrid(uint32 Guid, TWeakObjectPtr<ANeonItemInteractBase> ItemInst, const FVector& OldPos)
{
	float BorderSize = ItemInst->GetBorderSize();
	float RadiationSize = GetItemInstRadiationRange(ItemInst);
	FVector OldPosBottomLeft{ OldPos.X - RadiationSize,  OldPos.Y - RadiationSize, OldPos.Z };
	FVector OldPosTopRight{ OldPos.X + RadiationSize,  OldPos.Y + RadiationSize, OldPos.Z };
	FIntVector2 OldGridCoordBottomLeft = GetGridCoordinate(OldPosBottomLeft);
	FIntVector2 OldGridCoordTopRight = GetGridCoordinate(OldPosTopRight);
	FVector NewPos = ItemInst->GetActorLocation();
	FVector NewPosBottomLeft{ NewPos.X - RadiationSize,  NewPos.Y - RadiationSize, NewPos.Z };
	FVector NewPosTopRight{ NewPos.X + RadiationSize,  NewPos.Y + RadiationSize, NewPos.Z };
	FIntVector2 NewGridCoordBottomLeft = GetGridCoordinate(OldPosBottomLeft);
	FIntVector2 NewGridCoordTopRight = GetGridCoordinate(OldPosTopRight);
	//只更新不重复的网格
	//先判断是否有重叠区域
	//1、移除不重复的
	for (int32 x = OldGridCoordBottomLeft.X; x <= OldGridCoordTopRight.X; x++)
	{
		for (int32 y = OldGridCoordBottomLeft.Y; y <= OldGridCoordTopRight.Y; y++)
		{
			if (FMath::IsWithinInclusive(x, NewGridCoordBottomLeft.X, NewGridCoordTopRight.X) && FMath::IsWithinInclusive(y, NewGridCoordBottomLeft.Y, NewGridCoordTopRight.Y))
			{
				continue;
			}
			FIntVector2 GridCoord{ x, y };
			TArray<TWeakObjectPtr<ANeonItemInteractBase>>* list = ItemInstGridMap.Find(GridCoord);
			if (nullptr == list) return;
			(*list).Remove(ItemInst);;
		}
	}
	//2、增加不重复的
	for (int32 x = NewGridCoordBottomLeft.X; x <= NewGridCoordTopRight.X; x++)
	{
		for (int32 y = NewGridCoordBottomLeft.Y; y <= NewGridCoordTopRight.Y; y++)
		{
			if (FMath::IsWithinInclusive(x, OldGridCoordBottomLeft.X, OldGridCoordTopRight.X) && FMath::IsWithinInclusive(y, OldGridCoordBottomLeft.Y, OldGridCoordTopRight.Y))
			{
				continue;
			}
			FIntVector2 GridCoord{ x, y };
			TArray<TWeakObjectPtr<ANeonItemInteractBase>>* list = ItemInstGridMap.Find(GridCoord);
			if (nullptr == list) return;
			(*list).Add(ItemInst);
		}
	}
}


void UItemManagerSubsystem::CleanEmptyGrids()
{
	TArray<FIntVector2> RemoveList;
	for (auto& i : ItemInstGridMap) 
	{
		if (i.Value.Num() <= 0)
		{
			RemoveList.Add(i.Key);
		}
	}
	for (FIntVector2 Grid : RemoveList) 
	{
		ItemInstGridMap.Remove(Grid);
	}
}

float UItemManagerSubsystem::GetItemInstRadiationRange(TWeakObjectPtr<ANeonItemInteractBase> ItemInst)
{
	//用来处理放在网格边界的格子
	float HalfBorderSize = ItemInst->GetBorderSize() * 0.5; 
	// 一般情况道具的可视范围是小于等于网格尺寸的
	// 但由于道具的可视范围是可配置的，可能会出现个别道具可视范围远大于网格尺寸
	// 需要处理可视范围大于网格尺寸的问题
	float VisibleRadius = ItemInst->GetVisibleRadius();
	float DiffRadius = VisibleRadius - GridSize;
	return HalfBorderSize > DiffRadius ? HalfBorderSize : DiffRadius;
}

bool  UItemManagerSubsystem::HasInteractItem()
{
	bool BackData = false;
	if (InteractList.Num() > 0)
	{
		BackData = true;
	}
	return BackData;
}

void UItemManagerSubsystem::ExcludeLastInteractActor(ANeonItemInteractBase* ItemInst)
{
	if (ItemInst == LastInteractActor.Get())
	{
		LastInteractActor = nullptr;
	}
}


UInteractActionDataAsset* UItemManagerSubsystem::GetCacheInteractActionDA()
{
	if (CacheInteractAction.IsValid())
	{
		return CacheInteractAction.Get();
	}

	const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>();
	if (nullptr == ItemGlobalGameSetting)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("UNeonBlueprintFunctionLibrary::GetInteractActions ItemGlobalGameSetting Is Null!!!!"));
		return nullptr;
	}

	if (ItemGlobalGameSetting->InteractActionDataAsset.IsNull())
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("UNeonBlueprintFunctionLibrary::GetInteractActions ItemGlobalGameSetting->InteractActionDataAsset Is Null!!!!"));
		return nullptr;
	}

	CacheInteractAction = MakeWeakObjectPtr(ItemGlobalGameSetting->InteractActionDataAsset.LoadSynchronous());

	return CacheInteractAction.Get();
}