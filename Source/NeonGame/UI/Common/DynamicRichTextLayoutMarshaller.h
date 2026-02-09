#pragma once



#include "Framework/Text/RichTextLayoutMarshaller.h"



/**
* rich text layout marshaller for dynamic rich text box
*/
class NEONGAME_API  FDynamicRichTextLayoutMarshaller : public FRichTextLayoutMarshaller
{
public:
	static TSharedRef< FDynamicRichTextLayoutMarshaller > Create(TArray< TSharedRef< ITextDecorator > > InDecorators, const ISlateStyle* const InDecoratorStyleSet);
	static TSharedRef< FDynamicRichTextLayoutMarshaller > Create(TSharedPtr< IRichTextMarkupParser > InParser, TSharedPtr< IRichTextMarkupWriter > InWriter, TArray< TSharedRef< ITextDecorator > > InDecorators, const ISlateStyle* const InDecoratorStyleSet);

	virtual ~FDynamicRichTextLayoutMarshaller();

protected:

	FDynamicRichTextLayoutMarshaller(TArray< TSharedRef< ITextDecorator > > InDecorators, const ISlateStyle* const InDecoratorStyleSet);
	FDynamicRichTextLayoutMarshaller(TSharedPtr< IRichTextMarkupParser > InParser, TSharedPtr< IRichTextMarkupWriter > InWriter, TArray< TSharedRef< ITextDecorator > > InDecorators, const ISlateStyle* const InDecoratorStyleSet);

	virtual void AppendRunsForText(
		const int32 LineIndex,
		const FTextRunParseResults& TextRun,
		const FString& ProcessedString,
		const FTextBlockStyle& DefaultTextStyle,
		const TSharedRef<FString>& InOutModelText,
		FTextLayout& TargetTextLayout,
		TArray<TSharedRef<IRun>>& Runs,
		TArray<FTextLineHighlight>& LineHighlights,
		TMap<const FTextBlockStyle*, TSharedPtr<FSlateTextUnderlineLineHighlighter>>& CachedUnderlineHighlighters,
		TMap<const FTextBlockStyle*, TSharedPtr<FSlateTextStrikeLineHighlighter>>& CachedStrikeLineHighlighters
	) override;
};