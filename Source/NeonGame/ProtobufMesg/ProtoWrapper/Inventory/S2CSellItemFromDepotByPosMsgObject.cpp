// 自动生成，请勿修改！
#include "S2CSellItemFromDepotByPosMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CSellItemFromDepotByPosMsgObject::US2CSellItemFromDepotByPosMsgObject()
{
}

void US2CSellItemFromDepotByPosMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CSellItemFromDepotByPosMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CSellItemFromDepotByPosMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CSellItemFromDepotByPosMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CSellItemFromDepotByPosMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// ItemCfgID start

int32 US2CSellItemFromDepotByPosMsgObject::GetItemCfgID() const
{
    return ProtobufMessage.itemcfgid();
}

void US2CSellItemFromDepotByPosMsgObject::SetItemCfgID(int32 Value)
{
    ProtobufMessage.set_itemcfgid(Value);
}
// ItemCfgID end


// SellCount start

int32 US2CSellItemFromDepotByPosMsgObject::GetSellCount() const
{
    return ProtobufMessage.sellcount();
}

void US2CSellItemFromDepotByPosMsgObject::SetSellCount(int32 Value)
{
    ProtobufMessage.set_sellcount(Value);
}
// SellCount end

