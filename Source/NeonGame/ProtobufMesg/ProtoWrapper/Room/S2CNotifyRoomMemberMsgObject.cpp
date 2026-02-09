// 自动生成，请勿修改！
#include "S2CNotifyRoomMemberMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CNotifyRoomMemberMsgObject::US2CNotifyRoomMemberMsgObject()
{
}

void US2CNotifyRoomMemberMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CNotifyRoomMemberMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CNotifyRoomMemberMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// RoomId start

int64 US2CNotifyRoomMemberMsgObject::GetRoomId() const
{
    return ProtobufMessage.roomid();
}

void US2CNotifyRoomMemberMsgObject::SetRoomId(int64 Value)
{
    ProtobufMessage.set_roomid(Value);
}
// RoomId end


// RoomMemberInfoList start

int32 US2CNotifyRoomMemberMsgObject::SizeRoomMemberInfoList()
{
    return ProtobufMessage.roommemberinfolist().size();
}

bool US2CNotifyRoomMemberMsgObject::EmptyRoomMemberInfoList()
{
    return ProtobufMessage.roommemberinfolist().empty();
}

URoomMemberInfoObject* US2CNotifyRoomMemberMsgObject::AddRoomMemberInfoList()
{
    auto Message = ProtobufMessage.mutable_roommemberinfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, URoomMemberInfoObject::StaticClass());
    auto Obj = Cast<URoomMemberInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CNotifyRoomMemberMsgObject::ClearRoomMemberInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_roommemberinfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_roommemberinfolist()->Clear();
}

URoomMemberInfoObject* US2CNotifyRoomMemberMsgObject::GetRoomMemberInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_roommemberinfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, URoomMemberInfoObject::StaticClass());
    auto Obj = Cast<URoomMemberInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// RoomMemberInfoList end

