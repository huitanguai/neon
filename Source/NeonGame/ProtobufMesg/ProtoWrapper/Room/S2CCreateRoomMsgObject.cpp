// 自动生成，请勿修改！
#include "S2CCreateRoomMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CCreateRoomMsgObject::US2CCreateRoomMsgObject()
{
}

void US2CCreateRoomMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CCreateRoomMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CCreateRoomMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CCreateRoomMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CCreateRoomMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// RoomInfo start

URoomInfoObject* US2CCreateRoomMsgObject::MutableRoomInfo()
{
    auto Msg = ProtobufMessage.mutable_roominfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, URoomInfoObject::StaticClass());
    auto Obj = Cast<URoomInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// RoomInfo end


// SpecifyDSIP start

FString US2CCreateRoomMsgObject::GetSpecifyDSIP() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.specifydsip().c_str());
}

void US2CCreateRoomMsgObject::SetSpecifyDSIP(const FString& Value)
{
    ProtobufMessage.set_specifydsip(std::string(TCHAR_TO_UTF8(*Value)));
}
// SpecifyDSIP end


// SpecifyDSPort start

int32 US2CCreateRoomMsgObject::GetSpecifyDSPort() const
{
    return ProtobufMessage.specifydsport();
}

void US2CCreateRoomMsgObject::SetSpecifyDSPort(int32 Value)
{
    ProtobufMessage.set_specifydsport(Value);
}
// SpecifyDSPort end


// DSVersionFlag start

FString US2CCreateRoomMsgObject::GetDSVersionFlag() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsversionflag().c_str());
}

void US2CCreateRoomMsgObject::SetDSVersionFlag(const FString& Value)
{
    ProtobufMessage.set_dsversionflag(std::string(TCHAR_TO_UTF8(*Value)));
}
// DSVersionFlag end


// BuildType start

FString US2CCreateRoomMsgObject::GetBuildType() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.buildtype().c_str());
}

void US2CCreateRoomMsgObject::SetBuildType(const FString& Value)
{
    ProtobufMessage.set_buildtype(std::string(TCHAR_TO_UTF8(*Value)));
}
// BuildType end


// RoomLogFullPath start

FString US2CCreateRoomMsgObject::GetRoomLogFullPath() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.roomlogfullpath().c_str());
}

void US2CCreateRoomMsgObject::SetRoomLogFullPath(const FString& Value)
{
    ProtobufMessage.set_roomlogfullpath(std::string(TCHAR_TO_UTF8(*Value)));
}
// RoomLogFullPath end


// Branch start

FString US2CCreateRoomMsgObject::GetBranch() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.branch().c_str());
}

void US2CCreateRoomMsgObject::SetBranch(const FString& Value)
{
    ProtobufMessage.set_branch(std::string(TCHAR_TO_UTF8(*Value)));
}
// Branch end


// AudioSDKToken start

FString US2CCreateRoomMsgObject::GetAudioSDKToken() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.audiosdktoken().c_str());
}

void US2CCreateRoomMsgObject::SetAudioSDKToken(const FString& Value)
{
    ProtobufMessage.set_audiosdktoken(std::string(TCHAR_TO_UTF8(*Value)));
}
// AudioSDKToken end

