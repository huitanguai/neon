// 自动生成，请勿修改！
#include "CSChatNewFriendMsgReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSChatNewFriendMsgReqObject::UCSChatNewFriendMsgReqObject()
{
}

void UCSChatNewFriendMsgReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSChatNewFriendMsgReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSChatNewFriendMsgReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}
