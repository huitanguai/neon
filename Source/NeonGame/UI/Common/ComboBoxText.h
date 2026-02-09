#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"
#include "Fonts/SlateFontInfo.h"
#include "Layout/Margin.h"
#include "Styling/SlateColor.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SWidget.h"
#include "Widgets/Input/SComboBox.h"
#include "Components/Widget.h"

#include "ComboBoxText.generated.h"

// 定义针对 FText 的生成 Widget 委托
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(UWidget*, FGenerateWidgetForText, FText, Item);

/**
 * The combobox allows you to display a list of options to the user in a dropdown menu for them to select one.
 * Text version supports Localization.
 */
UCLASS(meta = (DisplayName = "ComboBox (Text)"), MinimalAPI)
class UComboBoxText : public UWidget
{
	GENERATED_UCLASS_BODY()

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSelectionChangedEvent, FText, SelectedItem, ESelectInfo::Type, SelectionType);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnOpeningEvent);

private:

	/** The default list of items to be displayed on the combobox. */
	UPROPERTY(EditAnywhere, Category = Content)
	TArray<FText> DefaultOptions;

	/** The item in the combobox to select by default */
	UPROPERTY(EditAnywhere, FieldNotify, Category = Content)
	FText SelectedOption;

public:

	/** The style. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Getter, Setter, Category = Style, meta = (DisplayName = "Style"))
	FComboBoxStyle WidgetStyle;

	/** The item row style. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Getter, Setter, Category = Style)
	FTableRowStyle ItemStyle;

	/** The scroll bar style. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Getter, Category = "Style")
	FScrollBarStyle ScrollBarStyle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Getter, Setter, Category = Content)
	FMargin ContentPadding;

	/** The max height of the combobox list that opens */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Getter, Setter, Category = Content, AdvancedDisplay)
	float MaxListHeight;

	/**
	* When false, the down arrow is not generated and it is up to the API consumer
	* to make their own visual hint that this is a drop down.
	*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Getter = "IsHasDownArrow", Setter = "SetHasDownArrow", Category = Content, AdvancedDisplay)
	bool HasDownArrow;

	/**
	* When false, directional keys will change the selection. When true, ComboBox
	* must be activated and will only capture arrow input while activated.
	*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Getter = "IsEnableGamepadNavigationMode", Setter = "SetEnableGamepadNavigationMode", Category = Content, AdvancedDisplay)
	bool EnableGamepadNavigationMode;

	/**
	* The default font to use in the combobox, only applies if you're not implementing OnGenerateWidgetEvent
	* to factory each new entry.
	*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Getter, Category = Style)
	FSlateFontInfo Font;

	/** The foreground color to pass through the hierarchy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Getter, Category = Style, meta = (DesignerRebuild))
	FSlateColor ForegroundColor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Getter = "IsFocusable", Category = Interaction)
	bool bIsFocusable;

public: // Events 

	/** Called when the widget is needed for the item. */
	UPROPERTY(EditAnywhere, Category = Events, meta = (IsBindableEvent = "True"))
	FGenerateWidgetForText OnGenerateWidgetEvent;

	/** Called when a new item is selected in the combobox. */
	UPROPERTY(BlueprintAssignable, Category = Events)
	FOnSelectionChangedEvent OnSelectionChanged;

	/** Called when the combobox is opening */
	UPROPERTY(BlueprintAssignable, Category = Events)
	FOnOpeningEvent OnOpening;

public:

	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	void AddOption(const FText& Option);

	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	bool RemoveOption(const FText& Option);

	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	int32 FindOptionIndex(const FText& Option) const;

	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	FText GetOptionAtIndex(int32 Index) const;

	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	void ClearOptions();

	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	void ClearSelection();

	/**
	* Refreshes the list of options. If you added new ones, and want to update the list even if it's
	* currently being displayed use this.
	*/
	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	void RefreshOptions();

	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	void SetSelectedOption(FText Option);

	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	void SetSelectedIndex(const int32 Index);

	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	FText GetSelectedOption() const;

	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	int32 GetSelectedIndex() const;

	/** Returns the number of options */
	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	int32 GetOptionCount() const;

	UFUNCTION(BlueprintCallable, Category = "ComboBox", Meta = (ReturnDisplayName = "bOpen"))
	bool IsOpen() const;
	
	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	void PopulateOptionsFromTextArray(const TArray<FText>& OptionsArray);

	//~ Begin UVisual Interface 
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	//~ End UVisual Interface 

	/** Set the padding for content. */
	void SetContentPadding(FMargin InPadding);

	/** Get the padding for content. */
	FMargin GetContentPadding() const;

	/** Is the combobox navigated by gamepad. */
	bool IsEnableGamepadNavigationMode() const;

	/** Set whether the combobox is navigated by gamepad. */
	void SetEnableGamepadNavigationMode(bool InEnableGamepadNavigationMode);

	/** Is the combobox arrow showing. */
	bool IsHasDownArrow() const;

	/** Set whether the combobox arrow is showing. */
	void SetHasDownArrow(bool InHasDownArrow);

	/** Get the maximum height of the combobox list. */
	float GetMaxListHeight() const;

	/** Set the maximum height of the combobox list. */
	void SetMaxListHeight(float InMaxHeight);

	/** Get the default font for Combobox if no OnGenerateWidgetEvent is specified. */
	const FSlateFontInfo& GetFont() const;

	/** Get the style of the combobox. */
	const FComboBoxStyle& GetWidgetStyle() const;

	/** Set the style of the combobox. */
	void SetWidgetStyle(const FComboBoxStyle& InWidgetStyle);

	/** Get the style of the items. */
	const FTableRowStyle& GetItemStyle() const;

	/** Set the style of the items. */
	void SetItemStyle(const FTableRowStyle& InItemStyle);

	/** Get the style of the scrollbar. */
	const FScrollBarStyle& GetScrollBarStyle() const;

	/** Is the combobox focusable. */
	bool IsFocusable() const;

	/** Get the foreground color of the button. */
	FSlateColor GetForegroundColor() const;

	//~ Begin UObject Interface 
	virtual void PostInitProperties() override;
	virtual void Serialize(FArchive& Ar) override;
	virtual void PostLoad() override;
	//~ End UObject Interface 

#if WITH_EDITOR 
	virtual const FText GetPaletteCategory() override;
#endif 

protected:
	/** Refresh ComboBoxContent with the correct widget/data when the selected option changes */
	void UpdateOrGenerateWidget(TSharedPtr<FText> Item);

	/** Called by slate when it needs to generate a new item for the combobox */
	virtual TSharedRef<SWidget> HandleGenerateWidget(TSharedPtr<FText> Item) const;

	/** Called by slate when the underlying combobox selection changes */
	virtual void HandleSelectionChanged(TSharedPtr<FText> Item, ESelectInfo::Type SelectionType);

	/** Called by slate when the underlying combobox is opening */
	virtual void HandleOpening();

	//~ Begin UWidget Interface 
	virtual TSharedRef<SWidget> RebuildWidget() override;
	//~ End UWidget Interface 

	/** Initialize the scrollbar style in the constructor before the SWidget is constructed. */
	void InitScrollBarStyle(const FScrollBarStyle& InScrollBarStyle);

	/** Initialize the default font in the constructor before the SWidget is constructed. */
	void InitFont(FSlateFontInfo InFont);

	/** Initialize IsFocusable in the constructor before the SWidget is constructed. */
	void InitIsFocusable(bool InIsFocusable);

	/** Initialize ForegroundColor in the constructor before the SWidget is constructed. */
	void InitForegroundColor(FSlateColor InForegroundColor);

protected:
	/** The true objects bound to the Slate combobox. */
	TArray< TSharedPtr<FText> > Options;

	/** A shared pointer to the underlying slate combobox */
	TSharedPtr< SComboBox< TSharedPtr<FText> > > MyComboBox;

	/** A shared pointer to a container that holds the combobox content that is selected */
	TSharedPtr< SBox > ComboBoxContent;

	/** If OnGenerateWidgetEvent is not bound, this will store the default STextBlock generated */
	TWeakPtr<STextBlock> DefaultComboBoxContent;

	/** A shared pointer to the current selected string */
	TSharedPtr<FText> CurrentOptionPtr;
};