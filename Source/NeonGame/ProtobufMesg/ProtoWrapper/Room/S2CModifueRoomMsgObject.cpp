// 自动生成，请勿修改！
#include "S2CModifueRoomMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CModifueRoomMsgObject::US2CModifueRoomMsgObject()
{
}

void US2CModifueRoomMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CModifueRoomMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CModifueRoomMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CModifueRoomMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CModifueRoomMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// DataType start

int32 US2CModifueRoomMsgObject::GetDataType() const
{
    return ProtobufMessage.datatype();
}

void US2CModifueRoomMsgObject::SetDataType(int32 Value)
{
    ProtobufMessage.set_datatype(Value);
}
// DataType end


// IntValue start

int32 US2CModifueRoomMsgObject::GetIntValue() const
{
    return ProtobufMessage.intvalue();
}

void US2CModifueRoomMsgObject::SetIntValue(int32 Value)
{
    ProtobufMessage.set_intvalue(Value);
}
// IntValue end


// StrValue start

FString US2CModifueRoomMsgObject::GetStrValue() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.strvalue().c_str());
}

void US2CModifueRoomMsgObject::SetStrValue(const FString& Value)
{
    ProtobufMessage.set_strvalue(std::string(TCHAR_TO_UTF8(*Value)));
}
// StrValue end

