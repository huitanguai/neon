// 自动生成，请勿修改！
#include "CSRoleSetNewbieMarkReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSRoleSetNewbieMarkReqObject::UCSRoleSetNewbieMarkReqObject()
{
}

void UCSRoleSetNewbieMarkReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSRoleSetNewbieMarkReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSRoleSetNewbieMarkReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// NewbieMark start

int32 UCSRoleSetNewbieMarkReqObject::GetNewbieMark() const
{
    return ProtobufMessage.newbiemark();
}

void UCSRoleSetNewbieMarkReqObject::SetNewbieMark(int32 Value)
{
    ProtobufMessage.set_newbiemark(Value);
}
// NewbieMark end

