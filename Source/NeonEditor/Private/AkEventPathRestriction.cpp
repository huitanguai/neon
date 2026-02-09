#include "IPropertyTypeCustomization.h"
#include "PropertyCustomizationHelpers.h"
#include "AkAudioEvent.h"
#include "Editor.h"
#include "Modules/ModuleManager.h"

class FAkEventPathRestriction : public IPropertyTypeCustomization
{
public:
    static TSharedRef<IPropertyTypeCustomization> MakeInstance()
    {
        return MakeShareable(new FAkEventPathRestriction);
    }

    virtual void CustomizeHeader(TSharedRef<IPropertyHandle> PropertyHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& CustomizationUtils) override
    {
        TSharedPtr<IPropertyHandle> AkEventHandle = PropertyHandle->GetChildHandle("AkEvent");

        if (AkEventHandle.IsValid())
        {
            HeaderRow
                .NameContent()
                [
                    PropertyHandle->CreatePropertyNameWidget()
                ]
                .ValueContent()
                [
                    SNew(SObjectPropertyEntryBox)
                        .PropertyHandle(AkEventHandle)
                        .AllowedClass(UAkAudioEvent::StaticClass())
                        .DisplayThumbnail(true)
                        .OnShouldFilterAsset(this, &FAkEventPathRestriction::OnShouldFilterAsset)
                ];
        }
    }

    virtual void CustomizeChildren(TSharedRef<IPropertyHandle> PropertyHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& CustomizationUtils) override {}

    // 过滤逻辑：返回 true 表示隐藏，返回 false 表示显示
    bool OnShouldFilterAsset(const FAssetData& AssetData)
    {
        // 硬编码三个路径
        const static FString Path1 = TEXT("/Game/WwiseAudio/Events/Character/Famale/VO"); // 这里Female拼成了Famale是故意的，因为之前Wwise里有人拼错了，导致UE里的目录也是错的。。。。
        const static FString Path2 = TEXT("/Game/WwiseAudio/Events/Character/Male/VO");
        const static FString Path3 = TEXT("/Game/WwiseAudio/Events/Voice");

        FString AssetPath = AssetData.PackagePath.ToString();

        if (AssetPath.StartsWith(Path1) || AssetPath.StartsWith(Path2) || AssetPath.StartsWith(Path3))
        {
            return false;
        }

        return true;
    }
};

// 暴露一个全局函数用于注册
void RegisterAkEventPathRestriction()
{
    FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");

    // 来自GameAudioSubsystem.h
    PropertyModule.RegisterCustomPropertyTypeLayout(
        "RestrictedAkEvent",
        FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FAkEventPathRestriction::MakeInstance)
    );
}