#pragma once

#include "CoreMinimal.h"
#include "IPropertyTypeCustomization.h"
#include "PropertyHandle.h"

class IPropertyUtilities;

class FTaskStateTreeConditionEnumCustomization : public IPropertyTypeCustomization
{
public:
	static TSharedRef<IPropertyTypeCustomization> MakeInstance();

	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> PropertyHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& CustomizationUtils) override;
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> PropertyHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& CustomizationUtils) override;

private:
	TSharedPtr<IPropertyHandle> EnumTypeHandle;
	TSharedPtr<IPropertyHandle> LeftHandle;
	TSharedPtr<IPropertyHandle> RightHandle;
	TSharedPtr<IPropertyUtilities> PropertyUtilities;

	TSharedRef<SWidget> MakeEnumClassPicker();
	TSharedRef<SWidget> MakeRightValuePicker();
	FText GetRightValueText() const;
};