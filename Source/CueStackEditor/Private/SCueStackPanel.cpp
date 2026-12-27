#include "SCueStackPanel.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "CueList.h"
#include "CueFixture.h"
#include "EngineUtils.h"
#include "CueStackSubsystem.h"
#include "Editor.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CueStack"

void SCueStackPanel::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(8.f)
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SButton).Text(LOCTEXT("Live","Live"))
                    .OnClicked_Lambda([this]() { if (auto* Stack = GetCueStack()) Stack->SetLive(!Stack->IsLive()); return FReply::Handled(); })
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SButton).Text(LOCTEXT("Blackout","Blackout"))
                    .OnClicked_Lambda([this]() { if (auto* Stack = GetCueStack()) Stack->Blackout(); return FReply::Handled(); })
                ]

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SButton)
					.OnClicked(FOnClicked::CreateLambda([this]()
					{
						if (UCueStackSubsystem* CueStack = GetCueStack())
						{
							CueStack->Go();
						}
						return FReply::Handled();
					}))
					[
						SNew(STextBlock).Text(LOCTEXT("Go", "GO"))
					]
				]

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(4.f, 0.f)
				[
					SNew(SButton)
					.OnClicked(FOnClicked::CreateLambda([this]()
					{
						if (UCueStackSubsystem* CueStack = GetCueStack())
						{
							CueStack->Back();
						}
						return FReply::Handled();
					}))
					[
						SNew(STextBlock).Text(LOCTEXT("Back", "BACK"))
					]
				]

				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(4.f, 0.f)
				[
					SNew(SButton)
					.OnClicked(FOnClicked::CreateLambda([this]()
					{
						if (UCueStackSubsystem* CueStack = GetCueStack())
						{
							CueStack->Record();
						}
						return FReply::Handled();
					}))
					[
						SNew(STextBlock).Text(LOCTEXT("Record", "REC"))
					]
				]

				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				.HAlign(HAlign_Right)
				.VAlign(VAlign_Center)
				[
					SNew(SHorizontalBox)

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SNew(SCheckBox)
						.IsChecked_Lambda([this]()
						{
							const UCueStackSubsystem* CueStack = GetCueStack();
							return (CueStack && CueStack->IsSendingToRig()) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
						})
						.OnCheckStateChanged(FOnCheckStateChanged::CreateLambda([this](ECheckBoxState State)
						{
							if (UCueStackSubsystem* CueStack = GetCueStack())
							{
								CueStack->SetSendToRig(State == ECheckBoxState::Checked);
							}
						}))
					]

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(4.f, 0.f)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(LOCTEXT("SendToRig", "Send to rig"))
					]

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(12.f, 0.f, 0.f, 0.f)
					[
						SNew(SButton)
						.OnClicked(FOnClicked::CreateLambda([this]()
						{
							LoadFirstCueList();
							return FReply::Handled();
						}))
						[
							SNew(STextBlock).Text(LOCTEXT("Reload", "Load show"))
						]
					]
				]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 2.f, 0.f, 6.f)
			[
				SAssignNew(StatusText, STextBlock)
				.Text(LOCTEXT("NoShow", "No cue list loaded"))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SSeparator)
			]

			+ SVerticalBox::Slot()
			.FillHeight(1.f)
			.Padding(0.f, 4.f)
			[
				SNew(SScrollBox)

				+ SScrollBox::Slot()
				[
					SAssignNew(CueRows, SVerticalBox)
				]
			]
		]
	];
}

UCueStackSubsystem* SCueStackPanel::GetCueStack() const
{
	if (!GEditor)
	{
		return nullptr;
	}

	UWorld* World = GEditor->PlayWorld.Get();
	if (!World)
	{
		World = GEditor->GetEditorWorldContext().World();
	}

	return World ? World->GetSubsystem<UCueStackSubsystem>() : nullptr;
}

void SCueStackPanel::LoadFirstCueList()
{
	FAssetRegistryModule& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");

	FARFilter Filter;
	Filter.ClassPaths.Add(UCueList::StaticClass()->GetClassPathName());
	Filter.bRecursiveClasses = true;

	TArray<FAssetData> Assets;
	AssetRegistry.Get().GetAssets(Filter, Assets);

	UCueStackSubsystem* CueStack = GetCueStack();
	if (!CueStack || Assets.Num() == 0)
	{
		return;
	}

	if (UCueList* CueList = Cast<UCueList>(Assets[0].GetAsset()))
	{
		CueStack->SetCueList(CueList);
		CachedCueCount = INDEX_NONE;
	}
}

void SCueStackPanel::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	UCueStackSubsystem* CueStack = GetCueStack();
	if (!CueStack)
	{
		return;
	}

	if (StatusText.IsValid())
	{
		StatusText->SetText(FText::FromString(CueStack->GetStatusText()));
	}

	if (!CueStack->GetCueList())
	{
		LoadFirstCueList();
	}

	if (CachedStack.Get() != CueStack || CachedCueCount != CueStack->NumCues() || CachedCurrentIndex != CueStack->GetCurrentIndex())
	{
		CachedStack = CueStack;
		CachedCueCount = CueStack->NumCues();
		CachedCurrentIndex = CueStack->GetCurrentIndex();
		RebuildCueRows(*CueStack);
	}
}

void SCueStackPanel::RebuildCueRows(UCueStackSubsystem& CueStack)
{
	if (!CueRows.IsValid())
	{
		return;
	}

	CueRows->ClearChildren();

	for (int32 Index = 0; Index < CueStack.NumCues(); ++Index)
	{
		const FCue* Cue = CueStack.GetCue(Index);
		if (!Cue)
		{
			continue;
		}

		const bool bIsCurrent = Index == CueStack.GetCurrentIndex();
		const FLinearColor RowColor = bIsCurrent ? FLinearColor(1.f, 0.78f, 0.2f) : FLinearColor(0.65f, 0.65f, 0.65f);

		CueRows->AddSlot()
			.AutoHeight()
			[
				SNew(SButton)
				.ButtonStyle(&FAppStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
				.HAlign(HAlign_Fill)
				.OnClicked(FOnClicked::CreateLambda([this, Index]()
				{
					if (UCueStackSubsystem* Stack = GetCueStack())
					{
						Stack->GoTo(Index);
					}
					return FReply::Handled();
				}))
				[
					SNew(STextBlock)
					.ColorAndOpacity(RowColor)
					.Text(FText::FromString(FString::Printf(TEXT("%-6s  %-32s  %4.1fs"),
						*FString::SanitizeFloat(Cue->Number),
						*Cue->Label,
						Cue->FadeTime)))
				]
			];
	}
    CueRows->AddSlot().AutoHeight().Padding(4,14,4,6)
    [
        SNew(STextBlock).Text(LOCTEXT("Patch", "PATCH    /    Select a head to edit its channels in Details"))
    ];
    TArray<ACueFixture*> Heads;
    for (TActorIterator<ACueFixture> It(CueStack.GetWorld()); It; ++It) Heads.Add(*It);
    Heads.Sort([](const ACueFixture& A, const ACueFixture& B)
    {
        return A.Universe == B.Universe ? A.DimmerChannel < B.DimmerChannel : A.Universe < B.Universe;
    });
    for (ACueFixture* Head : Heads)
    {
        TWeakObjectPtr<ACueFixture> WeakHead(Head);
        CueRows->AddSlot().AutoHeight().Padding(1)
        [
            SNew(SButton)
            .IsEnabled(!CueStack.GetWorld()->IsGameWorld())
            .OnClicked_Lambda([WeakHead]()
            {
                if (GEditor && WeakHead.IsValid())
                {
                    GEditor->SelectNone(false,true);
                    GEditor->SelectActor(WeakHead.Get(),true,true);
                }
                return FReply::Handled();
            })
            [
                SNew(STextBlock).Text_Lambda([WeakHead]()
                {
                    const ACueFixture* F = WeakHead.Get();
                    if (!F) return FText::GetEmpty();
                    return FText::FromString(FString::Printf(TEXT("%s     U%d    Dim %d    RGB %d/%d/%d    P/T %d/%d"),
                        *F->GetActorLabel(), F->Universe, F->DimmerChannel,F->RedChannel,F->GreenChannel,F->BlueChannel,F->PanChannel,F->TiltChannel));
                })
            ]
        ];
    }
}

FReply SCueStackPanel::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	UCueStackSubsystem* CueStack = GetCueStack();
	if (!CueStack)
	{
		return FReply::Unhandled();
	}

	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::SpaceBar)
	{
		CueStack->Go();
		return FReply::Handled();
	}
	if (Key == EKeys::BackSpace)
	{
		CueStack->Back();
		return FReply::Handled();
	}
	if (Key == EKeys::R)
	{
		CueStack->Record();
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

#undef LOCTEXT_NAMESPACE
