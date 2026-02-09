#include "ProjectileDefinition.h"

#include "Templates/SubclassOf.h"
#include "UObject/ObjectPtr.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ProjectileDefinition)

UProjectileDefinition::UProjectileDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

const UProjectileFragment* UProjectileDefinition::FindFragmentByClass(
	TSubclassOf<UProjectileFragment> FragmentClass) const
{
	if (FragmentClass != nullptr)
	{
		for (UProjectileFragment* Fragment : Fragments)
		{
			if (Fragment && Fragment->IsA(FragmentClass))
			{
				return Fragment;
			}
		}
	}

	return nullptr;
}
