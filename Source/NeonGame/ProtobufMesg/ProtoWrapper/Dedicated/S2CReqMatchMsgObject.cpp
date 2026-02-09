// 自动生成，请勿修改！
#include "S2CReqMatchMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CReqMatchMsgObject::US2CReqMatchMsgObject()
{
}

void US2CReqMatchMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CReqMatchMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CReqMatchMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CReqMatchMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CReqMatchMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// PlayerUid start

int64 US2CReqMatchMsgObject::GetPlayerUid() const
{
    return ProtobufMessage.playeruid();
}

void US2CReqMatchMsgObject::SetPlayerUid(int64 Value)
{
    ProtobufMessage.set_playeruid(Value);
}
// PlayerUid end


// DSInfo start

UDSInfoObject* US2CReqMatchMsgObject::MutableDSInfo()
{
    auto Msg = ProtobufMessage.mutable_dsinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UDSInfoObject::StaticClass());
    auto Obj = Cast<UDSInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// DSInfo end

