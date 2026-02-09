
#include "Tools/PostProcessMaterialManager/PostProcessMaterialsManager.h"

void FPostProcessMaterialData::NewPostProcessMaterialData()
{
	if (!MaterialInstance.IsValid())
	{
		Name = Path = DevDesc = "";
		MasterMaterial.Reset();
		Location = BL_MAX;
		Priority = -1;
		return;
	}
	NewPostProcessMaterialData(MaterialInstance);
	
}

void FPostProcessMaterialData::NewPostProcessMaterialData(TSoftObjectPtr<UMaterialInstance> Instance)
{
	MaterialInstance = Instance;
	if (&MaterialInstance)
	{
		Name = MaterialInstance->GetName();
		Path = FPaths::GetPath(MaterialInstance->GetPathName());
		MasterMaterial = MaterialInstance->GetBaseMaterial();

		LoadMaterialProperties();
	}
}

void FPostProcessMaterialData::LoadMaterialProperties()
{
	if (!&MaterialInstance)
		return;
	Location = MaterialInstance->BlendableLocationOverride;
	Priority = MaterialInstance->BlendablePriorityOverride;
}

bool FPostProcessMaterialData::SaveMaterialProperties()
{
	if (!&MaterialInstance)
		return false;
	MaterialInstance->bOverrideBlendableLocation = MasterMaterial->BlendableLocation != Location;
	MaterialInstance->BlendableLocationOverride = Location;
	MaterialInstance->bOverrideBlendablePriority = MasterMaterial->BlendablePriority != Priority;
	MaterialInstance->BlendablePriorityOverride = Priority;
	return MaterialInstance->MarkPackageDirty();
}