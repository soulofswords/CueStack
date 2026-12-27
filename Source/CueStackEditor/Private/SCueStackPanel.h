#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UCueStackSubsystem;
class STextBlock;
class SVerticalBox;

class SCueStackPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCueStackPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UCueStackSubsystem* GetCueStack() const;

	void LoadFirstCueList();
	void RebuildCueRows(UCueStackSubsystem& CueStack);

	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<SVerticalBox> CueRows;

	TWeakObjectPtr<UCueStackSubsystem> CachedStack;
	int32 CachedCueCount = INDEX_NONE;
	int32 CachedCurrentIndex = INDEX_NONE;
};
