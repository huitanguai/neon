// 自动生成，请勿修改！
#include "CSQueryCharacterListRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSQueryCharacterListRspObject::UCSQueryCharacterListRspObject()
{
}

void UCSQueryCharacterListRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSQueryCharacterListRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSQueryCharacterListRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSQueryCharacterListRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSQueryCharacterListRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// CharacterInfoList start

int32 UCSQueryCharacterListRspObject::SizeCharacterInfoList()
{
    return ProtobufMessage.characterinfolist().size();
}

bool UCSQueryCharacterListRspObject::EmptyCharacterInfoList()
{
    return ProtobufMessage.characterinfolist().empty();
}

UCharacterInfoObject* UCSQueryCharacterListRspObject::AddCharacterInfoList()
{
    auto Message = ProtobufMessage.mutable_characterinfolist()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UCharacterInfoObject::StaticClass());
    auto Obj = Cast<UCharacterInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void UCSQueryCharacterListRspObject::ClearCharacterInfoList()
{
    for (auto& Iter : *ProtobufMessage.mutable_characterinfolist())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_characterinfolist()->Clear();
}

UCharacterInfoObject* UCSQueryCharacterListRspObject::GetCharacterInfoList(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_characterinfolist()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UCharacterInfoObject::StaticClass());
    auto Obj = Cast<UCharacterInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// CharacterInfoList end

