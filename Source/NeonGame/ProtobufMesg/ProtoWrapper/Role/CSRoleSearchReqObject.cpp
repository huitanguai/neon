// 自动生成，请勿修改！
#include "CSRoleSearchReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSRoleSearchReqObject::UCSRoleSearchReqObject()
{
}

void UCSRoleSearchReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSRoleSearchReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSRoleSearchReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// PlayerName start

FString UCSRoleSearchReqObject::GetPlayerName() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.playername().c_str());
}

void UCSRoleSearchReqObject::SetPlayerName(const FString& Value)
{
    ProtobufMessage.set_playername(std::string(TCHAR_TO_UTF8(*Value)));
}
// PlayerName end

