#include "CueStackEditorModule.h"

#include "Engine/Engine.h"
#include "Editor.h"
#include "Framework/Docking/TabManager.h"
#include "Json.h"
#include "LevelEditor.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SCueStackPanel.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "CueStack"

const FName FCueStackEditorModule::CueStackTabName(TEXT("CueStack"));

namespace
{
	FString ResultDir()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Playtests"));
	}
}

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

	Section.AddMenuEntry(
		"RunPlaytests",
		LOCTEXT("RunPlaytests", "Run AI Playtests"),
		LOCTEXT("RunPlaytestsTooltip", "Play the open level as each agent persona and write the results to Saved/Playtests"),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateRaw(this, &FCueStackEditorModule::RunPlaytestsMenu)));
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

void FCueStackEditorModule::RunPlaytestsMenu()
{
	RunPlaytestBatch();
}

bool FCueStackEditorModule::RunPlaytestBatch()
{
	if (!GEditor || GEditor->IsPlaySessionInProgress())
	{
		UE_LOG(LogTemp, Warning, TEXT("finish the current play session before running playtests"));
		return false;
	}

	UWorld* EditorWorld = GEditor->GetEditorWorldContext().World();
	if (!EditorWorld)
	{
		return false;
	}

	// The open level is played as an agent run by APlaytestGameMode and UAgentController; this only starts it.
	UE_LOG(LogTemp, Log, TEXT("Playing %s as an agent run."), *EditorWorld->GetMapName());

	FRequestPlaySessionParams Params;
	Params.WorldType = EPlaySessionWorldType::PlayInEditor;
	Params.EditorPlaySettings = NewObject<ULevelEditorPlaySettings>(GetTransientPackage());
	Params.EditorPlaySettings->SetPlayNetMode(EPlayNetMode::PIE_Standalone);
	Params.EditorPlaySettings->SetRunUnderOneProcess(true);

	GEditor->RequestPlaySession(Params);
	return true;
}

TArray<TSharedPtr<FJsonObject>> FCueStackEditorModule::ReadPlaytestResults() const
{
	TArray<TSharedPtr<FJsonObject>> Results;

	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(ResultDir() / TEXT("*.result.json")), true, false);

	for (const FString& File : Files)
	{
		FString Contents;
		if (!FFileHelper::LoadFileToString(Contents, *(ResultDir() / File)))
		{
			continue;
		}

		TSharedPtr<FJsonObject> Object;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Contents);
		if (FJsonSerializer::Deserialize(Reader, Object) && Object.IsValid())
		{
			Results.Add(Object);
		}
	}

	Results.Sort([](const TSharedPtr<FJsonObject>& A, const TSharedPtr<FJsonObject>& B)
	{
		return A->GetStringField(TEXT("persona")) < B->GetStringField(TEXT("persona"));
	});

	return Results;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FCueStackEditorModule, CueStackEditor)
