// 自动生成，请勿修改！
#include "C2SReqStartDSMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SReqStartDSMsgObject::UC2SReqStartDSMsgObject()
{
}

void UC2SReqStartDSMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SReqStartDSMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SReqStartDSMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// DsCount start

int32 UC2SReqStartDSMsgObject::GetDsCount() const
{
    return ProtobufMessage.dscount();
}

void UC2SReqStartDSMsgObject::SetDsCount(int32 Value)
{
    ProtobufMessage.set_dscount(Value);
}
// DsCount end


// SpecifyDSIP start

FString UC2SReqStartDSMsgObject::GetSpecifyDSIP() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.specifydsip().c_str());
}

void UC2SReqStartDSMsgObject::SetSpecifyDSIP(const FString& Value)
{
    ProtobufMessage.set_specifydsip(std::string(TCHAR_TO_UTF8(*Value)));
}
// SpecifyDSIP end


// SpecifyDSPort start

int32 UC2SReqStartDSMsgObject::GetSpecifyDSPort() const
{
    return ProtobufMessage.specifydsport();
}

void UC2SReqStartDSMsgObject::SetSpecifyDSPort(int32 Value)
{
    ProtobufMessage.set_specifydsport(Value);
}
// SpecifyDSPort end

