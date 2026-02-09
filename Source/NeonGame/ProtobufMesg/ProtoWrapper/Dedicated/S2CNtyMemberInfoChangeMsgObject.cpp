// 自动生成，请勿修改！
#include "S2CNtyMemberInfoChangeMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CNtyMemberInfoChangeMsgObject::US2CNtyMemberInfoChangeMsgObject()
{
}

void US2CNtyMemberInfoChangeMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CNtyMemberInfoChangeMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CNtyMemberInfoChangeMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// PlayerUUID start

int64 US2CNtyMemberInfoChangeMsgObject::GetPlayerUUID() const
{
    return ProtobufMessage.playeruuid();
}

void US2CNtyMemberInfoChangeMsgObject::SetPlayerUUID(int64 Value)
{
    ProtobufMessage.set_playeruuid(Value);
}
// PlayerUUID end


// EnterStatus start

int32 US2CNtyMemberInfoChangeMsgObject::GetEnterStatus() const
{
    return ProtobufMessage.enterstatus();
}

void US2CNtyMemberInfoChangeMsgObject::SetEnterStatus(int32 Value)
{
    ProtobufMessage.set_enterstatus(Value);
}
// EnterStatus end

