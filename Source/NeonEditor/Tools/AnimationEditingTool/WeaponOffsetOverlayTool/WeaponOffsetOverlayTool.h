#pragma once

#include "CoreMinimal.h"
#include "PropertyCustomizationHelpers.h"
#include "Equipment/LyraEquipmentDefinition.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "GameFramework/Character.h"
#include "Weapons/NeonWeaponDataAsset.h"
#include "Widgets/SCompoundWidget.h"
#include "NeonGame/Item/ItemData.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "Widgets/Text/STextBlock.h"

class UCameraAnimationSequence;

//武器偏移编辑器工具控件
class NEONEDITOR_API SWeaponOffsetOverlayTool: public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWeaponOffsetOverlayTool) {}		
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);	

private:

	//武器列表
	UDataTable* WeaponTable = nullptr;

	//当前角色
	ACharacter* MainCharacter = nullptr;

	//当前使用的武器数据
	UNeonShootWeaponDataAsset* CurrentWeaponData = nullptr;
	//UNeonShootWeaponDataAsset

	//可用武器列表
	TArray<FItemData*> WeaponList;

	//武器选项
	TArray<TSharedPtr<FString>> WeaponOptions;

	//想要切换的武器序号
	uint8 SelectWeaponIndex = 0;

	//武器DA路径标签
	TSharedPtr<STextBlock> WeaponDataTextBlock;

	ULyraEquipmentManagerComponent* EquipmentManagerComponent = nullptr;		

	//当前OverlayPoses数据
	TMap<TObjectPtr<UAnimSequence>, FWeaponOverlayPoseData> CurrentOverlayPoses;

	//当前选中的OverlayPoses控件
	TSharedPtr<SObjectPropertyEntryBox> OverlayPosesSelector;

	//偏移数据属性面板
	TSharedPtr<IDetailsView> DetailsView;

	//相机数据属性面板
	TSharedPtr<IDetailsView> CameraDetailsView;
	
	//获取当前角色
	//打开动画蓝图武器编辑开关，每帧更新武器数据
	void OpenAnimInstanceEditMode();

	//获取当前角色武器管理组件和堆栈
	void GetCurrentEquipmentStacks();

	//加载武器列表
	void LoadWeaponList();

	//生成选择的武器标签
	TSharedRef<SWidget> MakeWidgetForOption(TSharedPtr<FString> InOption);
	
	//切换选择的武器
	void OnSelectWeaponChange(TSharedPtr<FString> NewSelection, ESelectInfo::Type SelectInfo);

	FText GetCurrentWeaponText() const; 
	
	//切换武器按钮功能
	FReply OnChangeWeaponClicked();

	//切换武器按钮功能
	FReply UpdateWeaponData();

	//保存按钮功能
	FReply OnSaveClicked();

	//重置按钮功能
	FReply OnResetClicked();

	//打开资产按钮功能
	FReply OnOpenAssetClicked(UObject* Asset);

	//全部武器配置
	TSharedPtr<SObjectPropertyEntryBox> AllWeapon;

	//创建一个浮点类型带滑条的控制模块
	TSharedRef<SVerticalBox> CreateFloatSlider(const FString& Title, float MinValue, float MaxValue, float& Parament);

	//创建一个相机动画编辑选择模块
	TSharedRef<SVerticalBox> CreateCameraSlider(const FString& Title,  TObjectPtr<UCameraAnimationSequence> Parament);

	//枪感配置
	TSharedPtr<SVerticalBox> ShootSetting;

	//相机配置
	TSharedPtr<SVerticalBox> CameraSetting;

	//重画枪感部分UI
	void RebuildShootPart();

	//重画相机部分UI
	void RebuildCameraPart();
};
