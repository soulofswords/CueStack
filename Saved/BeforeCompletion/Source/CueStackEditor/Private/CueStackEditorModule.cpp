#include "CueStackEditorModule.h"

#include "Framework/Docking/TabManager.h"
#include "LevelEditor.h"
#include "SCueStackPanel.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "CueStack"

const FName FCueStackEditorModule::CueStackTabName(TEXT("CueStack"));

void FCueStackEditorModule::StartupModule()
{
	FGlobalTabmanager::Get()
		->RegisterNomadTabSpawner(CueStackTabName, FOnSpawnTab::CreateRaw(this, &FCueStackEditorModule::SpawnCueStackTab))
		.SetDisplayName(LOCTEXT("TabTitle", "Cue Stack"))
		.SetTooltipText(LOCTEXT("TabTooltip", "Play, record and inspect the cue stack"))
		.SetMenuType(ETabSpawnerMenuType::Hidden);

	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FCueStackEditorModule::RegisterMenus));
}

void FCueStackEditorModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);

	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(CueStackTabName);
}

void FCueStackEditorModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* ToolsMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
	FToolMenuSection& Section = ToolsMenu->FindOrAddSection("CueStack", LOCTEXT("CueStackSection", "Cue Stack"));

	Section.AddMenuEntry(
		"OpenCueStack",
		LOCTEXT("OpenCueStack", "Cue Stack"),
		LOCTEXT("OpenCueStackTooltip", "Open the cue stack"),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateRaw(this, &FCueStackEditorModule::OpenCueStackTab)));
}

TSharedRef<SDockTab> FCueStackEditorModule::SpawnCueStackTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SCueStackPanel)
		];
}

void FCueStackEditorModule::OpenCueStackTab()
{
	FGlobalTabmanager::Get()->TryInvokeTab(FTabId(CueStackTabName));
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FCueStackEditorModule, CueStackEditor)
