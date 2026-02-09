// 自动生成，请勿修改！
#include "S2CTestPbMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

US2CTestPbMsgObject::US2CTestPbMsgObject()
{
}

void US2CTestPbMsgObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool US2CTestPbMsgObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> US2CTestPbMsgObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 US2CTestPbMsgObject::GetErrorCode() const
{
    return ProtobufMessage.errorcode();
}

void US2CTestPbMsgObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(Value);
}
// ErrorCode end


// UserInfo start

UAccountRoleInfoObject* US2CTestPbMsgObject::MutableUserInfo()
{
    auto Msg = ProtobufMessage.mutable_userinfo();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UAccountRoleInfoObject::StaticClass());
    auto Obj = Cast<UAccountRoleInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// UserInfo end


// MapTest start

TArray<int32> US2CTestPbMsgObject::GetMapTestKeys()
{
    TArray<int32> Result;
    for (const auto& Iter : ProtobufMessage.maptest())
    {
        Result.Add(Iter.first);
    }
    return Result;
}

int32 US2CTestPbMsgObject::GetMapTestValue(const int32 Key)
{
    return ProtobufMessage.mutable_maptest()->at(Key);
}

void US2CTestPbMsgObject::SetMapTestValue(const int32 Key, const int32 Value)
{
    (*ProtobufMessage.mutable_maptest())[Key] = Value;
}

bool US2CTestPbMsgObject::EmptyMapTest()
{
    return ProtobufMessage.maptest().empty();
}

void US2CTestPbMsgObject::ClearMapTest()
{
    ProtobufMessage.mutable_maptest()->clear();
}


bool US2CTestPbMsgObject::ContainsMapTest(int32 Key)
{
    return ProtobufMessage.maptest().contains(Key);
}
// MapTest end


// MapUser start

TArray<int32> US2CTestPbMsgObject::GetMapUserKeys()
{
    TArray<int32> Result;
    for (const auto& Iter : ProtobufMessage.mapuser())
    {
        Result.Add(Iter.first);
    }
    return Result;
}

UAccountRoleInfoObject* US2CTestPbMsgObject::GetMapUserValue(const int32 Key)
{
    auto& Msg = ProtobufMessage.mutable_mapuser()->at(Key);
    auto RawObj = ObjectCache->GetOrCreate(&Msg, UAccountRoleInfoObject::StaticClass());
    auto Obj = Cast<UAccountRoleInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Msg);
    return Obj;
}

UAccountRoleInfoObject* US2CTestPbMsgObject::InsertMapUser(const int32 Key)
{
    (*ProtobufMessage.mutable_mapuser())[Key];
    auto Msg = &ProtobufMessage.mutable_mapuser()->at(Key);
    auto RawObj = ObjectCache->GetOrCreate(Msg, UAccountRoleInfoObject::StaticClass());
    auto Obj = Cast<UAccountRoleInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}

bool US2CTestPbMsgObject::EmptyMapUser()
{
    return ProtobufMessage.mapuser().empty();
}

void US2CTestPbMsgObject::ClearMapUser()
{
    for (auto& Iter : *ProtobufMessage.mutable_mapuser())
    {
        ObjectCache->DeleteCache(&Iter.second);
    }
    ProtobufMessage.mutable_mapuser()->clear();
}


bool US2CTestPbMsgObject::ContainsMapUser(int32 Key)
{
    return ProtobufMessage.mapuser().contains(Key);
}
// MapUser end


// RepeatedInt start

int32 US2CTestPbMsgObject::SizeRepeatedInt()
{
    return ProtobufMessage.repeatedint().size();
}

bool US2CTestPbMsgObject::EmptyRepeatedInt()
{
    return ProtobufMessage.repeatedint().empty();
}

void US2CTestPbMsgObject::AddRepeatedInt(int32 Value)
{
    ProtobufMessage.mutable_repeatedint()->Add(Value);
}

void US2CTestPbMsgObject::ClearRepeatedInt()
{
    ProtobufMessage.mutable_repeatedint()->Clear();
}

int32 US2CTestPbMsgObject::GetRepeatedInt(const int32 Index)
{
    return ProtobufMessage.repeatedint().at(Index);
}
// RepeatedInt end


// RepeatedUserInfo start

int32 US2CTestPbMsgObject::SizeRepeatedUserInfo()
{
    return ProtobufMessage.repeateduserinfo().size();
}

bool US2CTestPbMsgObject::EmptyRepeatedUserInfo()
{
    return ProtobufMessage.repeateduserinfo().empty();
}

UAccountRoleInfoObject* US2CTestPbMsgObject::AddRepeatedUserInfo()
{
    auto Message = ProtobufMessage.mutable_repeateduserinfo()->Add();
    auto RawObj = ObjectCache->GetOrCreate(Message, UAccountRoleInfoObject::StaticClass());
    auto Obj = Cast<UAccountRoleInfoObject>(RawObj);
    Obj->SetProtobufMessage(Message);
    return Obj;
}

void US2CTestPbMsgObject::ClearRepeatedUserInfo()
{
    for (auto& Iter : *ProtobufMessage.mutable_repeateduserinfo())
    {
        ObjectCache->DeleteCache(&Iter);
    }
    ProtobufMessage.mutable_repeateduserinfo()->Clear();
}

UAccountRoleInfoObject* US2CTestPbMsgObject::GetRepeatedUserInfo(int32 Index)
{
    auto& Ref = ProtobufMessage.mutable_repeateduserinfo()->at(Index);
    auto RawObj = ObjectCache->GetOrCreate(&Ref, UAccountRoleInfoObject::StaticClass());
    auto Obj = Cast<UAccountRoleInfoObject>(RawObj);
    Obj->SetProtobufMessage(&Ref);
    return Obj;
}
// RepeatedUserInfo end


// testopt start

bool US2CTestPbMsgObject::Hastestopt()
{
    return ProtobufMessage.has_testopt();
}

int32 US2CTestPbMsgObject::Gettestopt()
{
    return ProtobufMessage.testopt();
}

void US2CTestPbMsgObject::Settestopt(int32 Value)
{
    ProtobufMessage.set_testopt(Value);
}

void US2CTestPbMsgObject::Cleartestopt()
{
    ProtobufMessage.clear_testopt();
}
// testopt end


// TestOptUser start

bool US2CTestPbMsgObject::HasTestOptUser()
{
    return ProtobufMessage.has_testoptuser();
}

UAccountRoleInfoObject* US2CTestPbMsgObject::MutableTestOptUser()
{
    auto Msg = ProtobufMessage.mutable_testoptuser();
    auto RawObj = ObjectCache->GetOrCreate(Msg, UAccountRoleInfoObject::StaticClass());
    auto Obj = Cast<UAccountRoleInfoObject>(RawObj);
    Obj->SetProtobufMessage(Msg);
    return Obj;
}
// TestOptUser end


// TestByte start

TArray<uint8> US2CTestPbMsgObject::GetTestByte()
{
    TArray<uint8> Result;
    Result.Append(reinterpret_cast<const uint8*>(ProtobufMessage.testbyte().data()), 
                  ProtobufMessage.testbyte().size());
    return Result;
}

void US2CTestPbMsgObject::SetTestByte(const TArray<uint8>& Value)
{
    ProtobufMessage.set_testbyte(reinterpret_cast<const char*>(Value.GetData()), Value.Num());
}
// TestByte end


// TestStr start

FString US2CTestPbMsgObject::GetTestStr() const
{
    return UTF8_TO_TCHAR(ProtobufMessage.teststr().c_str());
}

void US2CTestPbMsgObject::SetTestStr(const FString& Value)
{
    ProtobufMessage.set_teststr(std::string(TCHAR_TO_UTF8(*Value)));
}
// TestStr end

