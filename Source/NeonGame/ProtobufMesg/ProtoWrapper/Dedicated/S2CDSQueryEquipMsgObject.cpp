// 自动生成，请勿修改！
#include "S2CDSQueryEquipMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CDSQueryEquipMsgObject::US2CDSQueryEquipMsgObject()
{
}

void US2CDSQueryEquipMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CDSQueryEquipMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CDSQueryEquipMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CDSQueryEquipMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CDSQueryEquipMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// PlayerUidList start

int32 US2CDSQueryEquipMsgObject::SizePlayerUidList()
{
    return ProtobufMessage.playeruidlist().size();
}

bool US2CDSQueryEquipMsgObject::EmptyPlayerUidList()
{
    return ProtobufMessage.playeruidlist().empty();
}

void US2CDSQueryEquipMsgObject::AddPlayerUidList(int64 Value)
{
    ProtobufMessage.mutable_playeruidlist()->Add(Value);
}

void US2CDSQueryEquipMsgObject::ClearPlayerUidList()
{
    ProtobufMessage.mutable_playeruidlist()->Clear();
}

int64 US2CDSQueryEquipMsgObject::GetPlayerUidList(const int32 Index)
{
    return ProtobufMessage.playeruidlist().at(Index);
}
// PlayerUidList end

