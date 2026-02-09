// 自动生成，请勿修改！
#include "CSFriendChangeNtfObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSFriendChangeNtfObject::UCSFriendChangeNtfObject()
{
}

void UCSFriendChangeNtfObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSFriendChangeNtfObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSFriendChangeNtfObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ChangeType start

int32 UCSFriendChangeNtfObject::GetChangeType() const
{
    return ProtobufMessage.changetype();
}

void UCSFriendChangeNtfObject::SetChangeType(int32 Value)
{
    ProtobufMessage.set_changetype(Value);
}
// ChangeType end


// ChangeFriendInfo start

UFriendInfoObject* UCSFriendChangeNtfObject::MutableChangeFriendInfo()
{
    auto Msg = ProtobufMessage.mutable_changefriendinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UFriendInfoObject::StaticClass());
    auto Obj = Cast<UFriendInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// ChangeFriendInfo end

