// 自动生成，请勿修改！
#include "CSChatNewFriendMsgRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSChatNewFriendMsgRspObject::UCSChatNewFriendMsgRspObject()
{
}

void UCSChatNewFriendMsgRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSChatNewFriendMsgRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSChatNewFriendMsgRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// error_code start

int32 UCSChatNewFriendMsgRspObject::Geterror_code() const
{
    return ProtobufMessage.error_code();
}

void UCSChatNewFriendMsgRspObject::Seterror_code(int32 Value)
{
    ProtobufMessage.set_error_code(Value);
}
// error_code end


// count_list start

int32 UCSChatNewFriendMsgRspObject::Sizecount_list()
{
    return ProtobufMessage.count_list().size();
}

bool UCSChatNewFriendMsgRspObject::Emptycount_list()
{
    return ProtobufMessage.count_list().empty();
}

UFriendChatMsgCountObject* UCSChatNewFriendMsgRspObject::Addcount_list()
{
    auto Message = ProtobufMessage.mutable_count_list()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UFriendChatMsgCountObject::StaticClass());
    auto Obj = Cast<UFriendChatMsgCountObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSChatNewFriendMsgRspObject::Clearcount_list()
{
    for (auto& Iter : *ProtobufMessage.mutable_count_list())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_count_list()->Clear();
}

UFriendChatMsgCountObject* UCSChatNewFriendMsgRspObject::Getcount_list(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_count_list()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UFriendChatMsgCountObject::StaticClass());
    auto Obj = Cast<UFriendChatMsgCountObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// count_list end

