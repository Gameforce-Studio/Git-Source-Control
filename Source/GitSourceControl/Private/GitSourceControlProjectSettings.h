// Distributed under the MIT License (MIT) (See accompanying file LICENSE.txt
// or copy at http://opensource.org/licenses/MIT)

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"

#include "GitSourceControlProjectSettings.generated.h"

/**
 * Git settings shared by everyone on the project. Saved to Config/DefaultEditor.ini, which should be checked in.
 * Per-user settings (binary path, LFS user name, etc.) live in FGitSourceControlSettings instead.
 */
UCLASS(config = Editor, defaultconfig, meta = (DisplayName = "Git Source Control"))
class UGitSourceControlProjectSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/**
	 * Remote branches to check for newer versions of assets, in addition to the upstream of the current branch.
	 * Order matters: list the least stable branch first and the most stable branch last.
	 * Wildcards such as origin/release/* can be used by editing Config/DefaultEditor.ini.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Status Branches", meta = (GetOptions = "GetStatusBranchOptions"))
	TArray<FString> StatusBranches;

	/** When no status branches are set, use the default branch of the origin remote (usually origin/main). */
	UPROPERTY(config, EditAnywhere, Category = "Status Branches")
	bool bUseDefaultBranchWhenEmpty = true;

	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	/** Remote branches known to the local repository, plus the current entries so that they stay selectable. */
	UFUNCTION()
	TArray<FString> GetStatusBranchOptions() const;
};
