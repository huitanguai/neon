// 自动生成，请勿修改！
#include "S2CModifyPlayerNameMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CModifyPlayerNameMsgObject::US2CModifyPlayerNameMsgObject()
{
}

void US2CModifyPlayerNameMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CModifyPlayerNameMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CModifyPlayerNameMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CModifyPlayerNameMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CModifyPlayerNameMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// NickName start

FString US2CModifyPlayerNameMsgObject::GetNickName() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.nickname().c_str());
}

void US2CModifyPlayerNameMsgObject::SetNickName(const FString& Value)
{
    ProtobufMessage.set_nickname(std::string(TCHAR_TO_UTF8(*Value)));
}
// NickName end

