#include "NeonPacketManager.h"

#include "Engine/Engine.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "NeonPacketHandlerRegister.h"
#include "NeonSystems/PbHelper/PbHelperSubsystem.h"
#include "NeonGame/Tools/NeonBlueprintFunctionLibrary.h"

DEFINE_LOG_CATEGORY(LogNeonPacket);


void UNeonPacketManager::OnMessage(UPbHelperSubsystem *PbHelperSys, uint32 PbMesgID, const TArray<uint8>& MesgBodyData, uint32 BodyDataLen, bool bShowRecvLog)
{
	auto msgID = static_cast<PBMsg::MsgId>(PbMesgID); 
	auto packet = GetNeonPacketMessage(msgID);
	if (!packet) return;
	if (!packet->ParseFromTArray(MesgBodyData, BodyDataLen))
	{
		UE_LOG(LogNeonPacket, Error, TEXT("UNeonPacketManager::OnMessage Failed, Packet Unserialize failed! MsgID = %d ."), PbMesgID);
		return;
	}

	// 调试打印用。
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	if (bShowRecvLog && msgID != PBMsg::MsgId::MSG_ID_S2CHeartbeatMsg && msgID != PBMsg::MsgId::MSG_ID_S2CDSNtyHeartBeatMsg)
	{
		auto MesgStr = UNeonBlueprintFunctionLibrary::MsgObjectToString(packet);
		UE_LOG(LogNeonPacket, Log, TEXT("[Recv][ProtobufMessage] MesgID = %d, Type = %s, Mesg = %s"), PbMesgID, *FString(packet->GetProtobufMessage()->GetTypeName().data()), *MesgStr);
	}
#endif

	if (PbHelperSys != nullptr)
	{
		PbHelperSys->OnReceiveProtobufMessage(packet, static_cast<int32>(PbMesgID));
	}
	else
	{
		UE_LOG(LogNeonPacket, Error, TEXT("UNeonPacketManager::OnMessage Failed, PbHelperSys is nullptr! MsgID = %d ."), PbMesgID);
	}
}
