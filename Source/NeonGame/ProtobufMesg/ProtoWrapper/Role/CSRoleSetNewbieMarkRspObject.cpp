// 自动生成，请勿修改！
#include "CSRoleSetNewbieMarkRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSRoleSetNewbieMarkRspObject::UCSRoleSetNewbieMarkRspObject()
{
}

void UCSRoleSetNewbieMarkRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSRoleSetNewbieMarkRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSRoleSetNewbieMarkRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSRoleSetNewbieMarkRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSRoleSetNewbieMarkRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end

