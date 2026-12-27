# Deities

A deity record describes one publication of a deity in one pantheon. The reader retains the published facts, structured lore, artwork, source relationships and piety reward links. Tracking devotion and applying rewards remain responsibilities of the consuming project.

## Editor browser

Open **Tools → Dnd5e → Rules and Publications → Deities → Dataset Settings**. Select the local directory containing `deities.json` and enter a dataset namespace. Set **Artwork Root** to the local `img` directory. Enable **Load Rewards** to read `rewards.json` from the same directory. Return to the browser and choose **Load deities**.

| Page | Contents |
| --- | --- |
| Overview | Pantheon, group, title, alternate names, alignment, domains, province, plane, worshipers, symbol, piety, extension source and available lore. |
| Images | Holy symbol and illustrations from sections of the description. Images load on demand from the local artwork root. |
| References | Related printings, available reward previews, references with property paths, additional citations and the source chain. Select a matched deity link to open that record. |
| Typed details | A read-only copy of the complete record, including the original JSON and source metadata. |

Try **Athreos** from **MOT** for a symbol, an illustration and four piety rewards. For a publication with multiple pantheons, look up **Tyr** from **PHB**. The Forgotten Realms and Norse entries have different IDs. Some publications supply only summary fields. In 2.39.0, 216 of the 563 records contain `entries`.

## C++ and Blueprint access

1. Construct and retain a `UDnd5eDeityCatalogObject`. Use `UDnd5eJsonDeityLibrary::LoadCatalog` with that object, the local data root and the namespace. Given JSON strings, use `BuildCatalog` with an array of `FDnd5eJsonDocument` values instead. C++ can also call `FDnd5eJsonDeityReader::ReadDocuments` directly.
2. Check the returned status and diagnostics. On success, use `QueryIds` with a namespace or an empty string for all namespaces. `TryGetRecord` returns the matching record by ID.
3. For a named lookup call `UDnd5eDeityLibrary::MakeDeitySelector` and `MatchSelector`. Use `GetPantheon` to read the selector qualifier. Treat only `Matched` as a resolved lookup.
4. Call `UDnd5eDeityLibrary::CollectDeityReferences` for source links, symbols, image metadata and description references. Use `ResolveReference` for deity targets. To preview piety rewards, supply the reward catalog in the same namespace and use its `ResolveReference` for Reward targets.

`FDnd5eDeityCatalog::ReplaceRecords` validates the candidate batch before publishing its ID and printing indexes. A failed editor load, including failure of a requested reward load, retains the previous catalogs. The editor keeps dataset and artwork settings per user.

## Identity and publication handling

The namespace and the Deity category accompany the source key `dnd5e:deity:v1:<name>|<pantheon>|<source>`. Key components follow the shared normalization and escaping rules. The inline form is `{@deity Name|Pantheon|Source|Display}`. Display text never enters the ID.

| Selector | Behavior |
| --- | --- |
| Name, pantheon and source | Exact ID lookup. The JSON reader can assign a target ID before a catalog is loaded. |
| Name and source, pantheon omitted | Match by publication. Return Ambiguous for multiple pantheons, Matched for a unique result and NoMatch for none. |
| Source omitted | Return MissingSource and the candidates for the name and any supplied pantheon. |
| Inconsistent selector and target ID | Return InvalidInput and clear the output record and candidates. |

`FindRelatedPrintings` groups records in the same dataset by `reprintAlias` when supplied, otherwise by name. It excludes the current publication. These are comparison candidates and can span pantheons. It never automatically replaces an ID, assigns chronology or merges namesakes. The separate `altNames` list supplies display aliases.

The reader indexes all documents before assembling copies. A `_copy` parent requires name, pantheon and source. Missing descriptive values inherit from the parent, including symbol, alignment, domains, artwork and lore. A child declaration takes precedence, including an explicit false piety flag. Provenance starts at the child. Page, source memberships, citations and source selectors stay with the publication that supplied them. `customExtensionOf` remains a separate reference even when it points at the copy parent.

The importer rejects missing copy parents, cycles, unsupported copy operations and chains over 32 steps. Input limits are 1,024 documents, 100,000 rows and 67,108,864 input code units, with a separate copy expansion budget. Unknown primary fields produce a warning and retain the original value.

## FDnd5eDeityRecord

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader`, default | Stable ID, display name, alternate names and original source chain. |
| Identity | `FDnd5eRecordSelector`, default | Deity selector with a required pantheon and source. |
| Title | `FString`, empty | Authored epithet or title. |
| Category | `FString`, empty | Grouping within the pantheon, such as a named group of gods. |
| Alignment | `FGameplayTagContainer`, empty | Shared alignment tags. A lone Neutral represents true neutral. An empty set means unspecified. |
| Domains | `TArray<FString>`, empty | Suggested domains in authored order. The literal value Unknown is distinct from an absent list. |
| Province | `FString`, empty | Area of influence. |
| Plane | `FString`, empty | Home plane as authored. |
| Worshipers | `FString`, empty | Description of worshipers. |
| Symbol | `TArray<FDnd5eInlineContent>`, empty | Symbol description with inline formatting and references. |
| SymbolImage | `FDnd5eContentBlock`, default | Shared Image block for the symbol, independent of any description artwork. |
| Piety | `EDnd5eDataAvailability`, `EDnd5eDataAvailability::Unknown` | Whether a piety track is declared. Explicit false is Absent. |
| Description | `TArray<FDnd5eContentBlock>`, empty | Lore, instructions, tables, myths, embedded art and reward references. |
| ReprintAlias | `FString`, empty | Optional key for suggesting related printings across sources. |
| CopySource | `FDnd5eRecordSelector`, default | Qualified parent of a copied row. Empty for independent records. |
| ExtensionOf | `FDnd5eRecordSelector`, default | Explicit customExtensionOf target. Retained separately from the copy source. |
| AdditionalSources | `TArray<FDnd5eRecordProvenance>`, empty | Additional publication and page citations. |
| PreservedFields | `TArray<FDnd5eOptionExtension>`, empty | Unknown primary declarations with their location and serialized value. |
| SourceRecordJson | `FString`, empty | Serialized source row before inheritance. |

## FDnd5eJsonDeityReadResult

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Status | `EDnd5eJsonReadStatus`, `NotAttempted` | Read or publication status. |
| Records | `TArray<FDnd5eDeityRecord>`, empty | Assembled records. Empty on failure. |
| Diagnostics | `TArray<FDnd5eDiagnostic>`, empty | Errors and warnings with file and field locations where available. |

See the [pantheon qualifier](shared-models.md#fdnd5edeityselector), [reward data](rewards.md) and [deity automation tests](testing.md#deities).
