# Homecrafts

## Editor browser

Open **Tools → Dnd5e → Tables and Crafting → Homecrafts → Dataset Settings**. Set **Dataset Root** to the directory containing `homecrafts.json`. Enable **Include Supplementary** to load `fluff-homecrafts.json` alongside it. **Artwork Root** points to the local `img` directory containing `crochetpatterns`. The default namespace is `local-homecrafts`.

Choose **Load homecrafts**. If loading fails, the previous catalog remains available. Check the dataset log for the file and JSON pointer.

- **Homecraft** shows designers, difficulty, pattern type, measurements, materials, instructions and background.
- **Images** loads local illustrations on demand.
- **References** shows related items and creatures, inline links, other publications and provenance.
- **Typed details** exposes a copy of the selection including the original source record.

## Catalog and links

`FDnd5eJsonHomecraftReader::ReadDocuments` reads supplied JSON documents. The publication reader joins `crochetPattern` and `crochetPatternFluff` arrays by namespace, name and publication in either document order.

In Blueprint, create a `UDnd5eHomecraftCatalogObject`. Use `UDnd5eJsonHomecraftLibrary::LoadCatalog` with the directory, namespace and supplementary toggle, or `BuildCatalog` with supplied documents. Check the returned status and diagnostics. Both paths validate the batch before publishing it. Native callers can also use `FDnd5eHomecraftCatalog::ReplaceRecords`.

Use `QueryIds` with `EDnd5eHomecraftLevel::Unspecified` for all levels. An empty namespace includes every namespace. Pass an ID to `TryGetRecord` for a detached copy. The source codes B, I and A mean Beginner, Intermediate and Advanced.

`MatchSelector` and `ResolveReference` use the pattern name and publication. Qualified `@crochet` references use the `Dnd5e.Category.Homecraft` tag and the `dnd5e:homecraft:v1:` identity prefix. An omitted publication returns `MissingSource` with candidates. `UDnd5eHomecraftLibrary::CollectHomecraftReferences` returns the explicit item and creature selectors followed by references from the pattern sections, background and illustrations. Use the item and creature catalogs for those targets.

## Measurements

Each width and height retains its original label alongside its millimeter value. An omitted height has an empty display string and a zero measurement. A pattern without a size array can still have a size note.

A flat list of hook diameters becomes one unnamed group. Named groups keep their labels and publication order. For example, two groups can associate a 6 mm hook with one size and a 3.75 mm hook with another. The reader keeps those names independently of size labels.

## Reference coverage

The 2.39.0 dataset has 20 patterns and 20 supplementary records. It contains nine item selectors and eight creature selectors. The reader also finds 52 inline references. The 69 occurrences include four links inside a footnote nested in a superscript. The browser displays the footnote with its surrounding paragraph at the normal baseline. The original superscript markup remains in the formatted span.

## Reflected fields

### `FDnd5eHomecraftDimension`

| Property | C++ type | Default |
| --- | --- | --- |
| `Millimeters` | `int32` | `0` |
| `Display` | `FString` | `{}` |

### `FDnd5eHomecraftSize`

| Property | C++ type | Default |
| --- | --- | --- |
| `Name` | `FString` | `{}` |
| `Width` | `FDnd5eHomecraftDimension` | `{}` |
| `Height` | `FDnd5eHomecraftDimension` | `{}` |

### `FDnd5eHomecraftHooks`

| Property | C++ type | Default |
| --- | --- | --- |
| `Name` | `FString` | `{}` |
| `Millimeters` | `TArray<double>` | `{}` |

### `FDnd5eHomecraftRecord`

| Property | C++ type | Default |
| --- | --- | --- |
| `Header` | `FDnd5eRecordHeader` | `{}` |
| `Identity` | `FDnd5eRecordSelector` | `{}` |
| `Designers` | `TArray<FString>` | `{}` |
| `Level` | `EDnd5eHomecraftLevel` | `EDnd5eHomecraftLevel::Unspecified` |
| `PatternType` | `FString` | `{}` |
| `Sizes` | `TArray<FDnd5eHomecraftSize>` | `{}` |
| `SizeNote` | `FString` | `{}` |
| `Hooks` | `TArray<FDnd5eHomecraftHooks>` | `{}` |
| `Yarn` | `TArray<FDnd5eContentBlock>` | `{}` |
| `Notions` | `TArray<FDnd5eContentBlock>` | `{}` |
| `Gauge` | `TArray<FDnd5eContentBlock>` | `{}` |
| `Abbreviations` | `TArray<FDnd5eContentBlock>` | `{}` |
| `Stitches` | `TArray<FDnd5eContentBlock>` | `{}` |
| `Notes` | `TArray<FDnd5eContentBlock>` | `{}` |
| `Instructions` | `TArray<FDnd5eContentBlock>` | `{}` |
| `Finishing` | `TArray<FDnd5eContentBlock>` | `{}` |
| `RelatedCreatures` | `TArray<FDnd5eRecordSelector>` | `{}` |
| `RelatedItems` | `TArray<FDnd5eRecordSelector>` | `{}` |
| `OtherSources` | `TArray<FDnd5eRecordProvenance>` | `{}` |
| `SupplementaryTextHint` | `EDnd5eDataAvailability` | `EDnd5eDataAvailability::Unknown` |
| `SupplementaryImagesHint` | `EDnd5eDataAvailability` | `EDnd5eDataAvailability::Unknown` |
| `bHasSupplementaryContent` | `bool` | `false` |
| `SupplementaryContent` | `FDnd5eSupplementaryContent` | `{}` |
| `PreservedFields` | `TArray<FDnd5eOptionExtension>` | `{}` |
| `SourceRecordJson` | `FString` | `{}` |

### `FDnd5eJsonHomecraftReadResult`

| Property | C++ type | Default |
| --- | --- | --- |
| `Status` | `EDnd5eJsonReadStatus` | `EDnd5eJsonReadStatus::NotAttempted` |
| `Records` | `TArray<FDnd5eHomecraftRecord>` | `{}` |
| `Diagnostics` | `TArray<FDnd5eDiagnostic>` | `{}` |
| `SupplementsAttached` | `int32` | `0` |
| `UnmatchedSupplements` | `int32` | `0` |

See [Homecrafts test coverage](testing.md#homecrafts) for the local snapshot and regression tests.
