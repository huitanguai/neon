// 自动生成，请勿修改！
#include "S2CQueryRoomMemberMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CQueryRoomMemberMsgObject::US2CQueryRoomMemberMsgObject()
{
}

void US2CQueryRoomMemberMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CQueryRoomMemberMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CQueryRoomMemberMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CQueryRoomMemberMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CQueryRoomMemberMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// RoomId start

int64 US2CQueryRoomMemberMsgObject::GetRoomId() const
{
    return ProtobufMessage.roomid();
}

void US2CQueryRoomMemberMsgObject::SetRoomId(int64 Value)
{
    ProtobufMessage.set_roomid(Value);
}
// RoomId end


// RoomMemberInfoList start

int32 US2CQueryRoomMemberMsgObject::SizeRoomMemberInfoList()
{
    return ProtobufMessage.roommemberinfolist().size();
}

bool US2CQueryRoomMemberMsgObject::EmptyRoomMemberInfoList()
{
    return ProtobufMessage.roommemberinfolist().empty();
}

URoomMemberInfoObject* US2CQueryRoomMemberMsgObject::AddRoomMemberInfoList()
{
    auto Message = ProtobufMessage.mutable_roommemberinfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, URoomMemberInfoObject::StaticClass());
    auto Obj = Cast<URoomMemberInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CQueryRoomMemberMsgObject::ClearRoomMemberInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_roommemberinfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_roommemberinfolist()->Clear();
}

URoomMemberInfoObject* US2CQueryRoomMemberMsgObject::GetRoomMemberInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_roommemberinfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, URoomMemberInfoObject::StaticClass());
    auto Obj = Cast<URoomMemberInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// RoomMemberInfoList end

