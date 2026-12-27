#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

class SDockTab;
class FSpawnTabArgs;
class FJsonObject;

/**
 * Editor side of the playtest suite: the batch runner, and the read-only report parser.
 * The runner plays the open level as each persona and writes one JSON result per persona.
 */
class FCueStackEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static const FName CueStackTabName;

	/** Plays each persona in turn and writes the results under Saved/Playtests. */
	bool RunPlaytestBatch();

	/** Every persona's latest result, as JSON objects. Empty when nothing has run. */
	TArray<TSharedPtr<FJsonObject>> ReadPlaytestResults() const;

private:
	TSharedRef<SDockTab> SpawnCueStackTab(const FSpawnTabArgs& Args);
	void RegisterMenus();
	void OpenCueStackTab();
	void RunPlaytestsMenu();
};
