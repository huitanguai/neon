// 自动生成，请勿修改！
#include "C2SReqMatchMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SReqMatchMsgObject::UC2SReqMatchMsgObject()
{
}

void UC2SReqMatchMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SReqMatchMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SReqMatchMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// PlayerUid start

int64 UC2SReqMatchMsgObject::GetPlayerUid() const
{
    return ProtobufMessage.playeruid();
}

void UC2SReqMatchMsgObject::SetPlayerUid(int64 Value)
{
    ProtobufMessage.set_playeruid(Value);
}
// PlayerUid end

