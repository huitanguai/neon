#include "NeonTaskLevelInstanceCustomization.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "Widgets/Input/SButton.h"
#include "Task/NeonTaskLevelInstance.h"
#include "EditorUtilityWidgetBlueprint.h"
#include "EditorUtilitySubsystem.h"

TSharedRef<IDetailCustomization> FNeonTaskLevelInstanceCustomization::MakeInstance() { return MakeShareable(new FNeonTaskLevelInstanceCustomization); }

void FNeonTaskLevelInstanceCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	TArray<TWeakObjectPtr<UObject>> Objects;
	DetailBuilder.GetObjectsBeingCustomized(Objects);
	auto TargetActor = Cast<ANeonTaskLevelInstance>(Objects[0].Get());

	// 在 AddCustomRow 逻辑中
	DetailBuilder.EditCategory("Task Tools")
	.AddCustomRow(FText::FromString("Searcher"))
	[
		SNew(SButton)
		.Text(FText::FromString("Open Location Searcher"))
		// 1. 状态控制
		.IsEnabled_Lambda([TargetActor]() { 
			return IsValid(TargetActor) && TargetActor->IsEditingMode(); 
		})
		// 2. 动态提示信息 (ToolTip)
		.ToolTipText_Lambda([TargetActor]() {
			if (!IsValid(TargetActor)) return FText::FromString(TEXT("无效的 Actor"));
        
			if (TargetActor->IsEditingMode())
			{
				return FText::FromString(TEXT("打开搜索面板，查找该 LevelInstance 内的注册组件。"));
			}
			else
			{
				return FText::FromString(TEXT("不可用：请先在场景中点击 'Edit' 进入 Level Instance 编辑模式。"));
			}
		})
		.OnClicked(this, &FNeonTaskLevelInstanceCustomization::OnClickSearchButton, TWeakObjectPtr<ANeonTaskLevelInstance>(TargetActor))
	];
}

FReply FNeonTaskLevelInstanceCustomization::OnClickSearchButton(TWeakObjectPtr<ANeonTaskLevelInstance> Target)
{
	if (Target.IsValid())
	{
		// 1. 获取编辑器 Utility 子系统
		UEditorUtilitySubsystem* EUS = GEditor->GetEditorSubsystem<UEditorUtilitySubsystem>();
        
		// 2. 加载你的 EUW 蓝图资源
		UEditorUtilityWidgetBlueprint* WidgetBP = LoadObject<UEditorUtilityWidgetBlueprint>(nullptr, TEXT("/Game/Editor/Tools/EUW_TaskLevelInstanceSearchTools"));
        
		if (IsValid(WidgetBP) && IsValid(EUS))
		{
			// 3. 生成并打开窗口
			UEditorUtilityWidget* CreatedWidget = EUS->SpawnAndRegisterTab(WidgetBP);
            
			if (IsValid(CreatedWidget))
			{
				// 4. 初始化变量
				// 方式 A：如果你的 EUW 变量名为 "TargetLevelInstance" 并且勾选了 "Expose on Spawn"
				// 我们可以使用反射来设置，这样即使不引用蓝图生成的类名也能成功
				FObjectProperty* TargetProp = FindFProperty<FObjectProperty>(CreatedWidget->GetClass(), TEXT("TargetLevelInstance"));
				if (TargetProp)
				{
					TargetProp->SetObjectPropertyValue_InContainer(CreatedWidget, Target.Get());
				}
			}
		}
	}
	return FReply::Handled();
}