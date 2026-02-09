// 自动生成，请勿修改！
#include "S2CDSNtyPullUpMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CDSNtyPullUpMsgObject::US2CDSNtyPullUpMsgObject()
{
}

void US2CDSNtyPullUpMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CDSNtyPullUpMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CDSNtyPullUpMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CDSNtyPullUpMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CDSNtyPullUpMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// DSID start

int32 US2CDSNtyPullUpMsgObject::GetDSID() const
{
    return ProtobufMessage.dsid();
}

void US2CDSNtyPullUpMsgObject::SetDSID(int32 Value)
{
    ProtobufMessage.set_dsid(Value);
}
// DSID end


// IP start

FString US2CDSNtyPullUpMsgObject::GetIP() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.ip().c_str());
}

void US2CDSNtyPullUpMsgObject::SetIP(const FString& Value)
{
    ProtobufMessage.set_ip(std::string(TCHAR_TO_UTF8(*Value)));
}
// IP end


// Port start

int32 US2CDSNtyPullUpMsgObject::GetPort() const
{
    return ProtobufMessage.port();
}

void US2CDSNtyPullUpMsgObject::SetPort(int32 Value)
{
    ProtobufMessage.set_port(Value);
}
// Port end


// UniqueId start

FString US2CDSNtyPullUpMsgObject::GetUniqueId() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.uniqueid().c_str());
}

void US2CDSNtyPullUpMsgObject::SetUniqueId(const FString& Value)
{
    ProtobufMessage.set_uniqueid(std::string(TCHAR_TO_UTF8(*Value)));
}
// UniqueId end


// Pid start

FString US2CDSNtyPullUpMsgObject::GetPid() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.pid().c_str());
}

void US2CDSNtyPullUpMsgObject::SetPid(const FString& Value)
{
    ProtobufMessage.set_pid(std::string(TCHAR_TO_UTF8(*Value)));
}
// Pid end


// RoomInfo start

URoomInfoObject* US2CDSNtyPullUpMsgObject::MutableRoomInfo()
{
    auto Msg = ProtobufMessage.mutable_roominfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, URoomInfoObject::StaticClass());
    auto Obj = Cast<URoomInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// RoomInfo end


// RoomMemberInfoList start

int32 US2CDSNtyPullUpMsgObject::SizeRoomMemberInfoList()
{
    return ProtobufMessage.roommemberinfolist().size();
}

bool US2CDSNtyPullUpMsgObject::EmptyRoomMemberInfoList()
{
    return ProtobufMessage.roommemberinfolist().empty();
}

URoomMemberInfoObject* US2CDSNtyPullUpMsgObject::AddRoomMemberInfoList()
{
    auto Message = ProtobufMessage.mutable_roommemberinfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, URoomMemberInfoObject::StaticClass());
    auto Obj = Cast<URoomMemberInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CDSNtyPullUpMsgObject::ClearRoomMemberInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_roommemberinfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_roommemberinfolist()->Clear();
}

URoomMemberInfoObject* US2CDSNtyPullUpMsgObject::GetRoomMemberInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_roommemberinfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, URoomMemberInfoObject::StaticClass());
    auto Obj = Cast<URoomMemberInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// RoomMemberInfoList end


// RoomLogFullPath start

FString US2CDSNtyPullUpMsgObject::GetRoomLogFullPath() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.roomlogfullpath().c_str());
}

void US2CDSNtyPullUpMsgObject::SetRoomLogFullPath(const FString& Value)
{
    ProtobufMessage.set_roomlogfullpath(std::string(TCHAR_TO_UTF8(*Value)));
}
// RoomLogFullPath end

