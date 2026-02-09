// 自动生成，请勿修改！
#include "CSFriendQueryDataRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendQueryDataRspObject::UCSFriendQueryDataRspObject()
{
}

void UCSFriendQueryDataRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendQueryDataRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendQueryDataRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSFriendQueryDataRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSFriendQueryDataRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// FriendInfoList start

int32 UCSFriendQueryDataRspObject::SizeFriendInfoList()
{
    return ProtobufMessage.friendinfolist().size();
}

bool UCSFriendQueryDataRspObject::EmptyFriendInfoList()
{
    return ProtobufMessage.friendinfolist().empty();
}

UFriendInfoObject* UCSFriendQueryDataRspObject::AddFriendInfoList()
{
    auto Message = ProtobufMessage.mutable_friendinfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UFriendInfoObject::StaticClass());
    auto Obj = Cast<UFriendInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSFriendQueryDataRspObject::ClearFriendInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_friendinfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_friendinfolist()->Clear();
}

UFriendInfoObject* UCSFriendQueryDataRspObject::GetFriendInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_friendinfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UFriendInfoObject::StaticClass());
    auto Obj = Cast<UFriendInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// FriendInfoList end

