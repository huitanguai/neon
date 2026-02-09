/* 
 * This file provides a simple example of how to implement an actor using GAS in Angelscript.
 */

class AExample_GASCharacter : AAngelscriptGASCharacter
{
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// This is how we register an attribute set with an actor.

		//zhangjiayuan fix  UMyClass::StaticClass() 已弃用，默认情况下会发出警告,详情可见README.md
		//from
		//AbilitySystem.RegisterAttributeSet(UExample_GASAttributes::StaticClass());
		//to
		AbilitySystem.RegisterAttributeSet(UExample_GASAttributes);
		//end
	}
};
