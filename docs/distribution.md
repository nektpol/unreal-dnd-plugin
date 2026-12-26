# Distribution and installation

The Windows package contains the Dnd5e runtime, local JSON readers and editor tools. The verified build target is Unreal Engine 5.8 on Win64. Use the same engine build for a precompiled package.

## Install into a clean project

1. Close the project's editor. Copy the packaged plugin folder containing `Dnd5e.uplugin` to `<Project>/Plugins/Dnd5e`.
2. Open the project, enable **Dnd5e** in **Edit → Plugins** if needed, and restart when prompted.
3. For C++ consumers, add `Dnd5e` to the consuming module's dependencies. Add `Dnd5eJson` when calling the JSON loaders and builders. Use public dependencies when your public headers expose types from those modules.
4. For Blueprint consumers, construct and retain a spell catalog object, load a caller-selected dataset, use **Query Spell IDs** to obtain a stored ID, and pass that ID to **Try Get Spell**. A new catalog starts empty. [Spell catalog API](spell-catalog.md) · [Local spell loader](json-spell-file-loader.md)
5. To browse records in the editor, configure your own local files in the dataset settings before using the browser's load action. [Editor dataset settings](editor-dataset-loading.md)

## Build a package

Run Unreal Automation Tool from an export or clean checkout of the plugin. In PowerShell, set the three paths to your engine installation, plugin descriptor and a dedicated output directory.

```powershell
$uat = '<UE_5.8>/Engine/Build/BatchFiles/RunUAT.bat'
$plugin = '<checkout>/Dnd5e.uplugin'
$package = '<output>/Dnd5e'
& $uat BuildPlugin "-Plugin=$plugin" "-Package=$package" -TargetPlatforms=Win64 -Rocket
```

Check the output for the installed descriptor, editor binaries, runtime build products, license and public documentation. Use a fresh project to verify the package before distributing it. The clean-install smoke uses an original synthetic spell written under the consumer project's `Saved` directory, then checks successful and missing exact-ID lookups through the C++ catalog and a compiled Blueprint graph.

From a source checkout, run the downstream verification harness with a dedicated scratch directory.

```powershell
./Tests/Distribution/Verify-InstalledPackage.ps1 -EngineRoot '<UE_5.8>' -Package $package -OutputRoot '<scratch>'
```

Add `-FullSuite` to run the standard editor automation suite from that clean install. The harness writes its package manifest, consumer build log and Unreal automation report under the scratch directory.

The plugin's license accompanies the plugin code. Dataset content and artwork remain with their providers and carry their own terms. Keep local datasets, artwork, external audit reports and project-specific settings out of the release package. Supply any redistributable content separately with its applicable notices and attribution.
