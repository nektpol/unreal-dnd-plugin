# Editor dataset loading

Dnd5eEditor provides local dataset settings, load actions, editor-session catalogs, and Message Log results for spells and items. Separate searchable browsers use the spell and item editor catalogs. The editor actions call the existing [spell file loader](json-spell-file-loader.md) and [item file loader](item-model.md#load-offline-files).

For [Traps and Hazards](traps-hazards.md#editor-browser), use **Tools → Dnd5e → Creatures and Encounters → Traps and Hazards → Dataset Settings**. Select the directory containing `trapshazards.json`. Enable supplementary loading for `fluff-trapshazards.json` and set the artwork root to the image directory containing both `traps/` and `hazards/`.

For [Tables and Table Groups](tables.md#editor-browser), choose **Tools → Dnd5e → Tables and Crafting → Tables → Dataset Settings**. Select the directory containing `tables.json`. Enable **Include Generated** for `generated/gendata-tables.json` and set **Artwork Root** to the local `img` directory. Choose **Load tables**.

For [Loot and Treasure](loot.md), open **Tools → Dnd5e → Tables and Crafting → Loot and Treasure → Open Browser**. Choose **Dataset settings**, select the directory containing `loot.json`, set a namespace and click **Load loot**. A failed reload keeps the previous catalog.

For [Random Encounter Tables](encounters.md), open **Tools → Dnd5e → Creatures and Encounters → Random Encounters → Open Browser**. Select **Dataset settings**, choose the directory containing `encounters.json`, set a stable namespace, then choose **Load encounters**. Load the Bestiary separately to enable creature navigation in **References**. Reloading either catalog refreshes the links.

For [Names and Life History](life.md), open **Tools → Dnd5e → Rules and Publications → Names and Life History → Open Browser**. Set **Dataset root** to the directory containing both `names.json` and `life.json`. Choose a stable namespace, then **Load names and life history**. Loading Classes, Origins or Bestiary refreshes matching links on **References**.

For [Books and Adventures](volumes.md), set the dataset root to the directory containing both indexes and the artwork root to the local image directory. Open **Tools → Dnd5e → Rules and Publications → Books and Adventures → Open Browser** and choose **Load books and adventures**. The browser uses local image files and keeps the previous catalog when a reload fails.

For [Homecrafts](homecrafts.md#editor-browser), choose **Tools → Dnd5e → Tables and Crafting → Homecrafts → Dataset Settings**. Set the directory containing `homecrafts.json`, enable **Include Supplementary** for `fluff-homecrafts.json` and choose the local `img` root. Click **Load homecrafts**.

For [Recipes](recipes.md#editor-browser), use **Tools → Dnd5e → Tables and Crafting → Recipes → Dataset Settings**. Select the directory containing `recipes.json`. Enable **Include Supplementary** to load `fluff-recipes.json` alongside it. Select the local `img` directory as **Artwork Root**, then choose **Load recipes**.

For [Variant Rules](variant-rules.md#editor-browser), use **Tools → Dnd5e → Rules and Publications → Variant and Shared Rules → Dataset Settings**. Select the directory containing `variantrules.json` and the local `img` directory. **Load Hazards** optionally reads `trapshazards.json` from the same data directory for reprint previews. Return to the browser and choose **Load variant rules**.

For [Cults and Boons](cults-boons.md#editor-browser), open **Tools → Dnd5e → Creatures and Encounters → Cults and Boons → Dataset Settings**. Select the directory containing `cultsboons.json`, set a dataset namespace and click **Load cults and boons**. The browser reads both arrays from one file. It requires no artwork directory.

For [Deities](deities.md#editor-browser), use **Tools → Dnd5e → Rules and Publications → Deities → Dataset Settings**. Select the directory containing `deities.json` and the local artwork root. **Load Rewards** also reads `rewards.json` from the same directory for piety previews. **Load deities** updates the selected catalogs together.

For [Decks and cards](decks.md#editor-browser), use **Tools → Dnd5e → Tables and Crafting → Decks and Cards → Dataset Settings**. Choose the directory containing `decks.json`, a namespace and the optional local `img` directory. **Load decks and cards** publishes both record types together. The same JSON file supplies the image references and reading spreads.

For [Vehicles and upgrades](vehicles.md#editor-browser), use **Tools → Dnd5e → Equipment and Vehicles → Vehicles → Dataset Settings**. Select the directory containing `vehicles.json`. Enable supplementary loading for `fluff-vehicles.json`. Set the artwork root to the image directory containing `vehicles/`, then choose **Load vehicles and upgrades**.

For standalone objects and siege weapons, use **Tools → Dnd5e → Equipment and Vehicles → Objects → Open Browser**. The [Objects settings](objects.md#editor-browser) select a directory, supplementary data and the local artwork root.

## Open the library hub

Choose **Tools → Dnd5e → Library Hub** to find and open any browser. The hub groups the browsers by topic and offers a search field and a shortcut to each dataset's settings. The same groups are available directly under **Tools → Dnd5e**. Open a dataset submenu for its **Open Browser**, **Load Dataset**, and **Dataset Settings** commands.

Choose **Load All** in the hub or **Tools → Dnd5e → Load All Catalogs** to load all 22 catalogs using their saved selections. The progress dialog supports cancellation between catalogs. A failed catalog keeps its previous selection and records while the loader continues to subsequent catalogs. The hub reports loaded, failed and skipped catalogs. **Message Log** opens the single batch page with the individual load counts and diagnostics.

## Configure the whole library

1. Open **Tools → Dnd5e → Library Settings** or **Editor Preferences → General → Dnd5e Library**.
2. Select the local 5e.tools `data` folder, a common dataset namespace, and the optional artwork pack's `img` folder. **Include Supplementary** selects available lore and supplemental data.
3. Choose **Tools → Dnd5e → Apply Library Settings to All Browsers**. This checks the expected local inputs and saves the selections for all 22 browsers, including Classes, Species and Backgrounds, and Books and Adventures. Choose **Load All** in the hub to refresh the catalogs together.
4. Use a domain's **Dataset settings** to override its selection or configure a smaller export. Applying the full library again replaces its standard file selection and paths.

Spell files come from the spell index. With supplements enabled, the spell lore index supplies **Spell Fluff Files**, which the spell reader attaches by identity. The spell's supplementary data is available in **Typed details**. Class and Bestiary roots point to their indexed subdirectories. Species, backgrounds, character options, books, adventures, and the other domains use the common data directory and their existing local file conventions.

## Select files

Open **Tools → Dnd5e → Characters → Spells → Dataset Settings**, or **Editor Preferences → General → Dnd5e Dataset**.

| Setting | Editor storage | Meaning |
| --- | --- | --- |
| Dataset Root | `FDirectoryPath`, initially empty | Browse to the external directory containing the selected files |
| Dataset Namespace | `FString`, initially empty | Explicit logical collection identity |
| Spell Files | `TArray<FFilePath>`, initially empty | Add one entry per selected spell JSON file and use its picker |
| Spell Fluff Files | `TArray<FFilePath>`, initially empty | Optional supplementary spell JSON selected under the same root |
| Has Availability Lookup | `bool = false` initially | Enable the optional companion lookup |
| Availability File | `FFilePath`, initially empty | Choose the lookup under the same dataset root |

Previously saved local values are restored when settings load, so configured values can differ from these initial defaults. Choosing a root does not select any spell files: the array needs explicit entries. Files are filesystem JSON, not Content Browser assets. There is no automatic directory scan, source/edition preference, download, or source-content copy into the plugin.

File pickers can return absolute paths. The editor converts a fresh copy into the loader's portable relative filenames, preserving order and namespace. Already-relative inputs are retained after filesystem-separator normalization. The saved picker values remain unchanged. Files outside the root, on an incompatible drive, or otherwise invalid remain rejectable by the loader; the editor does not silently select another root or drop them. An inactive availability filename does not participate in loading.

Settings changes update the remembered selection. They do not replace the loaded catalog. A changed root may make earlier file choices invalid; choose compatible files and explicitly load again.

## Local persistence

The settings class uses Config=EditorPerProjectUserSettings. Ordinary settings persistence and the explicit load command's SaveConfig write the host's generated per-project user configuration, normally Saved/Config/<editor-platform>/EditorPerProjectUserSettings.ini. No shared default config filename is supplied by this workflow.

Remembered paths belong to that local configuration, outside the plugin repository. No personal paths are supplied as source defaults. Catalog records, original JSON, and diagnostics are not settings properties and are not saved there. Explicit manual settings export/shared-default actions are outside this workflow.

## Load and read the result

Choose **Tools → Dnd5e → Characters → Spells → Load Dataset**. The action saves the current selection, converts it to a load request, and synchronously invokes the existing loader. The **Dnd5e Dataset** Message Log opens with the attempt summary and all returned diagnostics.

- Success reports the installed spell count. Warnings and Info diagnostics can accompany a successful load.
- Failure reports that the active editor catalog still contains its previous records. A first failed load leaves it empty.
- Diagnostic rows retain severity, controlled code, message, relative file label, and JSON Pointer where available.

The result listing suppresses mirroring its presentation to the general Output Log. It does not print whole spell records or source documents. Runtime calls still return diagnostics quietly; the editor displays them because the user explicitly chose the load command.

For example, loading 319 records with 823 diagnostics means one successful collection and 823 messages across those records. A record can produce multiple messages. PreservedUnsupportedContent means a construct lacks a typed mapping and its source fragment is retained. UnresolvedReference means reference/relationship storage is retained while target normalization/resolution is incomplete. Neither warning means the whole record was converted to plain text. Typed dice/damage annotations and the supported spell/Content values remain structured.

## Session ownership

An editor subsystem owns one transient UDnd5eSpellCatalogObject. It creates the object on the first explicit load and keeps the same object for subsequent attempts. The loader's candidate/atomic replacement preserves prior records on failure. The complete last result is retained separately from the currently installed record count.

Restarting Unreal restores the file selection, not the loaded records. The editor session begins unloaded until the user chooses Load. Shutdown releases the transient catalog and last-result state. Changing settings performs no dataset reads.

This editor catalog is independent of Actor/GameInstance-owned Blueprint catalogs. It does not automatically populate a playable project or package external content. Runtime consumers still choose their own catalog ownership and loading configuration.

## Browse loaded spells

Open **Tools → Dnd5e → Characters → Spells → Open Browser**. The dockable tab reads the existing editor catalog; opening it does not select files or load a dataset. Before an explicit load, it shows an empty list and a loading instruction. The summary reports visible rows out of total loaded records.

The selected spell's stat card shows its source and page, school and level, casting options, range, components, duration, and rules text. Higher-level entries follow the main rules. Concentration is shown on the applicable duration option. The reference report remains below the card, and **Typed details** expands the read-only inspector. Search and successful reload clear the card with the selection.

The left search box matches case-insensitive substrings of display names, ignoring leading/trailing search whitespace. Empty search shows all records in catalog order. Source labels and other fields are not included in this search. Runtime catalog exact-name queries retain their existing contract.

Each row shows display name, level, and primary publication/source ID. Level 0 represents a cantrip. Missing provenance displays Source unspecified; no source or edition is inferred. Records with matching names remain distinct rows selected by their exact record IDs.

Select a row to inspect its expandable Spell value on the right, including Header, tags, shared values, and structured Content payloads. This is a read-only reflected inspector, not a formatted spell sheet. Its property search is separate from the name search. It presents retained fallback fields as stored; inspecting a record adds no rule interpretation and does not execute expressions or navigate references/media.

A successful dataset load refreshes the list and clears selection/details while retaining the search text. A failed load sends no catalog-change notification, preserving the prior catalog and current view. Changing the name search also clears selection/details. Closing and reopening the tab shows the current catalog with a fresh search and selection; restarting Unreal still begins with an unloaded catalog even if its tab layout is restored.

The details view displays an independent copy inside a transient editor-only UObject. The browser retains that object through a strong UObject pointer, disables property editing, and releases it when the selection clears or the view closes. This does not create a Content Browser asset, save converted records, or modify the catalog. Repeated Tools invocations focus the existing tab.

## Implementation boundary

The settings and subsystem headers are private editor implementation in [Settings](../Source/Dnd5eEditor/Private/Settings/Dnd5eEditorDatasetSettings.h) and [Subsystems](../Source/Dnd5eEditor/Private/Subsystems/Dnd5eEditorDatasetSubsystem.h). Module menu/result code is in [Dnd5eEditor.cpp](../Source/Dnd5eEditor/Private/Dnd5eEditor.cpp). These classes are not a new public runtime API.

Dnd5eEditor directly declares DeveloperSettings, EditorSubsystem, Settings, ToolMenus, MessageLog, Slate, SlateCore, PropertyEditor, and InputCore in addition to its existing dependencies. The runtime modules acquire none of them. UDeveloperSettings supplies automatic settings registration; ToolMenus uses deferred startup registration and owner-based cleanup. Shutdown releases the browser tab content, closes its tab, and unregisters its factory, menu owner/callback, and Message Log listing without loading UI modules during teardown.

The list model, Slate widget, and transient selection class are private [browser implementation](../Source/Dnd5eEditor/Private/Browser/SDnd5eSpellBrowser.h), not new public runtime models. The object details view inspects UDnd5eSpellBrowserSelection.Spell and its detached ReferenceReport; the original direct struct-details approach reproduced a nested-Content crash on UE 5.8.4 and is no longer used. The precise engine-side lifetime defect was not established. The current object-view path is covered by repeated updates and garbage-collection tests. Rich Content rendering, asynchronous loading, provider/reference resolution, and complete rule semantics remain separate work.

## Reference report inspection

Selecting a spell computes a detached [reference report](spell-reference-report.md) against the same editor-owned catalog. The private selection object retains both Spell and ReferenceReport as transient reflected values, and the existing object inspector displays both read-only. Expand the Reference Report category/Entries to inspect model paths, original and normalized references, stage statuses, and stage diagnostics.

The summary shows typed occurrence count, original targets found, selectors normalized, normalized targets found, and collection-level diagnostic count. These are independent counters; both lookup routes can resolve different targets. Per-entry diagnostics remain under their respective stages. A zero-reference result is distinct from no selection or a collection failure, and opaque-fallback diagnostics mean typed counts do not include every potential reference in preserved content.

Reports and summary counts are computed once per row selection. The text attribute returns cached text; it does not scan the catalog or rebuild a report each frame. Search changes and catalog-refresh notifications clear both selected data and summary, requiring reselection for a new snapshot. Reports do not trigger navigation, catalog rewriting, source-default selection, or rule execution.

## Verification

The user verified editor loading of 319 source-marked SRD records, selection persistence after restart, and successful spell selection after the details-view correction. The current 887-case standard / 923-case total [automation run](testing.md) retains coverage of browser metadata/exact identity, name searching, refresh notifications, the production widget's selection/search/details flow, copy isolation, garbage collection, and menu/tab registration. Report-specific tests additionally drive populated read-only inspection, cached summary text, zero/failure states, private property flags/defaults, GC/copy isolation, and search/refresh clearing. Existing config tests check that the actual user-config file and settings default object remain unchanged. The Item Browser uses explicit reference actions to navigate to loaded targets.

Automated coverage drives the real Slate controls and details updates without simulating screen clicks, docking gestures, or native file dialogs; it does not unload its own executing test module. Interactive picker/persistence and corrected spell selection have manual evidence. Docking appearance, scrolling/expansion presentation, and teardown during module unload are not claimed as fully simulated UI coverage. The runtime source-mapping limits remain those documented by the reader and loader.

## Additional runtime request options

The runtime native/Blueprint [supplementary, edition-policy, and validation request fields](spell-data-inputs.md) are implemented. This editor settings page still exposes the five primary/availability selection fields above. It does not automatically supply supplementary files, classify editions, or enable Content validation.

## Load items and definitions

Open **Tools → Dnd5e → Equipment and Vehicles → Items → Dataset Settings**, or **Editor Preferences → General → Dnd5e Item Dataset**. Choose an absolute local **Dataset Root**, enter a **Dataset Namespace**, and select explicit JSON files for **Base Files**, **Item Files**, **Definition Files**, and **Supplement Files**. The first two lists together must contain at least one selection. Definition and supplement selections are optional. A combined base and definition document may appear in both roles.

**Tools → Dnd5e → Equipment and Vehicles → Items → Load Dataset** saves the local item settings and opens an item load page in the **Dnd5e Dataset** Message Log. Success reports the total of item and group records, the definition count, and the diagnostic count. The item subsystem retains both new catalogs before notifying listeners. A failed reload reports its diagnostics and preserves both active objects. The item catalog and definition catalog belong to the editor session, while selected paths persist in the per-project user settings.

The editor item settings expose base, primary, definition, supplement, and variant inputs. In **Variants**, select **Variant Files** and add explicit **Variant Selections** for the base and template pairs you want. Document indices refer to the displayed file lists and row indices refer to the zero-based JSON array positions. Applying the full library selects `magicvariants.json`. It keeps existing variant selections when their root and indexed file lists still match. An empty selection adds zero generated pairs. The Spell Browser continues to read the spell session. The Item Browser reads its own catalog through the item editor subsystem.

## Browse loaded items and groups

Open **Tools → Dnd5e → Equipment and Vehicles → Items → Open Browser**. The separate dockable tab reads the current item catalog. Opening it performs no file load. The summary counts items and groups, and each row shows name, record kind, primary publication, and rarity. Search matches names case-insensitively and preserves catalog order.

Selecting a row retrieves the exact record by ID. Item details show a detached typed item. Group details include the group's common item values and authored member selectors. The property inspector is read-only. Search and successful reloads clear the previous selection. The active search is reapplied after a reload. Failed loads leave the current catalog and selection available.

The selected item or group's stat card shows its name and primary source with page, plus equipment classification, rarity, price, weight, and charge capacity. Weapon damage, alternate damage, range, and armor statistics align to the right. A single positive whole copper amount divisible by 100 displays in gold. Mixed denominations retain their order and units. Zero amounts remain visible. The text preview follows the order of supported description and supplementary blocks, with bounded depth and length. Expand **Typed details** to inspect the structured record, including block types that use a preview placeholder. Search changes and successful reloads clear the overview together with the typed selection.

### Follow item references

The overview lists authored group members, item type and property definitions, mastery definitions, and attached spells. Each row shows the selector and its match status. A unique match enables its action. Missing publications, ambiguous selectors, and unavailable targets stay visible as disabled rows.

A member opens the exact item in the Item Browser. A definition opens a preview of its loaded description in the current pane. An attached spell opens or focuses the Spell Browser and selects the exact spell record. If a search hides the target, navigation clears that search to reveal it. For attached spells, use the same dataset namespace in the item and spell settings. Successful spell reloads recompute attachment links for the current item. Search and item reload clear the previous reference preview.

### Item description composition

The card shows direct item text, loaded type and property descriptions, then attached supplementary entries. It uses exact definition IDs within the selected item's dataset namespace. Explicit sources take precedence. For preview text on PHB items, the omitted Artisan's Tools type and Versatile property selectors can use their matching loaded PHB definitions. The original selectors and navigation statuses remain as authored. Retained source metadata is available in Typed details.

## Use both browsers together

Load the item and spell datasets through their respective Tools actions. Use the same dataset namespace for related records so an attached-spell selector can match within the loaded spell catalog. The two browsers can remain open together. Expand **Typed details** to inspect the underlying values for the selected card.

A card can show equipment statistics even when the item has no description entries. Load the relevant item definition files to make supported type and property descriptions available. An attached spell with an omitted source stays visible as a disabled reference even when a spell with the same name is loaded.
