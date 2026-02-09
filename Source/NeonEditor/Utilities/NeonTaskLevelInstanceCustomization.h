#pragma once
#include "IDetailCustomization.h"
#include "Input/Reply.h"

class FNeonTaskLevelInstanceCustomization : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();
	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;

private:
	FReply OnClickSearchButton(TWeakObjectPtr<class ANeonTaskLevelInstance> Target);
};
