// 自动生成，请勿修改！
#include "CSReportPcgStepRspObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSReportPcgStepRspObject::UCSReportPcgStepRspObject()
{
}

void UCSReportPcgStepRspObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSReportPcgStepRspObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSReportPcgStepRspObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// ErrorCode start

int32 UCSReportPcgStepRspObject::GetErrorCode()
{
    return static_cast<int32>(ProtobufMessage.errorcode());
}

void UCSReportPcgStepRspObject::SetErrorCode(int32 Value)
{
    ProtobufMessage.set_errorcode(static_cast<PBMsg::ErrorCode>(Value));
}
// ErrorCode end


// Step start

int32 UCSReportPcgStepRspObject::GetStep() const
{
    return ProtobufMessage.step();
}

void UCSReportPcgStepRspObject::SetStep(int32 Value)
{
    ProtobufMessage.set_step(Value);
}
// Step end


// Progress start

int32 UCSReportPcgStepRspObject::GetProgress() const
{
    return ProtobufMessage.progress();
}

void UCSReportPcgStepRspObject::SetProgress(int32 Value)
{
    ProtobufMessage.set_progress(Value);
}
// Progress end

