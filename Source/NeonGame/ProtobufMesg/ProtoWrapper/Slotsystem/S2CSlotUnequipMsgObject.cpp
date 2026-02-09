// 自动生成，请勿修改！
#include "S2CSlotUnequipMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CSlotUnequipMsgObject::US2CSlotUnequipMsgObject()
{
}

void US2CSlotUnequipMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CSlotUnequipMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CSlotUnequipMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CSlotUnequipMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CSlotUnequipMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end

