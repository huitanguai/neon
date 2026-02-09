// 自动生成，请勿修改！
#include "S2CNtyGameBeginMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CNtyGameBeginMsgObject::US2CNtyGameBeginMsgObject()
{
}

void US2CNtyGameBeginMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CNtyGameBeginMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CNtyGameBeginMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// DSInfo start

UDSInfoObject* US2CNtyGameBeginMsgObject::MutableDSInfo()
{
    auto Msg = ProtobufMessage.mutable_dsinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UDSInfoObject::StaticClass());
    auto Obj = Cast<UDSInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// DSInfo end


// PlayerInfoList start

int32 US2CNtyGameBeginMsgObject::SizePlayerInfoList()
{
    return ProtobufMessage.playerinfolist().size();
}

bool US2CNtyGameBeginMsgObject::EmptyPlayerInfoList()
{
    return ProtobufMessage.playerinfolist().empty();
}

UPlayerInfoObject* US2CNtyGameBeginMsgObject::AddPlayerInfoList()
{
    auto Message = ProtobufMessage.mutable_playerinfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UPlayerInfoObject::StaticClass());
    auto Obj = Cast<UPlayerInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CNtyGameBeginMsgObject::ClearPlayerInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_playerinfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_playerinfolist()->Clear();
}

UPlayerInfoObject* US2CNtyGameBeginMsgObject::GetPlayerInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_playerinfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UPlayerInfoObject::StaticClass());
    auto Obj = Cast<UPlayerInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// PlayerInfoList end

