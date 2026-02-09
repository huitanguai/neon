#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Input/SComboBox.h"
#include "IDetailsView.h"

class USkeletalMesh;
class SEditableTextBox;

class NEONEDITOR_API SWeaponAssetGeneratorTool : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SWeaponAssetGeneratorTool) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

private:
    // 武器类型选项
    TArray<TSharedPtr<FString>> WeaponTypeOptions;

    // 武器数值ID输入框
    TSharedPtr<SEditableTextBox> WeaponDataIdTextBox;
    
    TSharedPtr<FString> SelectedWeaponType;

    // 添加缺失的方法声明
    TSharedRef<SWidget> MakeWeaponTypeWidget(TSharedPtr<FString> InOption);
    void OnWeaponTypeSelected(TSharedPtr<FString> NewSelection, ESelectInfo::Type SelectInfo);
    FText GetSelectedWeaponTypeText() const;

    // 武器ID输入框
    TSharedPtr<SEditableTextBox> WeaponIdTextBox;

    // 生成按钮点击处理
    FReply OnGenerateClicked();

    // 创建文件夹结构
    bool CreateFolderStructure(const FString& BasePath, const FString& WeaponType, const FString& WeaponId);

    // 创建资产的通用方法
    template<typename T>
    T* CreateAsset(const FString& AssetPath, const FString& AssetName);

    // 详细信息面板
    TSharedPtr<IDetailsView> DetailsView;

    UBlueprint* CreateBlueprintAsset(const FString& AssetPath, const FString& AssetName, const FString& ParentBlueprintPath);
};

// WeaponAssetGeneratorTool.h
class SSkeletalMeshPickerWindow : public SWindow
{
public:
    SLATE_BEGIN_ARGS(SSkeletalMeshPickerWindow){}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    USkeletalMesh* GetSelectedMesh() const { return SelectedMesh; }

private:
    TObjectPtr<USkeletalMesh> SelectedMesh;
    void OnAssetSelected(const FAssetData& AssetData);
    FReply OnConfirmClicked();
    FReply OnCancelClicked();
    FString GetSelectedMeshPath() const;
};