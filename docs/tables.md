# Tables and table groups

## Editor browser

Open **Tools → Dnd5e → Tables and Crafting → Tables → Dataset Settings**. Select **Dataset Root** at the local data directory containing `tables.json`. Enable **Include Generated** to also read `generated/gendata-tables.json`. The loader reads that index from disk. Set **Artwork Root** to the local `img` directory for illustrations embedded in cells. The default namespace is `local-tables`.

Choose **Load tables**. The browser lists named tables and groups with their publication and chapter. Filter by name and select an entry. A failed reload keeps the last successful catalog available.

- **Table** renders the shared Slate grid with header bands, spanning cells, roll ranges, footnotes and horizontal scrolling. For a group, read the numbered tables in source order. The location trail, section and page appear above the corresponding member when supplied.
- **Images** shows the artwork in header and body cells from the selected record, loaded on demand.
- **References** shows reprints and links from captions, cells, footnotes and nested content. Select an exact table match to navigate within the current catalog.
- **Typed details** shows a detached copy of the selected record, including locators, source flags, presentation hints and original JSON.

The shared grid previews up to 256 rows, 64 columns and 4,096 cells per grid. Long text has a tooltip. The complete typed rows remain accessible through the inspector and the catalog. A source header skew hint stays available on the cell. Slate uses horizontal header lettering.

## Import and identity

`FDnd5eJsonTableReader::ReadDocuments` accepts JSON documents containing `table`, `tableGroup` or both. The containing array determines the publication kind. An explicit type must agree with it. Publication names and sources are required. The reader accepts the primary file alone or both files together in either order. The generated index is optional. Every document has its own file context and Content budget. Each named declaration has a 100,000-value limit, and a document can contain up to 250,000 converted Content values.

A standalone publication owns one member. A group owns a nonempty ordered array. Its children retain their individual Content paths and optional page, heading, section index and ancestor trail. Inline tables inside cells remain Content. Only top-level publications receive catalog IDs.

In the 2.39.0 data, the primary file has 13 records. The generated index adds 2,377 standalone records and 22 groups. All 2,412 name and publication pairs are distinct. Of the 92 members, 20 have identical row data to a standalone table from the same publication. Matching rows alone cannot establish identity. The browser keeps each group intact.

Use `UDnd5eJsonTableLibrary::BuildCatalog` with supplied documents or `LoadCatalog` with a local root, namespace and generated toggle. Both functions take a `UDnd5eTableCatalogObject`. Validate the result status and diagnostics. Duplicate identities, reversed roll ranges, malformed groups and unsupported required shapes fail atomically. Unknown primary fields go to `PreservedFields` with diagnostics. The original source record provides evidence for presentation details and unmodeled extensions.

## Query and references

Use `FDnd5eTableCatalog` from C++ or `UDnd5eTableCatalogObject` from Blueprints. `QueryIds` accepts a dataset namespace and `EDnd5eTableKind`. Choose `Unspecified` for both kinds, `Table` for standalone records or `Group` for collections. An empty namespace includes all namespaces. `TryGetRecord` returns a copy. For each member, pass `Content` to `UDnd5eContentLibrary::TryGetTable` to obtain the existing `FDnd5eTableContent` grid.

Both kinds share the table category and the `dnd5e:table:v1:` identity prefix. Catalog keys include the dataset namespace and normalized name and source. An explicitly qualified `@table` link carries the matching typed ID. `MatchSelector` and `ResolveReference` return `MissingSource` for a selector with no publication and expose possible matches. Always check the status before using the output. Different publications of a table can have the same title.

`UDnd5eTableLibrary::CollectTableReferences` visits member Content in order and appends the qualified reprint selectors. A path beginning with `/Tables/1` belongs to the second member. Each source record retains its own file and pointer. A chapter index is local to the source publication. The parent property and UID identify the entity from which a generated table was extracted.

## Reading the grid

A cell can contain text, nested blocks, an illustration, or a typed roll. `bHasRollRange` identifies an authored range. A percentile endpoint of zero has a numeric bound of 100 with its original display value. A printed range with no roll metadata stays readable as text. The importer keeps name-generator and generation-exclusion flags for consumers.

Three malformed alignment classes in the local index (`-text-right`, `text-enter` and `text`) produce located presentation warnings. The original classes remain available in the source evidence. Their columns use the browser’s default alignment.

## Reflected fields

### `FDnd5eTableChapter`

| Property | C++ type | Default |
| --- | --- | --- |
| `Index` | `int32` | `-1` |
| `Name` | `FString` | `{}` |
| `OrdinalType` | `FString` | `{}` |
| `OrdinalIdentifier` | `FString` | `{}` |

### `FDnd5eTablePathEntry`

| Property | C++ type | Default |
| --- | --- | --- |
| `Name` | `FString` | `{}` |
| `Page` | `FDnd5ePageReference` | `{}` |

### `FDnd5eTableMember`

| Property | C++ type | Default |
| --- | --- | --- |
| `Content` | `FDnd5eContentBlock` | `{}` |
| `Page` | `FDnd5ePageReference` | `{}` |
| `Section` | `FString` | `{}` |
| `SectionIndex` | `int32` | `-1` |
| `Path` | `TArray<FDnd5eTablePathEntry>` | `{}` |

### `FDnd5eTableRecord`

| Property | C++ type | Default |
| --- | --- | --- |
| `Header` | `FDnd5eRecordHeader` | `{}` |
| `Identity` | `FDnd5eRecordSelector` | `{}` |
| `Kind` | `EDnd5eTableKind` | `EDnd5eTableKind::Unspecified` |
| `Chapter` | `FDnd5eTableChapter` | `{}` |
| `ParentType` | `FString` | `{}` |
| `ParentUid` | `FString` | `{}` |
| `bIgnoreForGeneration` | `bool` | `false` |
| `Tables` | `TArray<FDnd5eTableMember>` | `{}` |
| `Reprints` | `TArray<FDnd5eRecordSelector>` | `{}` |
| `OtherSources` | `TArray<FDnd5eRecordProvenance>` | `{}` |
| `PreservedFields` | `TArray<FDnd5eOptionExtension>` | `{}` |
| `SourceRecordJson` | `FString` | `{}` |

### `FDnd5eJsonTableReadResult`

| Property | C++ type | Default |
| --- | --- | --- |
| `Status` | `EDnd5eJsonReadStatus` | `EDnd5eJsonReadStatus::NotAttempted` |
| `Records` | `TArray<FDnd5eTableRecord>` | `{}` |
| `Diagnostics` | `TArray<FDnd5eDiagnostic>` | `{}` |

See [table audit and tests](testing.md#tables-and-table-groups) for local dataset arguments and the aggregate report.
