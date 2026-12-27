# Random encounter tables

## Browse in Unreal Editor

1. Open **Tools → Dnd5e → Creatures and Encounters → Random Encounters → Open Browser** and choose **Dataset settings**.
2. Point Dataset Root at the directory containing `encounters.json`. Set Dataset Namespace to a stable identifier such as `local-encounter`. Choose **Load encounters**.
3. Search by collection name or publication. Select a collection and read **Tables** in source order. Each heading shows the available caption, level range, page and dice. Outcomes keep their inclusive ranges, inline descriptions, optional attitudes and footnotes. **Typed details** exposes the reflected data.
4. Load a local catalog in the Bestiary and return to **References**. Use **Open in Bestiary** to navigate to the matched stat block. The browser refreshes links when either catalog changes and checks the target again on click. An unavailable or ambiguous reference stays visible with its path.

The editor reads local files. The plugin distribution contains the implementation and invented fixtures. The per-project user setting owns the root. A failed reload retains the last valid catalog.

## Import and identity

`FDnd5eJsonEncounterReader::ReadDocuments` reads the root `encounter` array. Use `UDnd5eJsonEncounterLibrary::BuildCatalog` with documents or `LoadCatalog` for the local data root. A single record owns all of one publication's ordered tables for the named location or theme. The record ID includes namespace, encounter category, source and name. Page and level are descriptive attributes. The reader retains the serialized record and JSON pointers for each nested table, outcome and footnote.

Use `FDnd5eEncounterCatalog` in C++ or `UDnd5eEncounterCatalogObject` in Blueprints. `QueryIds` accepts a dataset namespace. An empty namespace includes every loaded dataset. `TryGetRecord` copies the selected collection. `MatchSelector` and `ResolveReference` use the shared publication matching rules. `ReplaceRecords` checks the whole batch before swapping the active records and index.

## Choose a table and outcome

1. Call `FindEncounterTables` with a collection and character level 1 through 20. The returned array contains zero-based indices of all eligible tables, including unrestricted ones. Several tables can apply to the same level. Use their captions to choose a location.
2. Read the selected table's dice expression. The importer accepts bounded positive dice terms such as `d100`, `1d20` and `d12 + d8`. A sum uses the number of dice as its minimum and the sum of their maximums as its maximum. The mixed example spans 2 through 20. The host supplies the roll.
3. Pass the total to `FindEncounterRow`. For percentile dice, pass **100** for a printed **00**. Source zero endpoints are normalized to 100 and marked on the row. Zero as a numeric lookup fails. Ranges must be adjacent, ordered and cover all possible totals exactly once. Failure clears the output.
4. Display the result and any attitude. Some tables mark the attitude column while individual outcomes omit it. Six such outcomes occur in the local baseline. Footnotes belong to the entire table.

## Bestiary links

`CollectEncounterReferences` returns occurrences from outcomes, attitude text and footnotes with their content paths. For a creature occurrence, pass the target selector and a creature catalog to `FindEncounterCreatures`. The selector preserves the original name even when the text uses a display alias.

Creature tags with no source use the encounter format's default `MM` for lookup. This rule leaves the stored selector untouched. Explicit sources select that publication. Missing catalogs, unsupported qualifiers and non-creature targets return no creature IDs. The browser offers navigation only when exactly one ID matches. Use the full local Bestiary for the audit. Smaller selections such as the SRD can leave links unavailable.

## Models

### FDnd5eEncounterNote

| Field | C++ type and default |
| --- | --- |
| `Text` | `TArray<FDnd5eInlineContent>` |
| `Metadata` | `FDnd5eContentMetadata` |

### FDnd5eEncounterRow

| Field | C++ type and default |
| --- | --- |
| `Minimum` | `int32 = 0` |
| `Maximum` | `int32 = 0` |
| `bPercentileZero` | `bool = false` |
| `Result` | `TArray<FDnd5eInlineContent>` |
| `Attitude` | `TArray<FDnd5eInlineContent>` |
| `Metadata` | `FDnd5eContentMetadata` |

### FDnd5eEncounterTable

| Field | C++ type and default |
| --- | --- |
| `DiceExpression` | `FString` |
| `RollMinimum` | `int32 = 0` |
| `RollMaximum` | `int32 = 0` |
| `MinLevel` | `int32 = -1` |
| `MaxLevel` | `int32 = -1` |
| `Page` | `int32 = -1` |
| `Caption` | `FString` |
| `CaptionPrefix` | `FString` |
| `CaptionSuffix` | `FString` |
| `bRollAttitude` | `bool = false` |
| `Rows` | `TArray<FDnd5eEncounterRow>` |
| `Footnotes` | `TArray<FDnd5eEncounterNote>` |
| `Metadata` | `FDnd5eContentMetadata` |

### FDnd5eEncounterRecord

| Field | C++ type and default |
| --- | --- |
| `Header` | `FDnd5eRecordHeader` |
| `Identity` | `FDnd5eRecordSelector` |
| `Tables` | `TArray<FDnd5eEncounterTable>` |
| `SourceRecordJson` | `FString` |
