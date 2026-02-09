#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "NeonBasePacketHandler.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"

DECLARE_LOG_CATEGORY_EXTERN(LogNeonPacket, Log, All);

class UPbHelperSubsystem;

class NEONGAME_API UNeonPacketManager 
{
public:
	static void OnMessage(UPbHelperSubsystem *PbHelperSys, uint32 PbMesgID, const TArray<uint8>& MesgBodyData, uint32 BodyDataLen, bool bShowRecvLog=false);
};
