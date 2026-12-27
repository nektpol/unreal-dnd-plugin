# Recipes

A recipe is a publication with measured ingredients, optional equipment, serving information and structured preparation steps. The plugin reads the original batch size. A consuming project can use the numbers and templates to implement scaling or crafting.

## Editor browser

Open **Tools → Dnd5e → Tables and Crafting → Recipes → Dataset Settings**.

| Setting | Value |
| --- | --- |
| Dataset Root | Local directory containing `recipes.json` |
| Dataset Namespace | Stable name for this dataset, initially `local-recipes` |
| Include Supplementary | Enable to also read `fluff-recipes.json` from the same directory |
| Artwork Root | Optional local `img` directory, the base for relative image paths |

Choose **Load recipes**. If loading fails, the previous catalog remains available. The four tabs show different views of the selected record.

- **Recipe** shows classifications, yield, serving notes, ingredient sections, equipment, instructions, cook’s notes and the attached background.
- **Images** loads local illustrations on demand. A recipe can have background text without illustrations.
- **References** links to recipes with an exact publication match. It also shows references to other categories, additional citations and the source locations.
- **Typed details** exposes the selected copy, including raw templates, quantities and source evidence.

## Reading and looking up records

Use `FDnd5eJsonRecipeReader::ReadDocuments` to parse supplied documents without changing a catalog. In Blueprints construct a `UDnd5eRecipeCatalogObject` and call `UDnd5eJsonRecipeLibrary::BuildCatalog` with documents or `LoadCatalog` with a directory, namespace and supplementary toggle. Check the returned status before reading the new results.

The primary array is `recipe`. The optional `recipeFluff` rows attach by namespace, name and publication, regardless of document order. Supplement copies follow the supplied parent chain with cycle and size checks. An absent parent or invalid document fails the load. `FDnd5eRecipeCatalog::ReplaceRecords` checks the batch before replacing the active records.

Use `QueryIds` with `EDnd5eRecipeDiet::Unspecified` for all diets, then `TryGetRecord` for a detached copy. An empty namespace filter lists all namespaces. For a lookup, supply a namespace and a recipe selector to `MatchSelector`, or pass a typed reference to `ResolveReference`. Qualified IDs use `dnd5e:recipe:v1:` and the normalized, escaped name and publication. Aliases do not change identity. An omitted publication returns `MissingSource` even with a single candidate.

`UDnd5eRecipeLibrary::CollectRecipeReferences` traverses serving notes, group headings, lines, instructions, cook’s notes and supplementary Content. An occurrence under `/Ingredients/2/Lines/0/Display` belongs to the first line of the third group. Paths describe the typed record. Metadata identifies the original JSON location.

## Quantities and servings

For an ingredient with `amount1` equal to 1.5 and `amount2` equal to 2, the template `{=amount1/v} cups of meal and {=amount2} {@unit {=amount2}|pear|pears}` displays as **1½ cups of meal and 2 pears**. The quantity array still holds 1.5 and 2.

- Slots run consecutively from `amount1` through `amount5`. A bare slot displays its literal. The reader supports the fraction (`v`), ceiling (`c`), word (`x`), title-case word (`xt`) and combined (`cxt`) forms used in the dataset.
- A unit token supplies its own singular and plural forms. Quantities above one select the plural. Text outside templates passes through the shared inline reader.
- Missing slots, invalid quantities and malformed unit tokens fail the read. An amount that the template never uses remains in the record and produces a located `Dnd5e.Recipes.UnusedAmount` warning.
- An ingredient section with numeric page zero keeps the original value in `SourceRecordJson` and leaves its typed page unspecified. The reader reports `Dnd5e.Recipes.UnspecifiedPage`. Negative page numbers still fail.
- A supplied serving count is either positive and exact or a positive ordered range. A recipe may also specify a separate yield.

## Blueprint model

### `FDnd5eRecipeRecord`

| Property | C++ type and default | Meaning |
| --- | --- | --- |
| `Header` | `FDnd5eRecordHeader = {}` | Display name, stable identifier and source evidence, including supplement ancestry. |
| `Identity` | `FDnd5eRecordSelector = {}` | Recipe category, canonical name and publication. |
| `Aliases` | `TArray<FString> = {}` | Alternative names for display. |
| `RecipeType` | `FString = FString()` | Source type, when supplied. |
| `DishTypes` | `TArray<FString> = {}` | Published dish classifications in order. |
| `Diet` | `EDnd5eRecipeDiet = EDnd5eRecipeDiet::Unspecified` | Source codes V, C and X map to Vegan, Vegetarian and Omnivore respectively. |
| `AllergenGroups` | `TArray<FString> = {}` | Source declarations only. No allergen inference. |
| `MiscTags` | `TArray<FString> = {}` | Additional labels such as alcohol and feast. |
| `Makes` | `FString = FString()` | Yield as text, including a numeric yield when supplied. |
| `Serves` | `FDnd5eRecipeServings = {}` | Serving count or range, independent of yield. |
| `Ingredients` | `TArray<FDnd5eRecipeGroup> = {}` | Ordered groups, including unheaded runs before or after a section. |
| `Equipment` | `TArray<FDnd5eRecipeLine> = {}` | Tools in source order using the same quantity format as ingredients. |
| `Instructions` | `TArray<FDnd5eContentBlock> = {}` | Required preparation steps, including named sections. |
| `CooksNotes` | `TArray<FDnd5eContentBlock> = {}` | Optional notes from the author. |
| `OtherSources` | `TArray<FDnd5eRecordProvenance> = {}` | Additional publication citations. |
| `SupplementaryTextHint` | `EDnd5eDataAvailability = EDnd5eDataAvailability::Unknown` | Source declaration for supplementary text. |
| `SupplementaryImagesHint` | `EDnd5eDataAvailability = EDnd5eDataAvailability::Unknown` | Source declaration for supplementary images. |
| `bHasSupplementaryContent` | `bool = false` | Whether the reader attached a matching supplement. |
| `SupplementaryContent` | `FDnd5eSupplementaryContent = {}` | Background text and image blocks from the supplement. |
| `PreservedFields` | `TArray<FDnd5eOptionExtension> = {}` | Unknown primary fields retained with their locations and warnings. |
| `SourceRecordJson` | `FString = FString()` | Original primary JSON evidence. |

### `FDnd5eRecipeGroup`

| Property | C++ type and default | Meaning |
| --- | --- | --- |
| `Heading` | `TArray<FDnd5eInlineContent> = {}` | Name of an ingredient section. Empty for consecutive loose lines. |
| `Lines` | `TArray<FDnd5eRecipeLine> = {}` | Individual ingredients in publication order. |
| `Metadata` | `FDnd5eContentMetadata = {}` | Section location and optional page. Loose groups refer to the ingredient array. |

### `FDnd5eRecipeLine`

| Property | C++ type and default | Meaning |
| --- | --- | --- |
| `SourceText` | `FString = FString()` | Original line or ingredient entry, before substitutions. |
| `Amounts` | `TArray<FDnd5eNumber> = {}` | One to five supplied amounts in slot order, or empty for an unmeasured line. Each retains its numeric spelling. |
| `Display` | `TArray<FDnd5eInlineContent> = {}` | Readable inlines after expanding quantities and unit forms. Contains typed references. |
| `Metadata` | `FDnd5eContentMetadata = {}` | Location of the original line. |

### `FDnd5eRecipeServings`

| Property | C++ type and default | Meaning |
| --- | --- | --- |
| `Exact` | `int32 = 0` | Fixed count, or zero when absent. |
| `Minimum` | `int32 = 0` | Lower end of a range, or zero. |
| `Maximum` | `int32 = 0` | Upper end of a range, or zero. |
| `Note` | `TArray<FDnd5eInlineContent> = {}` | Optional serving qualification with inline Content. |

### `FDnd5eJsonRecipeReadResult`

| Property | C++ type and default | Meaning |
| --- | --- | --- |
| `Status` | `EDnd5eJsonReadStatus = EDnd5eJsonReadStatus::NotAttempted` | Outcome of this attempt. |
| `Records` | `TArray<FDnd5eRecipeRecord> = {}` | Validated records in input order. Empty on failure. |
| `Diagnostics` | `TArray<FDnd5eDiagnostic> = {}` | Located warnings, errors and informational messages. |
| `SupplementsAttached` | `int32 = 0` | Number of matched supplements. |
| `UnmatchedSupplements` | `int32 = 0` | Number of supplements without a supplied primary. |

See [automated recipe coverage](testing.md#recipes) for snapshot counts and checks.
