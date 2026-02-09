#include "StateTreeAnyEnumCustomization.h"
#include "DetailWidgetRow.h"
#include "IDetailChildrenBuilder.h"
#include "IPropertyUtilities.h"
#include "Widgets/Input/SComboButton.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "UObject/UObjectIterator.h"
#include "DetailLayoutBuilder.h"
#include "NeonGame/Task/StateTree/Node/Task/TaskStateTreeCondition.h"

#define LOCTEXT_NAMESPACE "TaskStateTreeEditor"

TSharedRef<IPropertyTypeCustomization> FTaskStateTreeConditionEnumCustomization::MakeInstance()
{
    return MakeShareable(new FTaskStateTreeConditionEnumCustomization);
}

void FTaskStateTreeConditionEnumCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> PropertyHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& CustomizationUtils)
{
    // 显示属性名
    //HeaderRow.NameContent()[PropertyHandle->CreatePropertyNameWidget()];
}

void FTaskStateTreeConditionEnumCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> PropertyHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& CustomizationUtils)
{
    EnumTypeHandle = PropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FTaskStateTreeCondition_Enum, EnumType));
    LeftHandle = PropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FTaskStateTreeCondition_Enum, LeftValue));
    RightHandle = PropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FTaskStateTreeCondition_Enum, RightValue));
    PropertyUtilities = CustomizationUtils.GetPropertyUtilities();

    // 1. 绘制 bInvert
    TSharedPtr<IPropertyHandle> InvertHandle = PropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FTaskStateTreeConditionBase, bInvert));
    if (InvertHandle.IsValid())
    {
        ChildBuilder.AddProperty(InvertHandle.ToSharedRef());
    }

    // 2. 绘制 EnumType (自定义选择器)
    ChildBuilder.AddCustomRow(LOCTEXT("EnumClassRow", "Enum Class"))
    .NameContent()[EnumTypeHandle->CreatePropertyNameWidget()]
    .ValueContent()[MakeEnumClassPicker()];

    // 3. 绘制 LeftValue (支持 StateTree 原生绑定按钮)
    ChildBuilder.AddProperty(LeftHandle.ToSharedRef());

    // 4. 绘制 RightValue (根据 EnumType 动态生成的下拉框)
    ChildBuilder.AddCustomRow(LOCTEXT("RightValueRow", "Compare Value"))
    .NameContent()[RightHandle->CreatePropertyNameWidget()]
    .ValueContent()[MakeRightValuePicker()];
}

TSharedRef<SWidget> FTaskStateTreeConditionEnumCustomization::MakeEnumClassPicker()
{
    return SNew(SComboButton)
    .OnGetMenuContent_Lambda([this]() {
        FMenuBuilder MenuBuilder(true, nullptr);
        for (TObjectIterator<UEnum> It; It; ++It)
        {
            UEnum* CurEnum = *It;
            // 过滤掉引擎内部自动生成的枚举和无效枚举
            if (!CurEnum->GetName().StartsWith(TEXT("E__")) && CurEnum->GetOutermost() != GetTransientPackage())
            {
                MenuBuilder.AddMenuEntry(
                    FText::FromString(CurEnum->GetName()),
                    FText::FromString(CurEnum->GetPathName()),
                    FSlateIcon(),
                    FUIAction(FExecuteAction::CreateLambda([this, CurEnum]() {
                        EnumTypeHandle->SetValue(CurEnum);
                        RightHandle->SetValue((int64)0); 
                        if (PropertyUtilities.IsValid()) PropertyUtilities->ForceRefresh();
                    }))
                );
            }
        }
        return MenuBuilder.MakeWidget();
    })
    .ButtonContent()
    [
        SNew(STextBlock)
        .Text_Lambda([this]() {
            UObject* Obj;
            return (EnumTypeHandle->GetValue(Obj) == FPropertyAccess::Success && Obj) 
                ? FText::FromString(Obj->GetName()) : LOCTEXT("SelectEnumClass", "Select Enum Class...");
        })
        .Font(IDetailLayoutBuilder::GetDetailFont())
    ];
}

TSharedRef<SWidget> FTaskStateTreeConditionEnumCustomization::MakeRightValuePicker()
{
    return SNew(SComboButton)
    .IsEnabled_Lambda([this]() {
        UObject* Obj;
        return EnumTypeHandle->GetValue(Obj) == FPropertyAccess::Success && Obj != nullptr;
    })
    .OnGetMenuContent_Lambda([this]() {
        FMenuBuilder MenuBuilder(true, nullptr);
        UObject* Obj;
        EnumTypeHandle->GetValue(Obj);
        if (UEnum* TargetEnum = Cast<UEnum>(Obj))
        {
            for (int32 i = 0; i < TargetEnum->NumEnums() - 1; ++i)
            {
                if (TargetEnum->HasMetaData(TEXT("Hidden"), i)) continue;
                int64 Val = TargetEnum->GetValueByIndex(i);
                MenuBuilder.AddMenuEntry(
                    TargetEnum->GetDisplayNameTextByIndex(i),
                    FText::GetEmpty(),
                    FSlateIcon(),
                    FUIAction(FExecuteAction::CreateLambda([this, Val]() {
                        RightHandle->SetValue(Val);
                    }))
                );
            }
        }
        return MenuBuilder.MakeWidget();
    })
    .ButtonContent()
    [
        SNew(STextBlock)
        .Text(this, &FTaskStateTreeConditionEnumCustomization::GetRightValueText)
        .Font(IDetailLayoutBuilder::GetDetailFont())
    ];
}

FText FTaskStateTreeConditionEnumCustomization::GetRightValueText() const
{
    UObject* Obj;
    int64 CurVal;
    if (EnumTypeHandle->GetValue(Obj) == FPropertyAccess::Success && 
        RightHandle->GetValue(CurVal) == FPropertyAccess::Success && Obj)
    {
        if (UEnum* TargetEnum = Cast<UEnum>(Obj))
        {
            return TargetEnum->GetDisplayNameTextByValue(CurVal);
        }
    }
    return LOCTEXT("SelectValue", "Select Value...");
}

#undef LOCTEXT_NAMESPACE