#include "UI/Common/ComboBoxText.h"

#include "Widgets/SNullWidget.h"
#include "UObject/EditorObjectVersion.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/Font.h"
#include "Styling/DefaultStyleCache.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ComboBoxText)

#define LOCTEXT_NAMESPACE "UMG"

///////////////////////////////////////////////////// 
// UComboBoxText 

UComboBoxText::UComboBoxText(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 使用默认样式缓存
	WidgetStyle = UE::Slate::Private::FDefaultStyleCache::GetRuntime().GetComboBoxStyle();
	ItemStyle = UE::Slate::Private::FDefaultStyleCache::GetRuntime().GetTableRowStyle();
	ScrollBarStyle = UE::Slate::Private::FDefaultStyleCache::GetRuntime().GetScrollBarStyle();

#if WITH_EDITOR 
	if (IsEditorWidget())
	{
		WidgetStyle = UE::Slate::Private::FDefaultStyleCache::GetEditor().GetComboBoxStyle();
		ItemStyle = UE::Slate::Private::FDefaultStyleCache::GetEditor().GetTableRowStyle();
		ScrollBarStyle = UE::Slate::Private::FDefaultStyleCache::GetEditor().GetScrollBarStyle();
	}
#endif 

	ForegroundColor = ItemStyle.TextColor;
	bIsFocusable = true;

	ContentPadding = FMargin(4.0, 2.0);
	MaxListHeight = 450.0f;
	HasDownArrow = true;
	EnableGamepadNavigationMode = true;

	if (!IsRunningDedicatedServer())
	{
		static ConstructorHelpers::FObjectFinder<UFont> RobotoFontObj(*UWidget::GetDefaultFontName());
		Font = FSlateFontInfo(RobotoFontObj.Object, 16, FName("Bold"));
	}
}

void UComboBoxText::PostInitProperties()
{
	Super::PostInitProperties();

	// 从默认设置初始化选项
	for (const FText& DefaultOption : DefaultOptions)
	{
		AddOption(DefaultOption);
	}
}

void UComboBoxText::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);

	MyComboBox.Reset();
	ComboBoxContent.Reset();
}

void UComboBoxText::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);

	Ar.UsingCustomVersion(FEditorObjectVersion::GUID);
}

void UComboBoxText::PostLoad()
{
	Super::PostLoad();

	// 从默认设置初始化选项
	for (const FText& DefaultOption : DefaultOptions)
	{
		AddOption(DefaultOption);
	}

	if (GetLinkerCustomVersion(FEditorObjectVersion::GUID) < FEditorObjectVersion::ComboBoxControllerSupportUpdate)
	{
		EnableGamepadNavigationMode = false;
	}
}

TSharedRef<SWidget> UComboBoxText::RebuildWidget()
{
	const int32 InitialIndex = FindOptionIndex(SelectedOption);
	if (InitialIndex != -1)
	{
		CurrentOptionPtr = Options[InitialIndex];
	}

	MyComboBox =
		SNew(SComboBox< TSharedPtr<FText> >)
		.ComboBoxStyle(&WidgetStyle)
		.ItemStyle(&ItemStyle)
		.ForegroundColor(ForegroundColor)
		.OptionsSource(&Options)
		.InitiallySelectedItem(CurrentOptionPtr)
		.ContentPadding(ContentPadding)
		.MaxListHeight(MaxListHeight)
		.HasDownArrow(HasDownArrow)
		.EnableGamepadNavigationMode(EnableGamepadNavigationMode)
		.OnGenerateWidget(BIND_UOBJECT_DELEGATE(SComboBox< TSharedPtr<FText> >::FOnGenerateWidget, HandleGenerateWidget))
		.OnSelectionChanged(BIND_UOBJECT_DELEGATE(SComboBox< TSharedPtr<FText> >::FOnSelectionChanged, HandleSelectionChanged))
		.OnComboBoxOpening(BIND_UOBJECT_DELEGATE(FOnComboBoxOpening, HandleOpening))
		.ScrollBarStyle(&ScrollBarStyle)
		.IsFocusable(bIsFocusable)
		[
			SAssignNew(ComboBoxContent, SBox)
		];

	if (InitialIndex != -1)
	{
		// 为初始选中的项生成 Widget
		UpdateOrGenerateWidget(CurrentOptionPtr);
	}

	return MyComboBox.ToSharedRef();
}

void UComboBoxText::AddOption(const FText& Option)
{
	// 使用 FText 指针
	Options.Add(MakeShareable(new FText(Option)));

	RefreshOptions();
}

bool UComboBoxText::RemoveOption(const FText& Option)
{
	const int32 OptionIndex = FindOptionIndex(Option);

	if (OptionIndex != -1)
	{
		if (Options[OptionIndex] == CurrentOptionPtr)
		{
			ClearSelection();
		}

		Options.RemoveAt(OptionIndex);

		RefreshOptions();

		return true;
	}

	return false;
}

int32 UComboBoxText::FindOptionIndex(const FText& Option) const
{
	for (int32 OptionIndex = 0; OptionIndex < Options.Num(); OptionIndex++)
	{
		const TSharedPtr<FText>& OptionAtIndex = Options[OptionIndex];

		// 使用 EqualTo 进行 FText 内容比较
		if (OptionAtIndex->EqualTo(Option))
		{
			return OptionIndex;
		}
	}

	return -1;
}

FText UComboBoxText::GetOptionAtIndex(int32 Index) const
{
	if (Index >= 0 && Index < Options.Num())
	{
		return *(Options[Index]);
	}
	return FText::GetEmpty();
}

void UComboBoxText::ClearOptions()
{
	ClearSelection();

	Options.Empty();

	if (MyComboBox.IsValid())
	{
		MyComboBox->RefreshOptions();
	}
}

void UComboBoxText::ClearSelection()
{
	CurrentOptionPtr.Reset();

	if (MyComboBox.IsValid())
	{
		MyComboBox->ClearSelection();
	}

	if (ComboBoxContent.IsValid())
	{
		ComboBoxContent->SetContent(SNullWidget::NullWidget);
	}
}

void UComboBoxText::RefreshOptions()
{
	if (MyComboBox.IsValid())
	{
		MyComboBox->RefreshOptions();
	}
}

void UComboBoxText::SetSelectedOption(FText Option)
{
	const int32 InitialIndex = FindOptionIndex(Option);
	SetSelectedIndex(InitialIndex);
}

void UComboBoxText::SetSelectedIndex(const int32 Index)
{
	if (Options.IsValidIndex(Index))
	{
		CurrentOptionPtr = Options[Index];
		// Don't select item if its already selected
		if (!SelectedOption.EqualTo(*CurrentOptionPtr))
		{
			BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::SelectedOption);
			SelectedOption = *CurrentOptionPtr;

			if (ComboBoxContent.IsValid())
			{
				MyComboBox->SetSelectedItem(CurrentOptionPtr);
				UpdateOrGenerateWidget(CurrentOptionPtr);
			}
			else
			{
				HandleSelectionChanged(CurrentOptionPtr, ESelectInfo::Direct);
			}
		}
	}
}

FText UComboBoxText::GetSelectedOption() const
{
	if (CurrentOptionPtr.IsValid())
	{
		return *CurrentOptionPtr;
	}
	return FText::GetEmpty();
}

int32 UComboBoxText::GetSelectedIndex() const
{
	if (CurrentOptionPtr.IsValid())
	{
		for (int32 OptionIndex = 0; OptionIndex < Options.Num(); ++OptionIndex)
		{
			if (Options[OptionIndex] == CurrentOptionPtr)
			{
				return OptionIndex;
			}
		}
	}

	return -1;
}

int32 UComboBoxText::GetOptionCount() const
{
	return Options.Num();
}

bool UComboBoxText::IsOpen() const
{
	return MyComboBox.IsValid() && MyComboBox->IsOpen();
}

void UComboBoxText::PopulateOptionsFromTextArray(const TArray<FText>& OptionsArray)
{
	// Remember current selection so we can restore it when possible.
	const FText PreviouslySelected = GetSelectedOption();

	// Update the editable defaults too (keeps editor/serialization behavior consistent).
	DefaultOptions = OptionsArray;

	// Rebuild the runtime options list.
	Options.Empty(OptionsArray.Num());
	for (const FText& Option : OptionsArray)
	{
		Options.Add(MakeShareable(new FText(Option)));
	}

	// Refresh the slate widget if it already exists.
	RefreshOptions();

	// Try to keep the previous selection if it still exists.
	const int32 NewSelectedIndex = FindOptionIndex(PreviouslySelected);
	if (NewSelectedIndex != -1)
	{
		SetSelectedIndex(NewSelectedIndex);
	}
	else
	{
		ClearSelection();
	}
}

void UComboBoxText::SetContentPadding(FMargin InPadding)
{
	ContentPadding = InPadding;
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetButtonContentPadding(InPadding);
	}
}

FMargin UComboBoxText::GetContentPadding() const
{
	return ContentPadding;
}

void UComboBoxText::SetEnableGamepadNavigationMode(bool InEnableGamepadNavigationMode)
{
	EnableGamepadNavigationMode = InEnableGamepadNavigationMode;
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetEnableGamepadNavigationMode(EnableGamepadNavigationMode);
	}
}

bool UComboBoxText::IsEnableGamepadNavigationMode() const
{
	return EnableGamepadNavigationMode;
}

bool UComboBoxText::IsHasDownArrow() const
{
	return HasDownArrow;
}

void UComboBoxText::SetHasDownArrow(bool InHasDownArrow)
{
	HasDownArrow = InHasDownArrow;
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetHasDownArrow(HasDownArrow);
	}
}

float UComboBoxText::GetMaxListHeight() const
{
	return MaxListHeight;
}

void UComboBoxText::SetMaxListHeight(float InMaxHeight)
{
	MaxListHeight = InMaxHeight;
	if (MyComboBox.IsValid())
	{
		MyComboBox->SetMaxHeight(MaxListHeight);
	}
}

const FSlateFontInfo& UComboBoxText::GetFont() const
{
	return Font;
}

const FComboBoxStyle& UComboBoxText::GetWidgetStyle() const
{
	return WidgetStyle;
}

const FTableRowStyle& UComboBoxText::GetItemStyle() const
{
	return ItemStyle;
}

const FScrollBarStyle& UComboBoxText::GetScrollBarStyle() const
{
	return ScrollBarStyle;
}

bool UComboBoxText::IsFocusable() const
{
	return bIsFocusable;
}

FSlateColor UComboBoxText::GetForegroundColor() const
{
	return ForegroundColor;
}

void UComboBoxText::SetWidgetStyle(const FComboBoxStyle& InWidgetStyle)
{
	WidgetStyle = InWidgetStyle;
	if (MyComboBox.IsValid())
	{
		MyComboBox->InvalidateStyle();
	}
}

void UComboBoxText::SetItemStyle(const FTableRowStyle& InItemStyle)
{
	ItemStyle = InItemStyle;
	if (MyComboBox.IsValid())
	{
		MyComboBox->InvalidateItemStyle();
	}
}

void UComboBoxText::InitScrollBarStyle(const FScrollBarStyle& InScrollBarStyle)
{
	ensureMsgf(!MyComboBox.IsValid(), TEXT("The widget is already created."));
	ScrollBarStyle = InScrollBarStyle;
}

void UComboBoxText::InitFont(FSlateFontInfo InFont)
{
	ensureMsgf(!MyComboBox.IsValid(), TEXT("The widget is already created."));
	Font = InFont;
}

void UComboBoxText::InitIsFocusable(bool InIsFocusable)
{
	ensureMsgf(!MyComboBox.IsValid(), TEXT("The widget is already created."));
	bIsFocusable = InIsFocusable;
}

void UComboBoxText::InitForegroundColor(FSlateColor InForegroundColor)
{
	ensureMsgf(!MyComboBox.IsValid(), TEXT("The widget is already created."));
	ForegroundColor = InForegroundColor;
}

void UComboBoxText::UpdateOrGenerateWidget(TSharedPtr<FText> Item)
{
	// 如果存在默认的 TextBlock，直接更新文本
	if (DefaultComboBoxContent.IsValid() && (IsDesignTime() || OnGenerateWidgetEvent.IsBound()))
	{
		const FText TextItem = Item.IsValid() ? *Item : FText::GetEmpty();
		DefaultComboBoxContent.Pin()->SetText(TextItem);
	}
	else if (ComboBoxContent.IsValid())
	{
		DefaultComboBoxContent.Reset();
		ComboBoxContent->SetContent(HandleGenerateWidget(Item));
	}
}

TSharedRef<SWidget> UComboBoxText::HandleGenerateWidget(TSharedPtr<FText> Item) const
{
	const FText TextItem = Item.IsValid() ? *Item : FText::GetEmpty();

	// 调用用户的 Delegate 以生成自定义 Widget
	if (!IsDesignTime() && OnGenerateWidgetEvent.IsBound())
	{
		UWidget* Widget = OnGenerateWidgetEvent.Execute(TextItem);
		if (Widget != NULL)
		{
			return Widget->TakeWidget();
		}
	}

	// 如果没有生成，创建一个默认的 TextBlock
	return SNew(STextBlock)
		.Text(TextItem)
		.Font(Font);
}

void UComboBoxText::HandleSelectionChanged(TSharedPtr<FText> Item, ESelectInfo::Type SelectionType)
{
	CurrentOptionPtr = Item;
	BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::SelectedOption);
	SelectedOption = CurrentOptionPtr.IsValid() ? *CurrentOptionPtr : FText::GetEmpty();

	// 当选择改变时，重新生成内容区域的 Widget
	if (ComboBoxContent.IsValid())
	{
		UpdateOrGenerateWidget(CurrentOptionPtr);
	}

	if (!IsDesignTime())
	{
		OnSelectionChanged.Broadcast(Item.IsValid() ? *Item : FText::GetEmpty(), SelectionType);
	}
}

void UComboBoxText::HandleOpening()
{
	OnOpening.Broadcast();
}

#if WITH_EDITOR 

const FText UComboBoxText::GetPaletteCategory()
{
	return LOCTEXT("Input", "Input");
}

#endif 

///////////////////////////////////////////////////// 

#undef LOCTEXT_NAMESPACE

