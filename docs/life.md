# Names and life history

## Editor browser

1. Open **Tools → Dnd5e → Rules and Publications → Names and Life History → Open Browser**. Choose **Dataset settings**.
2. Select the local directory that contains both `names.json` and `life.json`. Set a stable Dataset Namespace, for example `local-life`. Click **Load names and life history**.
3. Filter by record name. The list identifies each record's category and source. A race and a class or background can share a name.
4. Select a record. **Entries** shows each named option with its die and inclusive results, or the numbered reasons, additional lists and trinkets. **Typed details** exposes the individual fields.
5. On **References**, choose a unique match to open its record in a loaded Classes, Origins or Bestiary browser. If a target is missing or ambiguous the label and content path remain visible. Reloading a related catalog refreshes the links. The browser checks the target again when clicked.

## What loads

The file loader reads both documents into a single batch. The C++ document reader and Blueprint builder also accept selected documents. The catalog publishes the complete batch after validation. If a load fails, check the dataset log for the file and JSON pointer. The prior successful catalog is retained.

| Array | Category tag suffix under `Dnd5e.Category.Life` | Structure |
| --- | --- | --- |
| `name` | `NameTable` | One collection per named publication record. Each option has its own die, ordered intervals and inline results. |
| `lifeClass` | `ClassHistory` | One reasons list followed by the additional lists under their source labels. |
| `lifeBackground` | `BackgroundHistory` | One reasons list per background. |
| `lifeTrinket` | `Trinkets` | One file-scoped record named Trinkets with source `life.json`. Its entries retain the source array order. |

Each identity combines dataset namespace, category, name and publication source. The trinket array has no supplied publication ID. Its file identity and root pointer preserve that distinction. Record provenance keeps the source page when supplied. The record holds serialized source JSON, and sections and entries have their own content metadata.

## C++ and Blueprints

Use `FDnd5eJsonLifeReader::ReadDocuments` to validate documents without publishing. For a Blueprint catalog, create a `UDnd5eLifeCatalogObject` and use `UDnd5eJsonLifeLibrary::LoadCatalog` with the directory and namespace or `BuildCatalog` with documents.

Use `QueryIds` with the namespace and `TryGetRecord` with an ID. An empty namespace includes all records. `MatchSelector` and `ResolveReference` use the shared publication lookup rules. The catalog validates identities, subject links, section shapes, inline content and full interval coverage before `ReplaceRecords` swaps its records and index.

### Looking up a result

Choose a section by label or index. Pass it and an integer to `UDnd5eLifeLibrary::FindLifeEntry`. The output contains the result and the entire matching interval. Out-of-range values return false and clear the output.

- Name tables use a single die such as `d100`. Each interval starts at the next uncovered roll. The final row must reach the die maximum. The reader maps a printed percentile **00** to **100** and keeps a flag so the browser can display the original notation. Pass **100** to the lookup.
- Reasons, extra class sections and trinkets use one-based positions. For example, pass **1** to read the first entry. The die expression stays empty because these arrays supply no die.
- The calling project chooses the input. The catalog supports inspecting outcomes without running a character generator.

### Subject and inline references

`CollectLifeReferences` returns the typed class or background selector at `/Subject` when present. It also walks the inline results in every section. Pass the selector to the corresponding catalog's `MatchSelector` with the target dataset namespace. Class and background histories use the source in the record. Name table titles are labels, with no inferred species IDs.

The combined PHB heading **Guild Artisan (Guild Merchant)** refers to the base **Guild Artisan** background. The original heading, publication identity and serialized input keep the combined form. The exception applies only to that PHB background history. Creature tags use the shared Bestiary lookup, including its default publication when omitted. Other references keep their typed targets and paths for inspection.

## Reflected models

### FDnd5eLifeEntry

| Field | C++ type and default |
| --- | --- |
| `Minimum` | `int32 = 0` |
| `Maximum` | `int32 = 0` |
| `bPercentileZero` | `bool = false` |
| `Result` | `TArray<FDnd5eInlineContent>` |
| `Metadata` | `FDnd5eContentMetadata` |

### FDnd5eLifeSection

| Field | C++ type and default |
| --- | --- |
| `Label` | `FString` |
| `DiceExpression` | `FString` |
| `Maximum` | `int32 = 0` |
| `bReasons` | `bool = false` |
| `Entries` | `TArray<FDnd5eLifeEntry>` |
| `Metadata` | `FDnd5eContentMetadata` |

### FDnd5eLifeRecord

| Field | C++ type and default |
| --- | --- |
| `Header` | `FDnd5eRecordHeader` |
| `Identity` | `FDnd5eRecordSelector` |
| `bHasSubject` | `bool = false` |
| `Subject` | `FDnd5eRecordSelector` |
| `Sections` | `TArray<FDnd5eLifeSection>` |
| `SourceRecordJson` | `FString` |
