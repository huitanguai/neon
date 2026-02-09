// 自动生成，请勿修改！
#include "C2SRoomStartMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SRoomStartMsgObject::UC2SRoomStartMsgObject()
{
}

void UC2SRoomStartMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SRoomStartMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SRoomStartMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// CustomMap start

FString UC2SRoomStartMsgObject::GetCustomMap() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.custommap().c_str());
}

void UC2SRoomStartMsgObject::SetCustomMap(const FString& Value)
{
    ProtobufMessage.set_custommap(std::string(TCHAR_TO_UTF8(*Value)));
}
// CustomMap end

