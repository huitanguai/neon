
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

FString UBaseProtobufMsgObject::GetProtoMessageName(bool bFullName) const
{
	auto *MesgPtr = const_cast<UBaseProtobufMsgObject*>(this)->GetProtobufMessage();
	if (MesgPtr != nullptr)
	{
		if (bFullName)
		{
			return FString(MesgPtr->GetDescriptor()->full_name().data());
		}
		else
		{
			return FString(MesgPtr->GetDescriptor()->name().data());
		}
	}
	
	return FString();
}


FString UBaseProtobufMsgObject::SerializeToJsonString() const
{
	auto *MesgPtr = const_cast<UBaseProtobufMsgObject*>(this)->GetProtobufMessage();
	if (MesgPtr != nullptr)
	{
		return UNeonBlueprintFunctionLibrary::MsgToString(MesgPtr);
	}
	
	return FString();
}


