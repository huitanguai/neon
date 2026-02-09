// 自动生成，请勿修改！
#include "C2SCharacterSelectMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SCharacterSelectMsgObject::UC2SCharacterSelectMsgObject()
{
}

void UC2SCharacterSelectMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SCharacterSelectMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SCharacterSelectMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// CharacterConfigID start

int32 UC2SCharacterSelectMsgObject::GetCharacterConfigID() const
{
    return ProtobufMessage.characterconfigid();
}

void UC2SCharacterSelectMsgObject::SetCharacterConfigID(int32 Value)
{
    ProtobufMessage.set_characterconfigid(Value);
}
// CharacterConfigID end

