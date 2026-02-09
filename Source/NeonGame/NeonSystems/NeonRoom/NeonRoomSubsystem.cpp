// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonRoomSubsystem.h"
#include "Algo/Sort.h"
#include "TimerManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "ProtobufMesg/ProtoStruct/MsgCommon.h"
#include <google/protobuf/util/json_util.h>
#include "ProtobufMesg/ProtoWrapper/MsgCommon/RoomInfoObject.h"

//void UNeonRoomSubsystem::Initialize(FSubsystemCollectionBase& Collection)
//{
//	Super::Initialize(Collection);
//	Collection.InitializeDependency<UPbHelperSubsystem>();
//
//	GetGameInstance()->GetTimerManager().SetTimerForNextTick([&]() {
//		OnInit();
//		});
//}
//
//void UNeonRoomSubsystem::Deinitialize()
//{
//	Super::Deinitialize();
//
//}
//
//bool UNeonRoomSubsystem::ShouldCreateSubsystem(UObject* Outer) const
//{
//	// ds上不需要。
//	if (!CastChecked<UGameInstance>(Outer)->IsDedicatedServerInstance())
//	{
//		return true;
//	}
//
//	return false;
//}

//UNeonRoomSubsystem* UNeonRoomSubsystem::Get(const UObject* WorldContextObject)
//{
//	auto GameInst = UGameplayStatics::GetGameInstance(WorldContextObject);
//	if (!IsValid(GameInst) || GameInst->GetWorldContext() == nullptr) return nullptr;
//	return GameInst->GetSubsystem<UNeonRoomSubsystem>();
//}

void UNeonRoomSubsystem::SortRoomList(TArray<URoomInfoObject*>& InList)
{
	if (InList.Num() <= 1)
	{
		return;
	}
	Algo::Sort(InList, [](URoomInfoObject* A, URoomInfoObject* B)
		{
			return A->GetStatus() < B->GetStatus();
		});
}