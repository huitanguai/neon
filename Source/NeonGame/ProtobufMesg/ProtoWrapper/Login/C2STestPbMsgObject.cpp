// 自动生成，请勿修改！
#include "C2STestPbMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UC2STestPbMsgObject::UC2STestPbMsgObject()
{
}

void UC2STestPbMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UC2STestPbMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UC2STestPbMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// TestStr start

FString UC2STestPbMsgObject::GetTestStr() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.teststr().c_str());
}

void UC2STestPbMsgObject::SetTestStr(const FString& Value)
{
    ProtobufMessage.set_teststr(std::string(TCHAR_TO_UTF8(*Value)));
}
// TestStr end


// TestBytes start

TArray<uint8> UC2STestPbMsgObject::GetTestBytes()
{
    TArray<uint8> Result;
    Result.Append(reinterpret_cast<const uint8*>(ProtobufMessage.testbytes().data()), 
                  ProtobufMessage.testbytes().size());
    return Result;
}

void UC2STestPbMsgObject::SetTestBytes(const TArray<uint8>& Value)
{
    ProtobufMessage.set_testbytes(reinterpret_cast<const char*>(Value.GetData()), Value.Num());
}
// TestBytes end


// TestIntA start

int64 UC2STestPbMsgObject::GetTestIntA() const
{
    return ProtobufMessage.testinta();
}

void UC2STestPbMsgObject::SetTestIntA(int64 Value)
{
    ProtobufMessage.set_testinta(Value);
}
// TestIntA end


// TestInt start

int32 UC2STestPbMsgObject::GetTestInt() const
{
    return ProtobufMessage.testint();
}

void UC2STestPbMsgObject::SetTestInt(int32 Value)
{
    ProtobufMessage.set_testint(Value);
}
// TestInt end


// maptest start

TArray<int32> UC2STestPbMsgObject::GetmaptestKeys()
{
    TArray<int32> Result;
    for (const auto& Iter : ProtobufMessage.maptest())
    {
        Result.Add(Iter.first);
    }
    return Result;
}

int32 UC2STestPbMsgObject::GetmaptestValue(const int32 Key)
{
    return ProtobufMessage.mutable_maptest()->at(Key);
}

void UC2STestPbMsgObject::SetmaptestValue(const int32 Key, const int32 Value)
{
    (*ProtobufMessage.mutable_maptest())[Key] = Value;
}

bool UC2STestPbMsgObject::Emptymaptest()
{
    return ProtobufMessage.maptest().empty();
}

void UC2STestPbMsgObject::Clearmaptest()
{
    ProtobufMessage.mutable_maptest()->clear();
}


bool UC2STestPbMsgObject::Containsmaptest(int32 Key)
{
    return ProtobufMessage.maptest().contains(Key);
}
// maptest end


// repeatedInt start

int32 UC2STestPbMsgObject::SizerepeatedInt()
{
    return ProtobufMessage.repeatedint().size();
}

bool UC2STestPbMsgObject::EmptyrepeatedInt()
{
    return ProtobufMessage.repeatedint().empty();
}

void UC2STestPbMsgObject::AddrepeatedInt(int32 Value)
{
    ProtobufMessage.mutable_repeatedint()->Add(Value);
}

void UC2STestPbMsgObject::ClearrepeatedInt()
{
    ProtobufMessage.mutable_repeatedint()->Clear();
}

int32 UC2STestPbMsgObject::GetrepeatedInt(const int32 Index)
{
    return ProtobufMessage.repeatedint().at(Index);
}
// repeatedInt end


// testopt start

bool UC2STestPbMsgObject::Hastestopt()
{
    return ProtobufMessage.has_testopt();
}

int32 UC2STestPbMsgObject::Gettestopt()
{
    return ProtobufMessage.testopt();
}

void UC2STestPbMsgObject::Settestopt(int32 Value)
{
    ProtobufMessage.set_testopt(Value);
}

void UC2STestPbMsgObject::Cleartestopt()
{
    ProtobufMessage.clear_testopt();
}
// testopt end

