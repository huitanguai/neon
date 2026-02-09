// 自动生成，请勿修改！
#include "CSReportPcgStepReqObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"

UCSReportPcgStepReqObject::UCSReportPcgStepReqObject()
{
}

void UCSReportPcgStepReqObject::PostInitProperties()
{
    Super::PostInitProperties();
    if (!ObjectCache)
    {
        ObjectCache = NewObject<UProtoWrapperCache>(this);
        ObjectCache->SetOuterObject(this);
    }
}

bool UCSReportPcgStepReqObject::ParseFromTArray(const TArray<uint8>& Data, int32 Size)
{
    return ProtobufMessage.ParseFromArray(Data.GetData(), Size);
}

TArray<uint8> UCSReportPcgStepReqObject::SerializeToTArray()
{
    TArray<uint8> Result;
    int32 Size = ProtobufMessage.ByteSizeLong();
    Result.SetNumUninitialized(Size);
    ProtobufMessage.SerializeToArray(Result.GetData(), Size);
    return Result;
}

// Step start

int32 UCSReportPcgStepReqObject::GetStep() const
{
    return ProtobufMessage.step();
}

void UCSReportPcgStepReqObject::SetStep(int32 Value)
{
    ProtobufMessage.set_step(Value);
}
// Step end


// Progress start

int32 UCSReportPcgStepReqObject::GetProgress() const
{
    return ProtobufMessage.progress();
}

void UCSReportPcgStepReqObject::SetProgress(int32 Value)
{
    ProtobufMessage.set_progress(Value);
}
// Progress end

