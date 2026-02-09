// 自动生成，请勿修改！
#include "CSRoleSearchRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSRoleSearchRspObject::UCSRoleSearchRspObject()
{
}

void UCSRoleSearchRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSRoleSearchRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSRoleSearchRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSRoleSearchRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSRoleSearchRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// RoleInfo start

UAccountRoleInfoObject* UCSRoleSearchRspObject::MutableRoleInfo()
{
    auto Msg = ProtobufMessage.mutable_roleinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UAccountRoleInfoObject::StaticClass());
    auto Obj = Cast<UAccountRoleInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// RoleInfo end


// SearchResult start

int32 UCSRoleSearchRspObject::GetSearchResult() const
{
    return ProtobufMessage.searchresult();
}

void UCSRoleSearchRspObject::SetSearchResult(int32 Value)
{
    ProtobufMessage.set_searchresult(Value);
}
// SearchResult end

