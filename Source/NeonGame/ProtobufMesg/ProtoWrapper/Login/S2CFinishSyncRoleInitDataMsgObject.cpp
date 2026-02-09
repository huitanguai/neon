// 自动生成，请勿修改！
#include "S2CFinishSyncRoleInitDataMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CFinishSyncRoleInitDataMsgObject::US2CFinishSyncRoleInitDataMsgObject()
{
}

void US2CFinishSyncRoleInitDataMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CFinishSyncRoleInitDataMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CFinishSyncRoleInitDataMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CFinishSyncRoleInitDataMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CFinishSyncRoleInitDataMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end

