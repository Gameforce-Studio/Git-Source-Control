# Unreal Engine Git Plugin

This is a refactor of the [Git LFS 2 plugin by SRombauts](https://github.com/SRombauts/UE4GitPlugin), with lessons learned from production
that include performance optimizations, new features and workflow improvements.

## Features

* Multi-threaded locking/unlocking, greatly improving performance when locking/unlocking many files
* Remote lock status only checked when needed
* Added local lock cache for speeding up local operations
* Improved performance of repository file traversal
* Improved initialization logic
* Generally improved wording and UX throughout
* Greatly improved pull within editor
  * Only refreshes changed files, which prevents crashes in large projects
  * Uses rebase workflow to properly manage local work
* Added support for Status Branches, which check outdated files vs. remote across multiple branches
* Periodic background remote refresh to keep remote file statuses up to date
* Automatic handling of pushing from an outdated local copy
* Optimized status updates for successful operations
* Manage both lockable (assets, maps) and non-lockable files (configs, project file) in editor
* Improved status display in editor
* Integration with [PBSync](https://github.com/ProjectBorealis/PBSync) binaries syncing
* General improvements to performance and memory usage

## Installation

Either install this into your project's `Plugins/` folder, or if you would like to install to the engine,
rename `Engine/Plugins/Developer/GitSourceControl.uplugin` to `Engine/Plugins/Developer/GitSourceControl.uplugin.disabled` 
and then install this plugin to the `Engine/Plugins` folder.

Please note that we do not provide precompiled binaries at this time, so you will need to use Visual Studio to compile the plugin.

### Note about .gitattributes and .gitignore

This plugin requires explicit file attributes for `*.umap` and `*.uasset`, rather than other approaches of using wildcards for the content folder (`Content/**`).

See [our own `.gitattributes`](https://github.com/ProjectBorealis/PBCore/blob/main/.gitattributes) for an example.

You may also want to check out [our robust `.gitignore`](https://github.com/ProjectBorealis/PBCore/blob/main/.gitignore) too.

### Note about authentication

We would highly recommend using HTTPS authentication for your Git repo.

This allows a single credential path to be used, with the robust and fast HTTPS support in LFS.

With [Git Credential Manager](https://github.com/GitCredentialManager/git-credential-manager), authenticating with HTTPS is also much easier, with a GUI available to authenticate with any Git provider.

### Note about Unreal configuration

#### Required

* The plugin makes the assumption that files are always explicitly added. We made this decision because it is beneficial for performance and our workflows. In `Config/DefaultEditorPerProjectUserSettings.ini`

```ini
[/Script/UnrealEd.EditorLoadingSavingSettings]
bSCCAutoAddNewFiles=False
```

#### Recommended

* As a general revision control usability improvement, you can enable new checkout features in `Config/DefaultEditorPerProjectUserSettings.ini`. To enable auto-checkout on modification, which is great for OFPA and other workflows (but requires user attention to excessive locking of content):

```ini
[/Script/UnrealEd.EditorLoadingSavingSettings]
bAutomaticallyCheckoutOnAssetModification=True
bPromptForCheckoutOnAssetModification=False
```

* OR, to enable auto-prompt on modification, which is a bit more upfront/intrusive in user flows, but more conservative with locking, flip the settings:

```ini
[/Script/UnrealEd.EditorLoadingSavingSettings]
bAutomaticallyCheckoutOnAssetModification=False
bPromptForCheckoutOnAssetModification=True
```

---

* As another general usability improvement, you can set the editor to load any checked out packages for faster loading. In `Config/DefaultEditorPerProjectUserSettings.ini`: 

```ini
[/Script/UnrealEd.EditorPerProjectUserSettings]
bAutoloadCheckedOutPackages=True
```

---

* In `Config/DefaultEngine.ini` you can set this option to `1` to disable a feature that is unnecessary for Git (for performance):

```ini
[SystemSettingsEditor]
r.Editor.SkipSourceControlCheckForEditablePackages=1
```

## Status Branches - Setup

Epic Games added Status Branches in 4.20, and this plugin has implemented support for them. See [Workflow on Fortnite](https://youtu.be/p4RcDpGQ_tI?t=1443) for more information.

No setup is needed to check against the default branch of the `origin` remote (usually `origin/main`). To use other branches, set them in **Project Settings > Plugins > Git Source Control**. Changes apply right away.

The settings are saved to `Config/DefaultEditor.ini`. Check that file in to share them with your team, who will get them the next time they start the editor:

```ini
[/Script/GitSourceControl.GitSourceControlProjectSettings]
+StatusBranches=origin/develop
+StatusBranches=origin/promoted
```

* **Order matters.** List the least stable branch first and the most stable branch last. In this example, `origin/promoted` is the highest tested branch. Changes in it do not need testing, and get merged down to `origin/develop` automatically (this requires an appropriately configured CI pipeline). Changes from less stable branches are manually promoted to more stable branches after a merge review.
* **Branches must exist.** The plugin warns about names that are not in your clone, and ignores them until they are fetched.
* **Wildcards** such as `origin/release/*` can be used by editing the `.ini` file.
* **To turn the feature off,** leave the list empty and uncheck **Use Default Branch When Empty**.

Projects that call `RegisterStateBranches` from a custom `UUnrealEdEngine` keep working, but the project settings take priority when they list any branches. You can move the branch names to the project settings and remove the custom class.

## Status Branches - Conceptual Overview  

This feature helps ensure you're not locking and modifying files that are out-of-date.

If a user is on **any** branch, regardless if it's tracking a branch included in the 'status branch' list, they will be **unable to checkout** files that have **more recent changes on the remote server** than they have on the local branch, **provided** those changes are in a branch in the **'status branch' list.**
* **If** the **remote branch with the changes** is **not** in the status branch list, the user will **not be notified of remote changes.**
* **If** the user makes changes to a **local branch** and **switches** to **another local branch**, the user will **not** be notified of their **own changes** to the other branch, **regardless** if it's in the 'status branch' list or not **(this feature only checks remote branches!)**
* **If** the user is tracking a remote branch that is in the status branch list, they will be **unable to lock stale files** (files that are changed up-stream).

![Status Branch Overview](https://i.imgur.com/bY3igQI.png)

#### Note: 

It's important to only release file locks after changes have been pushed to the server. The system has no way to determine that there are local changes to a file, so if you modify a locked file it's imperative that you push the changes to a remote branch included in the 'status branch' list so other users can see those changes and avoid modifying a stale file. Otherwise, you'll want to keep the file locked!

Additionally, if you're switching back and forth between two or more branches locally you'll need to keep track of what branch you've made changes to locked files, as the system will not prevent you from modifying the same locked file on multiple different branches!

#### Real-world example of the 'status branch' feature:

* The user has checked out the `develop` branch, but there is an up-stream change on `origin/develop` for `FirstPersonProjectileMaterial`, indicated with the **yellow** exclamation mark.
* There are also newer upstream changes on the `promoted` branch, indicated with the **red** exclamation mark. (NOTE: The plugin does not currently report the branch name the changes are on.)

![Status Branch Feature in Action](https://iili.io/1HqPhg.webp)

## General In-Editor Usage

### Connecting to revision control:

Generally speaking, the field next to `Uses Git LFS 2 File Locking workflow` should match your Git server's `User Name`, like so:
(If you find that the checkmark turns blue shortly after checking out a file, then the LFS name is incorrect, update it to the name it says checked out the file)

![Connecting to Revision Control](https://iili.io/1HzKep.webp)
  
### Checking out (locking) one or more assets:

You can lock individual files or you can hold `shift` to select and lock multiple at once, which can be quite a bit faster than locking them individually.

![Checking out Multiple Assets](https://iili.io/1HYog9.webp)
  
### Unlocking one or more un-changed assets:

You can unlock individual files or you can hold `shift` to select and unlock multiple at once, which can be quite a bit faster than unlocking them individually.

![Checking out Multiple Assets](https://iili.io/1HYzJe.webp)
  
### Locking every asset within a folder:

You can lock every file in a folder by right clicking on the folder and clicking `Check Out`.

![Lock every asset in a folder](https://iili.io/1HYCfS.webp)
  
### Viewing locks:

View the owner of a file lock simply by hovering over the asset icon. Your locked files have a **red** check-mark, other user's locks will show up with a **blue** checkmark.

![Viewing file locks](https://iili.io/1HYn07.webp)
  
### Pulling latest from within the editor:

You can pull the latest changes from your currently checked-out branch within the editor. This doesn't always work smoothly, but effort has been made to improve this process. It is still recommended to always save changes before doing this, however.

![Pulling latest](https://iili.io/1HhumN.webp)
  
### Submitting changes up-stream:

`Submit to revision control` will create a local commit, push it, and release your file lock. 
(While you cannot check out branches within the plugin, it is fully branch-aware! In this scenario, the user has checked out the `develop` branch, so their change is pushed to `origin/develop`.)
   
![Submitting to revision control](https://iili.io/1HhI7R.webp)
  
## Additional Resources

You can learn more about how we set up our Git repository at [the PBCore wiki](https://github.com/ProjectBorealis/PBCore/wiki).
