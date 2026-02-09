// 自动生成，请勿修改！
#include "S2CServerCheatMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CServerCheatMsgObject::US2CServerCheatMsgObject()
{
}

void US2CServerCheatMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CServerCheatMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CServerCheatMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CServerCheatMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CServerCheatMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end

