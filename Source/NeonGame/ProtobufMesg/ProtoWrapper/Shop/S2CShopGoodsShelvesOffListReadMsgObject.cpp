// 自动生成，请勿修改！
#include "S2CShopGoodsShelvesOffListReadMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CShopGoodsShelvesOffListReadMsgObject::US2CShopGoodsShelvesOffListReadMsgObject()
{
}

void US2CShopGoodsShelvesOffListReadMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CShopGoodsShelvesOffListReadMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CShopGoodsShelvesOffListReadMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CShopGoodsShelvesOffListReadMsgObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void US2CShopGoodsShelvesOffListReadMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// GoodsIDList start

int32 US2CShopGoodsShelvesOffListReadMsgObject::SizeGoodsIDList()
{
    return ProtobufMessage.goodsidlist().size();
}

bool US2CShopGoodsShelvesOffListReadMsgObject::EmptyGoodsIDList()
{
    return ProtobufMessage.goodsidlist().empty();
}

void US2CShopGoodsShelvesOffListReadMsgObject::AddGoodsIDList(int32 Value)
{
    ProtobufMessage.mutable_goodsidlist()->Add(Value);
}

void US2CShopGoodsShelvesOffListReadMsgObject::ClearGoodsIDList()
{
    ProtobufMessage.mutable_goodsidlist()->Clear();
}

int32 US2CShopGoodsShelvesOffListReadMsgObject::GetGoodsIDList(const int32 Index)
{
    return ProtobufMessage.goodsidlist().at(Index);
}
// GoodsIDList end

