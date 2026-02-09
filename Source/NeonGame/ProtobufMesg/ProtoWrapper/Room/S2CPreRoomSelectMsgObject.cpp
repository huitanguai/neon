// 自动生成，请勿修改！
#include "S2CPreRoomSelectMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CPreRoomSelectMsgObject::US2CPreRoomSelectMsgObject()
{
}

void US2CPreRoomSelectMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CPreRoomSelectMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CPreRoomSelectMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CPreRoomSelectMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CPreRoomSelectMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// Select start

int32 US2CPreRoomSelectMsgObject::GetSelect() const
{
    return ProtobufMessage.select();
}

void US2CPreRoomSelectMsgObject::SetSelect(int32 Value)
{
    ProtobufMessage.set_select(Value);
}
// Select end

