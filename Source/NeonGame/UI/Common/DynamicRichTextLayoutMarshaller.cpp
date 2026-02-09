#include "DynamicRichTextLayoutMarshaller.h"

#include "Framework/Text/SlateTextLayout.h"
#include "Framework/Text/SlateTextUnderlineLineHighlighter.h"

#include "DynamicRichTextDecorator.h"



TSharedRef< FDynamicRichTextLayoutMarshaller > FDynamicRichTextLayoutMarshaller::Create(TArray< TSharedRef< ITextDecorator > > InDecorators, const ISlateStyle* const InDecoratorStyleSet)
{
	return MakeShareable(new FDynamicRichTextLayoutMarshaller(MoveTemp(InDecorators), InDecoratorStyleSet));
}

TSharedRef< FDynamicRichTextLayoutMarshaller > FDynamicRichTextLayoutMarshaller::Create(TSharedPtr< IRichTextMarkupParser > InParser, TSharedPtr< IRichTextMarkupWriter > InWriter, TArray< TSharedRef< ITextDecorator > > InDecorators, const ISlateStyle* const InDecoratorStyleSet)
{
	return MakeShareable(new FDynamicRichTextLayoutMarshaller(MoveTemp(InParser), MoveTemp(InWriter), MoveTemp(InDecorators), InDecoratorStyleSet));
}



FDynamicRichTextLayoutMarshaller::~FDynamicRichTextLayoutMarshaller()
{
}


FDynamicRichTextLayoutMarshaller::FDynamicRichTextLayoutMarshaller(TArray< TSharedRef< ITextDecorator > > InDecorators, const ISlateStyle* const InDecoratorStyleSet)
	: FRichTextLayoutMarshaller(InDecorators, InDecoratorStyleSet)
{
}

FDynamicRichTextLayoutMarshaller::FDynamicRichTextLayoutMarshaller(TSharedPtr< IRichTextMarkupParser > InParser, TSharedPtr< IRichTextMarkupWriter > InWriter, TArray< TSharedRef< ITextDecorator > > InDecorators, const ISlateStyle* const InDecoratorStyleSet)
	: FRichTextLayoutMarshaller(InParser, InWriter, InDecorators, InDecoratorStyleSet)
{
}

void FDynamicRichTextLayoutMarshaller::AppendRunsForText(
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
)
{
	FRichTextLayoutMarshaller::AppendRunsForText(LineIndex, TextRun, ProcessedString, DefaultTextStyle, InOutModelText, 
		TargetTextLayout, Runs, LineHighlights, CachedUnderlineHighlighters, CachedStrikeLineHighlighters);

	TSharedPtr< ITextDecorator > Decorator = TryGetDecorator(ProcessedString, TextRun);
	if (Decorator.IsValid())
	{		
		const FTextBlockStyle* textBlockStyle = (StaticCastSharedPtr<FDynamicRichTextDecorator>(Decorator))->GetLastCreatedTextBlockStyle();

		if (textBlockStyle && !textBlockStyle->UnderlineBrush.GetResourceName().IsNone())
		{
			TSharedPtr< ISlateRun > Run = StaticCastSharedRef<ISlateRun>(Runs.Last());

			TSharedPtr<FSlateTextUnderlineLineHighlighter> UnderlineLineHighlighter = FSlateTextUnderlineLineHighlighter::Create(
				textBlockStyle->UnderlineBrush, textBlockStyle->Font, textBlockStyle->ColorAndOpacity, textBlockStyle->ShadowOffset, textBlockStyle->ShadowColorAndOpacity);

			LineHighlights.Add(FTextLineHighlight(LineIndex, Run->GetTextRange(), FSlateTextUnderlineLineHighlighter::DefaultZIndex, UnderlineLineHighlighter.ToSharedRef()));
		}
	}
}