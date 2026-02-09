#include "NeonAIDeliveryTypes.h"

#include "NeonAIDeliverySubsystem.h"

bool UNeonAIDeliveryTransformGenerator::BP_GenerateTransforms_Implementation(UWorld* World, const FNeonAITransformGeneratorParam& Param, TArray<FNeonAIDeliverySpawnParam>& OutSpawnParams) const
{
	const int32 OldNum = OutSpawnParams.Num();
	GenerateTransform(World, Param, [&OutSpawnParams](const FInstancedStruct& Payload)
	{
		check(Payload.GetScriptStruct()->IsChildOf(FNeonAIDeliveryTransformPayloadBase::StaticStruct()));  
		const FNeonAIDeliveryTransformPayloadBase& MyPayload = Payload.Get<FNeonAIDeliveryTransformPayloadBase>();
		const FVector PayloadLocation = MyPayload.GetLocation();

		//const float Density = DeliverySubsystem->GetDensityAt(PayloadLocation, DensityChannel);  
		//if (Density > 0.0f)  
		{
			//const float TotalDensity = OutTransforms.IsEmpty() ? 0.0f : OutTransforms.Last().TotalDensity;  
			auto& DensityTransform = OutSpawnParams.AddDefaulted_GetRef();  
			DensityTransform.SetTransform(MyPayload.GetTransform());
			DensityTransform.SetAIType(MyPayload.GetType());
			// DensityTransform.Density = Density;  
			// DensityTransform.TotalDensity = TotalDensity + Density;  
		}
	});
	return OutSpawnParams.Num() > OldNum;
}
