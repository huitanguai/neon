// 

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SWidget.h"
#include "Components/TextWidgetTypes.h"
#include "RichTextBox.generated.h"

class SRichTextBlock;
class UDynamicRichTextBlockDecorator;

/**
 * The rich text box; support fancy text, image, hyperlink...
 *
 */
UCLASS()
class NEONGAME_API URichTextBox : public UTextLayoutWidget
{
	GENERATED_BODY()

public:
	// UHT can not support dynamic delegate macro use TMap type param, so TArray instead
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRichTextHyperlinkClicked, const TArray<FString>&, Metadata);
	
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDynamicTextAppendedEvent, const FString&, AppendString);
public:
	URichTextBox(const FObjectInitializer& ObjectInitializer);
	
	// UWidget interface
	virtual void SynchronizeProperties() override;
	// End of UWidget interface

	// UVisual interface
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	// End of UVisual interface

#if WITH_EDITOR
	// UWidget interface
	virtual const FText GetPaletteCategory() override;
	virtual void OnCreationFromPalette() override;
	// End UWidget interface
#endif

	/**  */
	UFUNCTION(BlueprintCallable, Category = "Widget")
	void SetText(const FText& InText);

	/** highlight the text in the Text*/
	UFUNCTION(BlueprintCallable, Category = "Widget")
	void SetHighlightText(const FText& InHighlightText);

	/** append markup text to the end of current text for display. the function is added for consideration of  the performance 
	when the text is frequently added, we dont need to reparse the whole text every time.
	only the appended markup text will be parsed, and add to the end of slate run for display. 
	the appended text will not add to the widget's Text PROPERTY
	return the line count of TextLayout after  appending*/
	UFUNCTION(BlueprintCallable, Category = "Widget")
	int32 AppendDynamicTextString(const FString& AppendString);

	/** clear all text currently display, including the dynamic append text  and static Text PROPERTY*/
	UFUNCTION(BlueprintCallable, Category = "Widget")
	void ClearAllDisplayText();

	/** remove lines of the text from front*/
	UFUNCTION(BlueprintCallable, Category = "Widget")
	void RemoveFrontTextLines(int32 RemovedLineCount);

	// hyperlink click handle function
	void HandleOnHyperlinkClicked(const TArray<FString>& Metadata);

protected:
	/** The text to display */
	UPROPERTY(EditAnywhere, Category=Content, meta=( MultiLine="true" ))
	FText Text;

	/** A bindable delegate to allow logic to drive the text of the widget */
	UPROPERTY()
	FGetText TextDelegate;

	/** The default font for the text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Appearance)
	FSlateFontInfo Font;

	/** The default color for the text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Appearance)
	FLinearColor Color;

	UPROPERTY(EditAnywhere, Instanced, Category=Decorators)
	TArray<TObjectPtr<UDynamicRichTextBlockDecorator>> Decorators;

	/** Called whenever the hyperlink is clicked in rich text widget */
	UPROPERTY(BlueprintAssignable, Category = "Widget Event", meta = (DisplayName = "OnHyperlinkClicked (Rich Text)"))
	FOnRichTextHyperlinkClicked OnHyperlinkClicked;

	/** Called when the dynamic text is appened to the widget*/
	UPROPERTY(BlueprintAssignable, Category = "Widget Event", meta = (DisplayName = "OnDynamicTextAppended (Rich Text)"))
	FOnDynamicTextAppendedEvent OnDynamicTextAppended;

	/** The text to high light display */
	UPROPERTY(EditAnywhere, Category = Content)
	FText HighLightText;
protected:
	FTextBlockStyle DefaultStyle;

	/** Native Slate Widget */
	TSharedPtr<SRichTextBlock> MyRichTextBlock;

	// UWidget interface
	virtual TSharedRef<SWidget> RebuildWidget() override;
	// End of UWidget interface

	TSharedRef< class FSlateTextLayout > CreateDefaultSlateTextLayout(SWidget* InOwner, const FTextBlockStyle& InDefaultTextStyle);
protected:
	PROPERTY_BINDING_IMPLEMENTATION(FText, Text);

private:
	TSharedPtr<class FDynamicRichTextLayoutMarshaller> DynamicRichTextMarshaller;
	TSharedPtr< class FSlateTextLayout > TargetTextLayout;
};
