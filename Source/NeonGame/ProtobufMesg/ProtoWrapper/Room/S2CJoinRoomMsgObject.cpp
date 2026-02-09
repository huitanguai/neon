// 自动生成，请勿修改！
#include "S2CJoinRoomMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CJoinRoomMsgObject::US2CJoinRoomMsgObject()
{
}

void US2CJoinRoomMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CJoinRoomMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CJoinRoomMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CJoinRoomMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CJoinRoomMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// RoomInfo start

URoomInfoObject* US2CJoinRoomMsgObject::MutableRoomInfo()
{
    auto Msg = ProtobufMessage.mutable_roominfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, URoomInfoObject::StaticClass());
    auto Obj = Cast<URoomInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// RoomInfo end


// DSVersionFlag start

FString US2CJoinRoomMsgObject::GetDSVersionFlag() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsversionflag().c_str());
}

void US2CJoinRoomMsgObject::SetDSVersionFlag(const FString& Value)
{
    ProtobufMessage.set_dsversionflag(std::string(TCHAR_TO_UTF8(*Value)));
}
// DSVersionFlag end


// BuildType start

FString US2CJoinRoomMsgObject::GetBuildType() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.buildtype().c_str());
}

void US2CJoinRoomMsgObject::SetBuildType(const FString& Value)
{
    ProtobufMessage.set_buildtype(std::string(TCHAR_TO_UTF8(*Value)));
}
// BuildType end


// RoomLogFullPath start

FString US2CJoinRoomMsgObject::GetRoomLogFullPath() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.roomlogfullpath().c_str());
}

void US2CJoinRoomMsgObject::SetRoomLogFullPath(const FString& Value)
{
    ProtobufMessage.set_roomlogfullpath(std::string(TCHAR_TO_UTF8(*Value)));
}
// RoomLogFullPath end


// Branch start

FString US2CJoinRoomMsgObject::GetBranch() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.branch().c_str());
}

void US2CJoinRoomMsgObject::SetBranch(const FString& Value)
{
    ProtobufMessage.set_branch(std::string(TCHAR_TO_UTF8(*Value)));
}
// Branch end


// AudioSDKToken start

FString US2CJoinRoomMsgObject::GetAudioSDKToken() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.audiosdktoken().c_str());
}

void US2CJoinRoomMsgObject::SetAudioSDKToken(const FString& Value)
{
    ProtobufMessage.set_audiosdktoken(std::string(TCHAR_TO_UTF8(*Value)));
}
// AudioSDKToken end

