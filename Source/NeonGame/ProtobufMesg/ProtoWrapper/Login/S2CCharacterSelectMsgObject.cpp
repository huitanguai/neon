// 自动生成，请勿修改！
#include "S2CCharacterSelectMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CCharacterSelectMsgObject::US2CCharacterSelectMsgObject()
{
}

void US2CCharacterSelectMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CCharacterSelectMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CCharacterSelectMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CCharacterSelectMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CCharacterSelectMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// CharacterConfigID start

int32 US2CCharacterSelectMsgObject::GetCharacterConfigID() const
{
    return ProtobufMessage.characterconfigid();
}

void US2CCharacterSelectMsgObject::SetCharacterConfigID(int32 Value)
{
    ProtobufMessage.set_characterconfigid(Value);
}
// CharacterConfigID end

