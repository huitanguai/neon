// 自动生成，请勿修改！
#include "CSFriendStatusNtfObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendStatusNtfObject::UCSFriendStatusNtfObject()
{
}

void UCSFriendStatusNtfObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendStatusNtfObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendStatusNtfObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// FriendInfo start

UFriendInfoObject* UCSFriendStatusNtfObject::MutableFriendInfo()
{
    auto Msg = ProtobufMessage.mutable_friendinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UFriendInfoObject::StaticClass());
    auto Obj = Cast<UFriendInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// FriendInfo end

