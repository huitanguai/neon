// 自动生成，请勿修改！
#include "C2SModifueRoomMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SModifueRoomMsgObject::UC2SModifueRoomMsgObject()
{
}

void UC2SModifueRoomMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SModifueRoomMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SModifueRoomMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// DataType start

int32 UC2SModifueRoomMsgObject::GetDataType() const
{
    return ProtobufMessage.datatype();
}

void UC2SModifueRoomMsgObject::SetDataType(int32 Value)
{
    ProtobufMessage.set_datatype(Value);
}
// DataType end


// IntValue start

int32 UC2SModifueRoomMsgObject::GetIntValue() const
{
    return ProtobufMessage.intvalue();
}

void UC2SModifueRoomMsgObject::SetIntValue(int32 Value)
{
    ProtobufMessage.set_intvalue(Value);
}
// IntValue end


// StrValue start

FString UC2SModifueRoomMsgObject::GetStrValue() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.strvalue().c_str());
}

void UC2SModifueRoomMsgObject::SetStrValue(const FString& Value)
{
    ProtobufMessage.set_strvalue(std::string(TCHAR_TO_UTF8(*Value)));
}
// StrValue end

