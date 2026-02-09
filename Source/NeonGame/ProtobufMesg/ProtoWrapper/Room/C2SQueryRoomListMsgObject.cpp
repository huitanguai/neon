// 自动生成，请勿修改！
#include "C2SQueryRoomListMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2SQueryRoomListMsgObject::UC2SQueryRoomListMsgObject()
{
}

void UC2SQueryRoomListMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2SQueryRoomListMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2SQueryRoomListMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// Difficulty start

int32 UC2SQueryRoomListMsgObject::GetDifficulty() const
{
    return ProtobufMessage.difficulty();
}

void UC2SQueryRoomListMsgObject::SetDifficulty(int32 Value)
{
    ProtobufMessage.set_difficulty(Value);
}
// Difficulty end


// DSVersionFlag start

FString UC2SQueryRoomListMsgObject::GetDSVersionFlag() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.dsversionflag().c_str());
}

void UC2SQueryRoomListMsgObject::SetDSVersionFlag(const FString& Value)
{
    ProtobufMessage.set_dsversionflag(std::string(TCHAR_TO_UTF8(*Value)));
}
// DSVersionFlag end


// BuildType start

FString UC2SQueryRoomListMsgObject::GetBuildType() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.buildtype().c_str());
}

void UC2SQueryRoomListMsgObject::SetBuildType(const FString& Value)
{
    ProtobufMessage.set_buildtype(std::string(TCHAR_TO_UTF8(*Value)));
}
// BuildType end

