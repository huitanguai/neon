
#include "ObjPropertyAccFunctionLibrary.h"
#include "UObject/UnrealType.h" // FProperty 及派生
#include "UObject/Field.h"
#include "UObject/Object.h"
#include "Engine/Console.h"
#include "Misc/Paths.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

bool UObjPropertyAccFunctionLibrary::GetBoolPropertyValueFromObject(UObject* Obj, const FName &PropertyName, bool& OutValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FBoolProperty>(PropertyPtr))
	{
		OutValue = TargetProperty->GetPropertyValue_InContainer(Obj);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}

bool UObjPropertyAccFunctionLibrary::GetBytePropertyValueFromObject(UObject* Obj, const FName &PropertyName, uint8& OutValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FByteProperty>(PropertyPtr))
	{
		OutValue = TargetProperty->GetPropertyValue_InContainer(Obj);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}	
}

bool UObjPropertyAccFunctionLibrary::GetInt32PropertyValueFromObject(UObject* Obj, const FName& PropertyName, int32& OutValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FIntProperty>(PropertyPtr))
	{
		OutValue = TargetProperty->GetPropertyValue_InContainer(Obj);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}

bool UObjPropertyAccFunctionLibrary::GetInt64PropertyValueFromObject(UObject* Obj, const FName &PropertyName, int64& OutValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FInt64Property>(PropertyPtr))
	{
		OutValue = TargetProperty->GetPropertyValue_InContainer(Obj);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}

bool UObjPropertyAccFunctionLibrary::GetDoublePropertyValueFromObject(UObject* Obj, const FName &PropertyName, double& OutValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FDoubleProperty>(PropertyPtr))
	{
		OutValue = TargetProperty->GetPropertyValue_InContainer(Obj);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}

bool UObjPropertyAccFunctionLibrary::GetStringPropertyValueFromObject(UObject* Obj, const FName &PropertyName, FString& OutValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FStrProperty>(PropertyPtr))
	{
		OutValue = TargetProperty->GetPropertyValue_InContainer(Obj);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}

bool UObjPropertyAccFunctionLibrary::GetNamePropertyValueFromObject(UObject* Obj, const FName &PropertyName, FName& OutValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FNameProperty>(PropertyPtr))
	{
		OutValue = TargetProperty->GetPropertyValue_InContainer(Obj);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}

bool UObjPropertyAccFunctionLibrary::SetBoolPropertyValueInObject(UObject* Obj, const FName &PropertyName, const bool InValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FBoolProperty>(PropertyPtr))
	{
		TargetProperty->SetPropertyValue_InContainer(Obj, InValue);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}

bool UObjPropertyAccFunctionLibrary::SetBytePropertyValueInObject(UObject* Obj, const FName &PropertyName, const uint8 InValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FByteProperty>(PropertyPtr))
	{
		TargetProperty->SetPropertyValue_InContainer(Obj, InValue);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}

bool UObjPropertyAccFunctionLibrary::SetInt32PropertyValueInObject(UObject* Obj, const FName &PropertyName, const int32 InValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FIntProperty>(PropertyPtr))
	{
		TargetProperty->SetPropertyValue_InContainer(Obj, InValue);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}

bool UObjPropertyAccFunctionLibrary::SetInt64PropertyValueInObject(UObject* Obj, const FName &PropertyName, const int64 InValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FInt64Property>(PropertyPtr))
	{
		TargetProperty->SetPropertyValue_InContainer(Obj, InValue);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}

bool UObjPropertyAccFunctionLibrary::SetDoublePropertyValueInObject(UObject* Obj, const FName &PropertyName, const double InValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FDoubleProperty>(PropertyPtr))
	{
		TargetProperty->SetPropertyValue_InContainer(Obj, InValue);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}

bool UObjPropertyAccFunctionLibrary::SetStringPropertyValueInObject(UObject* Obj, const FName &PropertyName, const FString& InValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FStrProperty>(PropertyPtr))
	{
		TargetProperty->SetPropertyValue_InContainer(Obj, InValue);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}

bool UObjPropertyAccFunctionLibrary::SetNamePropertyValueInObject(UObject* Obj, const FName &PropertyName, const FName& InValue)
{
	if (!IsValid(Obj))
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, target object is invalid!"), __FUNCTION__);
		return false;
	}

	FProperty* PropertyPtr = Obj->GetClass()->FindPropertyByName(PropertyName);
	if (PropertyPtr == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, cannot find property named:%s in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}

	if (auto* TargetProperty = CastField<FNameProperty>(PropertyPtr))
	{
		TargetProperty->SetPropertyValue_InContainer(Obj, InValue);
		return true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%hs, type miss match for property(named:%s) in uobject:%s!"), __FUNCTION__, *PropertyName.ToString(), *Obj->GetName());
		return false;
	}
}


