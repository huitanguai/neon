
#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"
#include "UObject/Object.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateTypes.h"
#include "Framework/Text/TextLayout.h"
#include "Framework/Text/ISlateRun.h"
#include "Framework/Text/ITextDecorator.h"
#include "Framework/Text/SlateHyperlinkRun.h"
#include "DynamicRichTextDecorator.generated.h"

/*
	FDynamicRichTextDecorator扩展了FDefaultRichTextDecorator，增加动态标签并动态生成text image hyperlink等的style；同时也支持预定义的style
	但由于FDefaultRichTextDecorator没有导出，插件FDynamicRichTextDecorator类无法继承扩展；
*/
class ISlateStyle;
class UDynamicRichTextBlockDecorator;
class URichTextBox;

class FDynamicRichTextDecorator : public ITextDecorator,
	public TSharedFromThis<FDynamicRichTextDecorator>		// Enables 'this->AsShared()'
{
public:
	FDynamicRichTextDecorator(UDynamicRichTextBlockDecorator* Decorator, const FSlateFontInfo& DefaultFont, const FLinearColor& DefaultColor);

	virtual ~FDynamicRichTextDecorator();

	virtual bool Supports(const FTextRunParseResults& RunParseResult, const FString& Text) const override;

	virtual TSharedRef<ISlateRun> Create(const TSharedRef<FTextLayout>& TextLayout, const FTextRunParseResults& RunParseResult, const FString& OriginalText, const TSharedRef<FString>& InOutModelText, const ISlateStyle* Style) override;

	virtual const FTextBlockStyle* GetLastCreatedTextBlockStyle() const { return &LastCreatedTextBlockStyle; }

protected:

	virtual TSharedRef<ISlateRun> CreateRun(const TSharedRef<FTextLayout>& TextLayout, const FRunInfo& InRunInfo, const TSharedRef< const FString >& InText, const FTextBlockStyle& Style, const FTextRange& InRange);

	void CreateTextBlockStyleFromRunInfo(const FRunInfo& InRunInfo, FTextBlockStyle& OutTextBlockStyle, const ISlateStyle* StyleSet=0) const;

	bool ConvertColorString(const FString& ColorString, FLinearColor& OutParsedColor) const;

	TSharedRef<ISlateRun> RichTextCreateImpl(const TSharedRef<FTextLayout>& TextLayout, const FTextRunParseResults& RunParseResult, const FString& OriginalText, const TSharedRef<FString>& InOutModelText, const ISlateStyle* Style);
	TSharedRef<ISlateRun> ImageCreateImpl(const TSharedRef<FTextLayout>& TextLayout, const FTextRunParseResults& RunParseResult, const FString& OriginalText, const TSharedRef<FString>& InOutModelText, const ISlateStyle* Style);
	TSharedRef<ISlateRun> HyperlinkCreateImpl(const TSharedRef<FTextLayout>& TextLayout, const FTextRunParseResults& RunParseResult, const FString& OriginalText, const TSharedRef<FString>& InOutModelText, const ISlateStyle* Style);


	void OnHyperlinkDecoratorClicked(const FSlateHyperlinkRun::FMetadata& Metadata);
protected:

	FSlateFontInfo DefaultFont;
	FLinearColor DefaultColor;

private:
	TWeakObjectPtr<UDynamicRichTextBlockDecorator> Decorator;

	typedef TSharedRef<ISlateRun>(FDynamicRichTextDecorator::*DecoratorCreateImplFunc)(
		const TSharedRef<FTextLayout>& TextLayout, const FTextRunParseResults& RunParseResult,
		const FString& OriginalText, const TSharedRef<FString>& InOutModelText, const ISlateStyle* Style);
	TMap<FString, DecoratorCreateImplFunc> DecoratorsImplFuncMap;

	TArray< TSharedRef<FSlateBrush> > AllSlateBrushes;
	FTextBlockStyle LastCreatedTextBlockStyle;
};

UCLASS(editinlinenew)
class NEONGAME_API UDynamicRichTextBlockDecorator : public UObject
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Animation)
		bool bReveal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Animation)
		int32 RevealedIndex;
public:
	UDynamicRichTextBlockDecorator(const FObjectInitializer& ObjectInitializer);

	virtual TSharedRef<ITextDecorator> CreateDecorator(const FSlateFontInfo& DefaultFont, const FLinearColor& DefaultColor, URichTextBox* InParentRichTexBox);

	void NotifyHyperlinkClicked(const FSlateHyperlinkRun::FMetadata& Metadata);
private:
	URichTextBox* ParentRichTextBox;
};