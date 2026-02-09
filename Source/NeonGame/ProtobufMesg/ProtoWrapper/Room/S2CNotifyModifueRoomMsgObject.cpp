// 自动生成，请勿修改！
#include "S2CNotifyModifueRoomMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CNotifyModifueRoomMsgObject::US2CNotifyModifueRoomMsgObject()
{
}

void US2CNotifyModifueRoomMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CNotifyModifueRoomMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CNotifyModifueRoomMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// RoomInfo start

URoomInfoObject* US2CNotifyModifueRoomMsgObject::MutableRoomInfo()
{
    auto Msg = ProtobufMessage.mutable_roominfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, URoomInfoObject::StaticClass());
    auto Obj = Cast<URoomInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// RoomInfo end

