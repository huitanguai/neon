#include "NeonPropertyFunctionLibrary.h"
#include "Engine/World.h"
#include "UObject/TextProperty.h"
#include "UObject/Object.h"
#include "UObject/UObjectGlobals.h"
#include "Engine/Blueprint.h"

bool UNeonPropertyFunctionLibrary::SetActorFloatProperty(AActor* TargetActor, const FName& PropertyName, float NewValue)
{
    // Validate input parameters
    if (!IsValid(TargetActor))
    {
        UE_LOG(LogTemp, Error, TEXT("SetActorFloatProperty: TargetActor is null or pending kill"));
        return false;
    }

    if (PropertyName.IsNone())
    {
        UE_LOG(LogTemp, Error, TEXT("SetActorFloatProperty: PropertyName is invalid (IsNone)"));
        return false;
    }

    // debug code
    /*
    UClass* ActorClass = TargetActor->GetClass();
    UE_LOG(LogTemp, Display, TEXT("=== 所有属性列表 (Actor: %s, Class: %s) ==="),
        *TargetActor->GetName(),
        *ActorClass->GetName());

    // 遍历所有属性
    for (TFieldIterator<FProperty> PropIt(ActorClass); PropIt; ++PropIt)
    {
        FProperty* Prop = *PropIt;
        UE_LOG(LogTemp, Display, TEXT("属性: %s (类型: %s)"),
            *Prop->GetName(),
            *Prop->GetClass()->GetName());
    }
    */
    // Find the property by name using reflection
    FProperty* Property = TargetActor->GetClass()->FindPropertyByName(PropertyName);
    if (!Property)
    {
        UE_LOG(LogTemp, Warning, TEXT("SetActorFloatProperty: Property '%s' not found on actor '%s' (Class: %s)"),
            *PropertyName.ToString(),
            *TargetActor->GetName(),
            *TargetActor->GetClass()->GetName());
        return false;
    }

    // Handle different numeric property types
    bool bSuccess = false;

    if (FFloatProperty* FloatProp = CastField<FFloatProperty>(Property))
    {
        // Set value for float property
        FloatProp->SetPropertyValue_InContainer(TargetActor, NewValue);
        bSuccess = true;
    }
    else if (FDoubleProperty* DoubleProp = CastField<FDoubleProperty>(Property))
    {
        // Set value for double property (converted to float)
        DoubleProp->SetPropertyValue_InContainer(TargetActor, static_cast<double>(NewValue));
        bSuccess = true;
    }
    else if (FIntProperty* IntProp = CastField<FIntProperty>(Property))
    {
        // Set value for integer property (converted to int)
        IntProp->SetPropertyValue_InContainer(TargetActor, static_cast<int32>(NewValue));
        bSuccess = true;
    }
    else if (FByteProperty* ByteProp = CastField<FByteProperty>(Property))
    {
        // Set value for byte property with bounds checking
        uint8 ByteValue = static_cast<uint8>(FMath::Clamp(NewValue, 0.0f, 255.0f));
        ByteProp->SetPropertyValue_InContainer(TargetActor, ByteValue);
        bSuccess = true;
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("SetActorFloatProperty: Property '%s' is not a compatible numeric type (Actual: %s)"),
            *PropertyName.ToString(),
            *Property->GetClass()->GetName());
        return false;
    }
#if WITH_EDITOR
    // Notify the engine that a property has been modified
    TargetActor->PostEditChange();

    // Force network update if applicable
    if (TargetActor->GetIsReplicated())
    {
        TargetActor->ForceNetUpdate();
    }
#else
    TargetActor->MarkComponentsRenderStateDirty();
#endif
    if (bSuccess)
    {
        UE_LOG(LogTemp, Verbose, TEXT("SetActorFloatProperty: Successfully set '%s' to %.2f on actor '%s'"),
            *PropertyName.ToString(), NewValue, *TargetActor->GetName());
    }

    return bSuccess;
}

bool UNeonPropertyFunctionLibrary::GetActorFloatProperty(AActor* TargetActor, const FName& PropertyName, float& OutValue)
{
    OutValue = 0.0f;

    // Validate input parameters
    if (!IsValid(TargetActor))
    {
        UE_LOG(LogTemp, Error, TEXT("GetActorFloatProperty: TargetActor is null or pending kill"));
        return false;
    }

    if (PropertyName.IsNone())
    {
        UE_LOG(LogTemp, Error, TEXT("GetActorFloatProperty: PropertyName is invalid (IsNone)"));
        return false;
    }

    // Find the property by name using reflection
    FProperty* Property = TargetActor->GetClass()->FindPropertyByName(PropertyName);
    if (!Property)
    {
        UE_LOG(LogTemp, Warning, TEXT("GetActorFloatProperty: Property '%s' not found on actor '%s' (Class: %s)"),
            *PropertyName.ToString(),
            *TargetActor->GetName(),
            *TargetActor->GetClass()->GetName());
        return false;
    }

    // Retrieve value based on property type
    if (FFloatProperty* FloatProp = CastField<FFloatProperty>(Property))
    {
        OutValue = FloatProp->GetPropertyValue_InContainer(TargetActor);
        return true;
    }
    else if (FDoubleProperty* DoubleProp = CastField<FDoubleProperty>(Property))
    {
        OutValue = static_cast<float>(DoubleProp->GetPropertyValue_InContainer(TargetActor));
        return true;
    }
    else if (FIntProperty* IntProp = CastField<FIntProperty>(Property))
    {
        OutValue = static_cast<float>(IntProp->GetPropertyValue_InContainer(TargetActor));
        return true;
    }
    else if (FByteProperty* ByteProp = CastField<FByteProperty>(Property))
    {
        OutValue = static_cast<float>(ByteProp->GetPropertyValue_InContainer(TargetActor));
        return true;
    }
    else if (FBoolProperty* BoolProp = CastField<FBoolProperty>(Property))
    {
        OutValue = BoolProp->GetPropertyValue_InContainer(TargetActor) ? 1.0f : 0.0f;
        return true;
    }

    UE_LOG(LogTemp, Warning, TEXT("GetActorFloatProperty: Property '%s' is not a compatible numeric type (Actual: %s)"),
        *PropertyName.ToString(),
        *Property->GetClass()->GetName());

    return false;
}

bool UNeonPropertyFunctionLibrary::GetBlueprintAssetFloatProperty(UBlueprint* BlueprintAsset, const FName& PropertyName, float& OutValue)
{
    OutValue = 0.0f;

    if (!IsValid(BlueprintAsset) || !BlueprintAsset->GeneratedClass)
    {
        return false;
    }

    UObject* CDO = BlueprintAsset->GeneratedClass->GetDefaultObject();
    if (!CDO)
    {
        return false;
    }

    FProperty* Property = BlueprintAsset->GeneratedClass->FindPropertyByName(PropertyName);
    if (!Property)
    {
        return false;
    }

    if (FFloatProperty* FloatProp = CastField<FFloatProperty>(Property))
    {
        OutValue = FloatProp->GetPropertyValue_InContainer(CDO);
        return true;
    }

    if (FDoubleProperty* DoubleProp = CastField<FDoubleProperty>(Property))
    {
        OutValue = (float)DoubleProp->GetPropertyValue_InContainer(CDO);
        return true;
    }

    return false;
}

//------------------------------
bool UNeonPropertyFunctionLibrary::SetActorBoolProperty(AActor* TargetActor, const FName& PropertyName, bool NewValue)
{
	// 基础验证
	if (!IsValid(TargetActor) || PropertyName.IsNone())
	{
		return false;
	}

	// 查找属性
	FProperty* Property = TargetActor->GetClass()->FindPropertyByName(PropertyName);
	if (!Property)
	{
		return false;
	}

	// 处理bool属性
	if (FBoolProperty* BoolProp = CastField<FBoolProperty>(Property))
	{
		// 直接设置值
		void* Container = TargetActor;
		BoolProp->SetPropertyValue_InContainer(Container, NewValue);

		// 标记渲染状态需要更新
		TargetActor->MarkComponentsRenderStateDirty();

		return true;
	}

	// 处理整数作为bool
	if (FIntProperty* IntProp = CastField<FIntProperty>(Property))
	{
		IntProp->SetPropertyValue_InContainer(TargetActor, NewValue ? 1 : 0);
		TargetActor->MarkComponentsRenderStateDirty();
		return true;
	}

	// 处理字节作为bool
	if (FByteProperty* ByteProp = CastField<FByteProperty>(Property))
	{
		ByteProp->SetPropertyValue_InContainer(TargetActor, NewValue ? static_cast<uint8>(1) : static_cast<uint8>(0));
		TargetActor->MarkComponentsRenderStateDirty();
		return true;
	}

	return false;
}

// Get Actor Bool Property
bool UNeonPropertyFunctionLibrary::GetActorBoolProperty(AActor* TargetActor, const FName& PropertyName, bool& OutValue)
{
	OutValue = false;

	// Validate input parameters
	if (!IsValid(TargetActor))
	{
		UE_LOG(LogTemp, Error, TEXT("GetActorBoolProperty: TargetActor is null or pending kill"));
		return false;
	}

	if (PropertyName.IsNone())
	{
		UE_LOG(LogTemp, Error, TEXT("GetActorBoolProperty: PropertyName is invalid (IsNone)"));
		return false;
	}

	// Find the property by name using reflection
	FProperty* Property = TargetActor->GetClass()->FindPropertyByName(PropertyName);
	if (!Property)
	{
		UE_LOG(LogTemp, Warning, TEXT("GetActorBoolProperty: Property '%s' not found on actor '%s' (Class: %s)"),
			*PropertyName.ToString(),
			*TargetActor->GetName(),
			*TargetActor->GetClass()->GetName());
		return false;
	}

	// Retrieve bool value
	if (FBoolProperty* BoolProp = CastField<FBoolProperty>(Property))
	{
		OutValue = BoolProp->GetPropertyValue_InContainer(TargetActor);
		return true;
	}

	// Try to read integer as bool (0 = false, non-zero = true)
	if (FIntProperty* IntProp = CastField<FIntProperty>(Property))
	{
		OutValue = IntProp->GetPropertyValue_InContainer(TargetActor) != 0;
		return true;
	}

	// Try to read byte as bool
	if (FByteProperty* ByteProp = CastField<FByteProperty>(Property))
	{
		OutValue = ByteProp->GetPropertyValue_InContainer(TargetActor) != 0;
		return true;
	}

	// Try to read float as bool (0.0 = false, non-zero = true)
	if (FFloatProperty* FloatProp = CastField<FFloatProperty>(Property))
	{
		OutValue = !FMath::IsNearlyZero(FloatProp->GetPropertyValue_InContainer(TargetActor));
		return true;
	}

	UE_LOG(LogTemp, Warning, TEXT("GetActorBoolProperty: Property '%s' is not a bool-compatible type (Actual: %s)"),
		*PropertyName.ToString(),
		*Property->GetClass()->GetName());
	return false;
}

bool UNeonPropertyFunctionLibrary::GetBlueprintAssetBoolProperty(UBlueprint* BlueprintAsset, const FName& PropertyName, bool& OutValue)
{
   // const UObject* obj = Cast<UObject>(BlueprintAsset);
    OutValue = false;

    if (!IsValid(BlueprintAsset))
    {
        return false;
    }

    UClass* GeneratedClass = BlueprintAsset->GeneratedClass;
    if (!GeneratedClass)
    {
        return false;
    }

    UObject* CDO = GeneratedClass->GetDefaultObject();
    if (!CDO)
    {
        return false;
    }

    FProperty* Property = GeneratedClass->FindPropertyByName(PropertyName);
    if (!Property)
    {
        return false;
    }

    if (FBoolProperty* BoolProp = CastField<FBoolProperty>(Property))
    {
        OutValue = BoolProp->GetPropertyValue_InContainer(CDO);
        return true;
    }

    return false;
}

// Set Actor Vector Property
bool UNeonPropertyFunctionLibrary::SetActorVectorProperty(AActor* TargetActor, const FName& PropertyName, const FVector& NewValue)
{
	// 基础验证
	if (!IsValid(TargetActor) || PropertyName.IsNone() || NewValue.ContainsNaN())
	{
		return false;
	}

	// 查找属性
	FProperty* Property = TargetActor->GetClass()->FindPropertyByName(PropertyName);
	if (!Property)
	{
		return false;
	}

	// 处理FVector属性
	if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
	{
		if (StructProp->Struct == TBaseStructure<FVector>::Get())
		{
			void* PropertyValuePtr = StructProp->ContainerPtrToValuePtr<void>(TargetActor);
			if (PropertyValuePtr)
			{
				*reinterpret_cast<FVector*>(PropertyValuePtr) = NewValue;
				TargetActor->MarkComponentsRenderStateDirty();
				return true;
			}
		}
	}

	return false;
}

// Get Actor Vector Property
bool UNeonPropertyFunctionLibrary::GetActorVectorProperty(AActor* TargetActor, const FName& PropertyName, FVector& OutValue)
{
	OutValue = FVector::ZeroVector;

	// Validate input parameters
	if (!IsValid(TargetActor))
	{
		UE_LOG(LogTemp, Error, TEXT("GetActorVectorProperty: TargetActor is null or pending kill"));
		return false;
	}

	if (PropertyName.IsNone())
	{
		UE_LOG(LogTemp, Error, TEXT("GetActorVectorProperty: PropertyName is invalid (IsNone)"));
		return false;
	}

	// Find the property by name using reflection
	FProperty* Property = TargetActor->GetClass()->FindPropertyByName(PropertyName);
	if (!Property)
	{
		UE_LOG(LogTemp, Warning, TEXT("GetActorVectorProperty: Property '%s' not found on actor '%s' (Class: %s)"),
			*PropertyName.ToString(),
			*TargetActor->GetName(),
			*TargetActor->GetClass()->GetName());
		return false;
	}

	// Retrieve FVector value
	if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
	{
		if (StructProp->Struct == TBaseStructure<FVector>::Get())
		{
			const void* PropertyValuePtr = StructProp->ContainerPtrToValuePtr<const void>(TargetActor);
			if (PropertyValuePtr)
			{
				OutValue = *reinterpret_cast<const FVector*>(PropertyValuePtr);
				return true;
			}
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("GetActorVectorProperty: Property '%s' is not an FVector type (Actual: %s)"),
		*PropertyName.ToString(),
		*Property->GetClass()->GetName());
	return false;
}

// Set Actor Vector2D Property
bool UNeonPropertyFunctionLibrary::SetActorVector2DProperty(AActor* TargetActor, const FName& PropertyName, const FVector2D& NewValue)
{
	// 基础验证
	if (!IsValid(TargetActor) || PropertyName.IsNone() || NewValue.ContainsNaN())
	{
		return false;
	}

	// 查找属性
	FProperty* Property = TargetActor->GetClass()->FindPropertyByName(PropertyName);
	if (!Property)
	{
		return false;
	}

	// 处理FVector2D属性
	if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
	{
		if (StructProp->Struct == TBaseStructure<FVector2D>::Get())
		{
			void* PropertyValuePtr = StructProp->ContainerPtrToValuePtr<void>(TargetActor);
			if (PropertyValuePtr)
			{
				*reinterpret_cast<FVector2D*>(PropertyValuePtr) = NewValue;
				TargetActor->MarkComponentsRenderStateDirty();
				return true;
			}
		}
	}

	return false;
}

// Get Actor Vector2D Property
bool UNeonPropertyFunctionLibrary::GetActorVector2DProperty(AActor* TargetActor, const FName& PropertyName, FVector2D& OutValue)
{
	OutValue = FVector2D::ZeroVector;

	// Validate input parameters
	if (!IsValid(TargetActor))
	{
		UE_LOG(LogTemp, Error, TEXT("GetActorVector2DProperty: TargetActor is null or pending kill"));
		return false;
	}

	if (PropertyName.IsNone())
	{
		UE_LOG(LogTemp, Error, TEXT("GetActorVector2DProperty: PropertyName is invalid (IsNone)"));
		return false;
	}

	// Find the property by name using reflection
	FProperty* Property = TargetActor->GetClass()->FindPropertyByName(PropertyName);
	if (!Property)
	{
		UE_LOG(LogTemp, Warning, TEXT("GetActorVector2DProperty: Property '%s' not found on actor '%s' (Class: %s)"),
			*PropertyName.ToString(),
			*TargetActor->GetName(),
			*TargetActor->GetClass()->GetName());
		return false;
	}

	// Retrieve FVector2D value
	if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
	{
		if (StructProp->Struct == TBaseStructure<FVector2D>::Get())
		{
			const void* PropertyValuePtr = StructProp->ContainerPtrToValuePtr<const void>(TargetActor);
			if (PropertyValuePtr)
			{
				OutValue = *reinterpret_cast<const FVector2D*>(PropertyValuePtr);
				return true;
			}
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("GetActorVector2DProperty: Property '%s' is not an FVector2D type (Actual: %s)"),
		*PropertyName.ToString(),
		*Property->GetClass()->GetName());
	return false;
}

//---------------------------------

bool UNeonPropertyFunctionLibrary::SetActorLinearColorProperty(AActor* TargetActor, const FName& PropertyName, const FLinearColor& NewValue)
{
    if (!IsValid(TargetActor) || PropertyName.IsNone())
    {
        return false;
    }

    FProperty* Property = TargetActor->GetClass()->FindPropertyByName(PropertyName);
    if (!Property)
    {
        return false;
    }

    if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
    {
        if (StructProp->Struct == TBaseStructure<FLinearColor>::Get())
        {
            void* Container = TargetActor;
            FLinearColor* ValuePtr = StructProp->ContainerPtrToValuePtr<FLinearColor>(Container);
            *ValuePtr = NewValue;

            TargetActor->MarkComponentsRenderStateDirty();
            return true;
        }
    }

    // 尝试处理FColor到FLinearColor的转换
    if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
    {
        if (StructProp->Struct == TBaseStructure<FColor>::Get())
        {
            void* Container = TargetActor;
            FColor* ValuePtr = StructProp->ContainerPtrToValuePtr<FColor>(Container);
            *ValuePtr = NewValue.ToFColor(false); // 使用sRGB转换

            TargetActor->MarkComponentsRenderStateDirty();
            return true;
        }
    }

    return false;
}

bool UNeonPropertyFunctionLibrary::GetActorLinearColorProperty(AActor* TargetActor, const FName& PropertyName, FLinearColor& OutValue)
{
    OutValue = FLinearColor::White;

    if (!IsValid(TargetActor) || PropertyName.IsNone())
    {
        return false;
    }

    FProperty* Property = TargetActor->GetClass()->FindPropertyByName(PropertyName);
    if (!Property)
    {
        return false;
    }

    // 直接读取FLinearColor
    if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
    {
        if (StructProp->Struct == TBaseStructure<FLinearColor>::Get())
        {
            void* Container = TargetActor;
            OutValue = *StructProp->ContainerPtrToValuePtr<FLinearColor>(Container);
            return true;
        }
    }

    // 读取FColor并转换为FLinearColor
    if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
    {
        if (StructProp->Struct == TBaseStructure<FColor>::Get())
        {
            void* Container = TargetActor;
            FColor ColorValue = *StructProp->ContainerPtrToValuePtr<FColor>(Container);
            OutValue = FLinearColor(ColorValue);
            return true;
        }
    }

    // 尝试从Vector读取为RGB颜色（A=1）
    if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
    {
        if (StructProp->Struct == TBaseStructure<FVector>::Get())
        {
            void* Container = TargetActor;
            FVector VectorValue = *StructProp->ContainerPtrToValuePtr<FVector>(Container);
            OutValue = FLinearColor(VectorValue.X, VectorValue.Y, VectorValue.Z, 1.0f);
            return true;
        }
    }

    return false;
}

bool UNeonPropertyFunctionLibrary::GetBlueprintAssetLinearColorProperty(UBlueprint* BlueprintAsset, const FName& PropertyName, FLinearColor& OutValue)
{
    OutValue = FLinearColor::White;

    if (!IsValid(BlueprintAsset))
    {
        return false;
    }

    UClass* GeneratedClass = BlueprintAsset->GeneratedClass;
    if (!GeneratedClass)
    {
        return false;
    }

    UObject* CDO = GeneratedClass->GetDefaultObject();
    if (!CDO)
    {
        return false;
    }

    FProperty* Property = GeneratedClass->FindPropertyByName(PropertyName);
    if (!Property)
    {
        return false;
    }

    // 读取FLinearColor
    if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
    {
        if (StructProp->Struct == TBaseStructure<FLinearColor>::Get())
        {
            void* Container = CDO;
            OutValue = *StructProp->ContainerPtrToValuePtr<FLinearColor>(Container);
            return true;
        }
    }

    // 读取FColor并转换为FLinearColor
    if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
    {
        if (StructProp->Struct == TBaseStructure<FColor>::Get())
        {
            void* Container = CDO;
            FColor ColorValue = *StructProp->ContainerPtrToValuePtr<FColor>(Container);
            OutValue = FLinearColor(ColorValue);
            return true;
        }
    }

    return false;
}


bool UNeonPropertyFunctionLibrary::GetBlueprintVariablesFromAsset(UBlueprint* BlueprintAsset, TArray<FString>& OutNames, TArray<FString>& OutTypes)
{
    OutNames.Empty();
    OutTypes.Empty();

    if (!IsValid(BlueprintAsset) || !BlueprintAsset->GeneratedClass)
        OutNames.Empty();
    OutTypes.Empty();

    if (!IsValid(BlueprintAsset) || !BlueprintAsset->GeneratedClass)
    {
        return false;
    }

    UClass* GeneratedClass = BlueprintAsset->GeneratedClass;
    UClass* ParentClass = GeneratedClass->GetSuperClass();

    // 包含父类属性，然后过滤掉父类中已有的
    for (TFieldIterator<FProperty> It(GeneratedClass, EFieldIteratorFlags::IncludeSuper); It; ++It)
    {
        FProperty* Property = *It;

        // 检查属性是否在父类中存在
        if (ParentClass)
        {
            FProperty* ParentProperty = ParentClass->FindPropertyByName(Property->GetFName());
            if (ParentProperty)
            {
                // 这是父类中已有的属性，跳过
                continue;
            }
        }

        if (!Property->HasAnyPropertyFlags(CPF_BlueprintVisible))
        {
            continue;
        }

        FString PropertyType;

        if (CastField<FFloatProperty>(Property) || CastField<FDoubleProperty>(Property))
        {
            PropertyType = TEXT("Float");
        }
        else if (CastField<FBoolProperty>(Property))
        {
            PropertyType = TEXT("Bool");
        }
        else if (CastField<FIntProperty>(Property))
        {
            PropertyType = TEXT("Int");
        }
        else if (CastField<FByteProperty>(Property))
        {
            PropertyType = TEXT("Byte");
        }
        else if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
        {
            if (StructProp->Struct == TBaseStructure<FVector2D>::Get())
            {
                PropertyType = TEXT("Vector2D");
            }
            else if (StructProp->Struct == TBaseStructure<FVector>::Get())
            {
                PropertyType = TEXT("Vector");
            }
            else if (StructProp->Struct == TBaseStructure<FLinearColor>::Get())
            {
                PropertyType = TEXT("LinearColor");
            }
            else if (StructProp->Struct == TBaseStructure<FColor>::Get())
            {
                PropertyType = TEXT("Color");
            }
            else if (StructProp->Struct == TBaseStructure<FRotator>::Get())
            {
                PropertyType = TEXT("Rotator");
            }
            else if (StructProp->Struct == TBaseStructure<FTransform>::Get())
            {
                PropertyType = TEXT("Transform");
            }
            else
            {
                continue;
            }
        }
        else if (FObjectProperty* ObjectProp = CastField<FObjectProperty>(Property))
        {
            if (ObjectProp->PropertyClass)
            {
                PropertyType = FString::Printf(TEXT("%sRef"), *ObjectProp->PropertyClass->GetName());
            }
            else
            {
                continue;
            }
        }
        else if (FClassProperty* ClassProp = CastField<FClassProperty>(Property))
        {
            if (ClassProp->MetaClass)
            {
                PropertyType = FString::Printf(TEXT("%sClass"), *ClassProp->MetaClass->GetName());
            }
            else
            {
                continue;
            }
        }
        else
        {
            continue;
        }

        OutNames.Add(Property->GetName());
        OutTypes.Add(PropertyType);
    }

    return OutNames.Num() > 0;
}

void UNeonPropertyFunctionLibrary::PrintAllActorPropertyNames(AActor* TargetActor, bool bOnlyBlueprintVisible)
{
    if (!IsValid(TargetActor))
    {
        UE_LOG(LogTemp, Error, TEXT("PrintAllActorPropertyNames: TargetActor is invalid"));
        return;
    }

    UClass* ActorClass = TargetActor->GetClass();
    FString ActorName = TargetActor->GetName();
    FString ClassName = ActorClass->GetName();

    UE_LOG(LogTemp, Display, TEXT("=== 开始打印Actor属性列表 ==="));
    UE_LOG(LogTemp, Display, TEXT("Actor: %s (Class: %s)"), *ActorName, *ClassName);
    UE_LOG(LogTemp, Display, TEXT("仅显示蓝图可见属性: %s"), bOnlyBlueprintVisible ? TEXT("是") : TEXT("否"));
    UE_LOG(LogTemp, Display, TEXT("===================================="));

    int32 PropertyCount = 0;
    int32 BlueprintVisibleCount = 0;

    // 遍历Actor的所有属性
    for (TFieldIterator<FProperty> It(ActorClass, EFieldIteratorFlags::IncludeSuper); It; ++It)
    {
        FProperty* Property = *It;
        PropertyCount++;

        // 检查是否需要过滤蓝图可见属性
        if (bOnlyBlueprintVisible && !Property->HasAnyPropertyFlags(CPF_BlueprintVisible))
        {
            continue;
        }

        if (bOnlyBlueprintVisible)
        {
            BlueprintVisibleCount++;
        }

        // 获取属性信息
        FString PropertyName = Property->GetName();
        FString PropertyType = Property->GetClass()->GetName();

        // 获取属性标志
        FString PropertyFlags;
        if (Property->HasAnyPropertyFlags(CPF_Edit)) PropertyFlags += TEXT("Edit|");
        if (Property->HasAnyPropertyFlags(CPF_BlueprintVisible)) PropertyFlags += TEXT("BlueprintVisible|");
        if (Property->HasAnyPropertyFlags(CPF_BlueprintReadOnly)) PropertyFlags += TEXT("BlueprintReadOnly|");
        if (Property->HasAnyPropertyFlags(CPF_Transient)) PropertyFlags += TEXT("Transient|");
        if (Property->HasAnyPropertyFlags(CPF_SaveGame)) PropertyFlags += TEXT("SaveGame|");
        if (Property->HasAnyPropertyFlags(CPF_Config)) PropertyFlags += TEXT("Config|");

        if (PropertyFlags.Len() > 0)
        {
            PropertyFlags = PropertyFlags.LeftChop(1); // 移除最后一个"|"
        }

        // 获取属性值
        FString PropertyValue = TEXT("N/A");

        // 使用泛型方法获取属性值
        void* PropertyValuePtr = Property->ContainerPtrToValuePtr<void>(TargetActor);

        // 检查特定类型的属性
        if (FDoubleProperty* DoubleProp = CastField<FDoubleProperty>(Property))
        {
            double Value = DoubleProp->GetPropertyValue(PropertyValuePtr);
            PropertyValue = FString::Printf(TEXT("%.6f"), Value);
        }
        else if (FFloatProperty* FloatProp = CastField<FFloatProperty>(Property))
        {
            float Value = FloatProp->GetPropertyValue(PropertyValuePtr);
            PropertyValue = FString::Printf(TEXT("%.3f"), Value);
        }
        else if (FIntProperty* IntProp = CastField<FIntProperty>(Property))
        {
            int32 Value = IntProp->GetPropertyValue(PropertyValuePtr);
            PropertyValue = FString::Printf(TEXT("%d"), Value);
        }
        else if (FBoolProperty* BoolProp = CastField<FBoolProperty>(Property))
        {
            bool Value = BoolProp->GetPropertyValue(PropertyValuePtr);
            PropertyValue = Value ? TEXT("true") : TEXT("false");
        }
        else if (FStrProperty* StrProp = CastField<FStrProperty>(Property))
        {
            FString Value = StrProp->GetPropertyValue(PropertyValuePtr);
            PropertyValue = FString::Printf(TEXT("\"%s\""), *Value);
        }
        else if (FNameProperty* NameProp = CastField<FNameProperty>(Property))
        {
            FName Value = NameProp->GetPropertyValue(PropertyValuePtr);
            PropertyValue = FString::Printf(TEXT("\"%s\""), *Value.ToString());
        }
        else if (FTextProperty* TextProp = CastField<FTextProperty>(Property))
        {
            FText Value = TextProp->GetPropertyValue(PropertyValuePtr);
            PropertyValue = FString::Printf(TEXT("\"%s\""), *Value.ToString());
        }
        else if (FByteProperty* ByteProp = CastField<FByteProperty>(Property))
        {
            uint8 Value = ByteProp->GetPropertyValue(PropertyValuePtr);

            // 检查是否是枚举
            if (ByteProp->Enum)
            {
                FString EnumName = ByteProp->Enum->GetNameStringByValue(Value);
                PropertyValue = FString::Printf(TEXT("%s (%u)"), *EnumName, Value);
            }
            else
            {
                PropertyValue = FString::Printf(TEXT("%u"), Value);
            }
        }
        else if (FEnumProperty* EnumProp = CastField<FEnumProperty>(Property))
        {
            // 处理枚举类型
            FNumericProperty* UnderlyingProp = EnumProp->GetUnderlyingProperty();
            int64 Value = UnderlyingProp->GetSignedIntPropertyValue(PropertyValuePtr);
            UEnum* Enum = EnumProp->GetEnum();
            FString EnumName = Enum->GetNameStringByValue(Value);
            PropertyValue = FString::Printf(TEXT("%s (%lld)"), *EnumName, Value);
        }
        else if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
        {
            // 处理结构体类型
            UScriptStruct* Struct = StructProp->Struct;

            // 检查特定类型的结构体
            if (Struct == TBaseStructure<FVector>::Get())
            {
                FVector* VectorValue = reinterpret_cast<FVector*>(PropertyValuePtr);
                PropertyValue = FString::Printf(TEXT("(X=%.3f, Y=%.3f, Z=%.3f)"),
                    VectorValue->X, VectorValue->Y, VectorValue->Z);
            }
            else if (Struct == TBaseStructure<FVector2D>::Get())
            {
                FVector2D* Vector2DValue = reinterpret_cast<FVector2D*>(PropertyValuePtr);
                PropertyValue = FString::Printf(TEXT("(X=%.3f, Y=%.3f)"),
                    Vector2DValue->X, Vector2DValue->Y);
            }
            else if (Struct == TBaseStructure<FRotator>::Get())
            {
                FRotator* RotatorValue = reinterpret_cast<FRotator*>(PropertyValuePtr);
                PropertyValue = FString::Printf(TEXT("(Pitch=%.3f, Yaw=%.3f, Roll=%.3f)"),
                    RotatorValue->Pitch, RotatorValue->Yaw, RotatorValue->Roll);
            }
            else if (Struct == TBaseStructure<FQuat>::Get())
            {
                FQuat* QuatValue = reinterpret_cast<FQuat*>(PropertyValuePtr);
                PropertyValue = FString::Printf(TEXT("(X=%.3f, Y=%.3f, Z=%.3f, W=%.3f)"),
                    QuatValue->X, QuatValue->Y, QuatValue->Z, QuatValue->W);
            }
            else if (Struct == TBaseStructure<FTransform>::Get())
            {
                FTransform* TransformValue = reinterpret_cast<FTransform*>(PropertyValuePtr);
                FVector Translation = TransformValue->GetTranslation();
                FRotator Rotation = TransformValue->GetRotation().Rotator();
                FVector Scale = TransformValue->GetScale3D();
                PropertyValue = FString::Printf(TEXT("(Location=%s, Rotation=%s, Scale=%s)"),
                    *Translation.ToString(), *Rotation.ToString(), *Scale.ToString());
            }
            else if (Struct == TBaseStructure<FColor>::Get())
            {
                FColor* ColorValue = reinterpret_cast<FColor*>(PropertyValuePtr);
                PropertyValue = FString::Printf(TEXT("(R=%d, G=%d, B=%d, A=%d) #%s"),
                    ColorValue->R, ColorValue->G, ColorValue->B, ColorValue->A,
                    *ColorValue->ToHex());
            }
            else if (Struct == TBaseStructure<FLinearColor>::Get())
            {
                FLinearColor* LinearColorValue = reinterpret_cast<FLinearColor*>(PropertyValuePtr);
                PropertyValue = FString::Printf(TEXT("(R=%.3f, G=%.3f, B=%.3f, A=%.3f)"),
                    LinearColorValue->R, LinearColorValue->G, LinearColorValue->B, LinearColorValue->A);
            }
            else if (Struct == TBaseStructure<FBox>::Get())
            {
                FBox* BoxValue = reinterpret_cast<FBox*>(PropertyValuePtr);
                PropertyValue = FString::Printf(TEXT("Min=%s, Max=%s"),
                    *BoxValue->Min.ToString(), *BoxValue->Max.ToString());
            }
            else if (Struct == TBaseStructure<FBox2D>::Get())
            {
                FBox2D* Box2DValue = reinterpret_cast<FBox2D*>(PropertyValuePtr);
                PropertyValue = FString::Printf(TEXT("Min=%s, Max=%s"),
                    *Box2DValue->Min.ToString(), *Box2DValue->Max.ToString());
            }
            else if (Struct == TBaseStructure<FRandomStream>::Get())
            {
                FRandomStream* RandomStreamValue = reinterpret_cast<FRandomStream*>(PropertyValuePtr);
                PropertyValue = FString::Printf(TEXT("Seed=%u"), RandomStreamValue->GetInitialSeed());
            }
            else
            {
                // 通用的结构体显示
                PropertyValue = FString::Printf(TEXT("Struct<%s>"), *Struct->GetName());

                // 尝试使用ExportText导出结构体内容
                FString ExportedText;
                Property->ExportText_InContainer(0, ExportedText, TargetActor, TargetActor, TargetActor, PPF_None);

                if (!ExportedText.IsEmpty() && ExportedText.Len() < 200) // 限制长度
                {
                    PropertyValue = ExportedText;
                }
            }
        }
        else if (FObjectProperty* ObjectProp = CastField<FObjectProperty>(Property))
        {
            UObject* Object = ObjectProp->GetPropertyValue(PropertyValuePtr);
            if (Object)
            {
                PropertyValue = FString::Printf(TEXT("%s (%s)"),
                    *Object->GetName(), *Object->GetClass()->GetName());
            }
            else
            {
                PropertyValue = TEXT("None");
            }
        }
        else if (FArrayProperty* ArrayProp = CastField<FArrayProperty>(Property))
        {
            // 处理数组类型
            FScriptArray* Array = ArrayProp->GetPropertyValuePtr(PropertyValuePtr);
            PropertyValue = FString::Printf(TEXT("Array[%d]"), Array ? Array->Num() : 0);

            // 显示数组元素的简要信息
            if (Array && Array->Num() > 0)
            {
                FProperty* InnerProp = ArrayProp->Inner;
                if (FStructProperty* InnerStructProp = CastField<FStructProperty>(InnerProp))
                {
                    // 如果是特定类型的数组，显示更多信息
                    if (InnerStructProp->Struct == TBaseStructure<FVector>::Get())
                    {
                        FVector* FirstElement = reinterpret_cast<FVector*>(Array->GetData());
                        PropertyValue += FString::Printf(TEXT(" First:(%.1f,%.1f,%.1f)"),
                            FirstElement->X, FirstElement->Y, FirstElement->Z);
                    }
                }
            }
        }
        else if (FSetProperty* SetProp = CastField<FSetProperty>(Property))
        {
            // 处理集合类型
            FScriptSet* Set = SetProp->GetPropertyValuePtr(PropertyValuePtr);
            PropertyValue = FString::Printf(TEXT("Set[%d]"), Set ? Set->Num() : 0);
        }
        else if (FMapProperty* MapProp = CastField<FMapProperty>(Property))
        {
            // 处理映射类型
            FScriptMap* Map = MapProp->GetPropertyValuePtr(PropertyValuePtr);
            PropertyValue = FString::Printf(TEXT("Map[%d]"), Map ? Map->Num() : 0);
        }
        else
        {
            // 对于其他类型，尝试使用ExportText获取值
            FString ExportedText;
            Property->ExportText_InContainer(0, ExportedText, TargetActor, TargetActor, TargetActor, PPF_None);

            if (!ExportedText.IsEmpty() && ExportedText != TEXT("()"))
            {
                PropertyValue = ExportedText;
            }
            else
            {
                PropertyValue = TEXT("<Unsupported Type>");
            }

            UE_LOG(LogTemp, Verbose, TEXT("Unsupported property type: %s for property %s"),
                *PropertyType, *PropertyName);
        }

        // 打印属性信息
        UE_LOG(LogTemp, Display, TEXT("[%s] %s = %s"),
            *PropertyType,
            *PropertyName,
            *PropertyValue);

        if (!PropertyFlags.IsEmpty())
        {
            UE_LOG(LogTemp, Display, TEXT("      Flags: %s"), *PropertyFlags);
        }
    }

    UE_LOG(LogTemp, Display, TEXT("===================================="));
    UE_LOG(LogTemp, Display, TEXT("总计: %d 个属性"), PropertyCount);

    if (bOnlyBlueprintVisible)
    {
        UE_LOG(LogTemp, Display, TEXT("蓝图可见属性: %d 个"), BlueprintVisibleCount);
    }

    UE_LOG(LogTemp, Display, TEXT("=== 属性列表打印完成 ==="));
}