// 自动生成，请勿修改！
#include "C2SDSQueryEquipMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SDSQueryEquipMsgObject::UC2SDSQueryEquipMsgObject()
{
}

void UC2SDSQueryEquipMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SDSQueryEquipMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SDSQueryEquipMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// PlayerUidList start

int32 UC2SDSQueryEquipMsgObject::SizePlayerUidList()
{
    return ProtobufMessage.playeruidlist().size();
}

bool UC2SDSQueryEquipMsgObject::EmptyPlayerUidList()
{
    return ProtobufMessage.playeruidlist().empty();
}

void UC2SDSQueryEquipMsgObject::AddPlayerUidList(int64 Value)
{
    ProtobufMessage.mutable_playeruidlist()->Add(Value);
}

void UC2SDSQueryEquipMsgObject::ClearPlayerUidList()
{
    ProtobufMessage.mutable_playeruidlist()->Clear();
}

int64 UC2SDSQueryEquipMsgObject::GetPlayerUidList(const int32 Index)
{
    return ProtobufMessage.playeruidlist().at(Index);
}
// PlayerUidList end

