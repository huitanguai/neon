// 自动生成，请勿修改！
#include "S2CQueryRoomListMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CQueryRoomListMsgObject::US2CQueryRoomListMsgObject()
{
}

void US2CQueryRoomListMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CQueryRoomListMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CQueryRoomListMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CQueryRoomListMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CQueryRoomListMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// Difficulty start

int32 US2CQueryRoomListMsgObject::GetDifficulty() const
{
    return ProtobufMessage.difficulty();
}

void US2CQueryRoomListMsgObject::SetDifficulty(int32 Value)
{
    ProtobufMessage.set_difficulty(Value);
}
// Difficulty end


// RoomInfoList start

int32 US2CQueryRoomListMsgObject::SizeRoomInfoList()
{
    return ProtobufMessage.roominfolist().size();
}

bool US2CQueryRoomListMsgObject::EmptyRoomInfoList()
{
    return ProtobufMessage.roominfolist().empty();
}

URoomInfoObject* US2CQueryRoomListMsgObject::AddRoomInfoList()
{
    auto Message = ProtobufMessage.mutable_roominfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, URoomInfoObject::StaticClass());
    auto Obj = Cast<URoomInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CQueryRoomListMsgObject::ClearRoomInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_roominfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_roominfolist()->Clear();
}

URoomInfoObject* US2CQueryRoomListMsgObject::GetRoomInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_roominfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, URoomInfoObject::StaticClass());
    auto Obj = Cast<URoomInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// RoomInfoList end


// LocatedRoomInfo start

URoomInfoObject* US2CQueryRoomListMsgObject::MutableLocatedRoomInfo()
{
    auto Msg = ProtobufMessage.mutable_locatedroominfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, URoomInfoObject::StaticClass());
    auto Obj = Cast<URoomInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// LocatedRoomInfo end


// MissLastRoom start

int32 US2CQueryRoomListMsgObject::GetMissLastRoom() const
{
    return ProtobufMessage.misslastroom();
}

void US2CQueryRoomListMsgObject::SetMissLastRoom(int32 Value)
{
    ProtobufMessage.set_misslastroom(Value);
}
// MissLastRoom end

