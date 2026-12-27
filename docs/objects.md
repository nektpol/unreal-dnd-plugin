# Objects

The Objects catalog holds standalone published definitions such as siege weapons. It exposes statistics, rules text, actions, references and local artwork to C++ and Blueprint. Damage rolls, variable hit point calculations and changes to a placed object belong to the consuming project.

## Editor browser

1. Open **Tools → Dnd5e → Equipment and Vehicles → Objects → Dataset Settings**.
2. Set **Dataset Root** to the directory containing `objects.json`. Keep a stable **Dataset Namespace** such as `local-objects`.
3. Enable **Include Supplementary** when `fluff-objects.json` is available. Set **Artwork Root** to the local image pack's `img` directory. The reader supplies the `objects/` part of each path.
4. Choose **Load objects**. Settings persist per editor user and project. A failed reload keeps the last successful selection available.

| Page | Contents |
| --- | --- |
| Stat Block | Size and kind, primary token, AC, HP, movement, supplied ability scores with modifiers, senses, defenses, descriptions, actions and attached lore |
| Images | Primary token and credit, alternate tokens and gallery art. This page loads its images on demand |
| References | Record targets with model paths and source locations. Select a matched object or reprint to open that publication |
| Typed details | Read-only copy of the complete record, including the original primary row and all source locations |

Some objects have no descriptive prose. Their statistics and any actions remain visible. A walking speed of zero displays as `0 ft`. An absent movement entry leaves the speed row out. Likewise, only supplied abilities appear in the score row.

### Three useful checks with the 2.39.0 dataset

- Open **Ballista** from `DMG`. Inspect the attack and hit text under **Actions** on the Stat Block page. Follow **Reprinted as** under **References** to switch to `XDMG`.
- Open **Eldritch Cannon, Flamethrower** from `TCE`. The **Images** page shows a shared token and two illustrations. The **References** page lists the copied row and its parent.
- Open **Automatic Ballista** from `HBTD`. The **Images** page shows a primary token and a top-down alternative.

## Runtime model

`Objects/Dnd5eObjectRecord.h` in the `Dnd5e` module defines the following Blueprint types. An [embedded object](shared-models.md#inline-object-stat-blocks) inside a reward remains a Content block owned by its parent. Only standalone rows receive catalog IDs.

### FDnd5eObjectRecord

| Field | C++ type and default | Source and behavior |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader{}` | Record ID, display name, primary provenance and any supplementary source chain |
| Identity | `FDnd5eRecordSelector{}` | Object category, name and publication |
| Kind | `EDnd5eObjectKind::Unspecified` | `GEN` maps to Generic, `SW` to SiegeWeapon and `U` to Other |
| bIsNpc | `bool = false` | Authored `isNpc` flag |
| bVariableSize | `bool = false` | The sole size code `V` indicates variable size |
| Sizes | `TArray<EDnd5eSize>`, empty | Ordered size alternatives, empty for variable size |
| ArmorClass | `FDnd5eObjectStat{}` | Required `ac` |
| HitPoints | `FDnd5eObjectStat{}` | Required `hp` |
| Speeds | `TArray<FDnd5eOriginSpeed>`, empty | Movement modes and distances in feet, shared with Origins |
| Abilities | `TArray<FDnd5eObjectAbility>`, empty | Supplied scores in standard ability order |
| Senses | `TArray<FString>`, empty | Authored sense descriptions with any limitations |
| DamageVulnerabilities | `FDnd5eCreatureDefenseList{}` | `vulnerable` |
| DamageResistances | `FDnd5eCreatureDefenseList{}` | `resist` |
| DamageImmunities | `FDnd5eCreatureDefenseList{}` | `immune` |
| ConditionImmunities | `FDnd5eCreatureDefenseList{}` | `conditionImmune` |
| Description | `TArray<FDnd5eContentBlock>`, empty | Optional `entries` in reading order |
| Actions | `TArray<FDnd5eObjectAction>`, empty | Ordered `actionEntries` |
| ReprintSelectors | `TArray<FDnd5eRecordSelector>`, empty | Source-qualified `reprintedAs` targets |
| Token | `FDnd5eMediaReference{}` | Local token derived from `hasToken` or an explicit `token` selector |
| bCustomToken | `bool = false` | Authored `tokenCustom` |
| TokenCredit | `FString`, empty | Credit for the primary token |
| AlternateTokens | `TArray<FDnd5eMediaReference>`, empty | Local token paths derived from `altArt` |
| SupplementaryTextHint | `EDnd5eDataAvailability::Unknown` | Declared `hasFluff` |
| SupplementaryImagesHint | `EDnd5eDataAvailability::Unknown` | Declared `hasFluffImages` |
| bHasSupplementaryContent | `bool = false` | A supplementary record matched this exact ID |
| SupplementaryContent | `FDnd5eSupplementaryContent{}` | Attached entries and gallery images |
| PreservedFields | `TArray<FDnd5eOptionExtension>`, empty | Additional primary declarations with their JSON and locations |
| SourceRecordJson | `FString`, empty | Serialized primary row for inspection |

The defense lists use the [Bestiary](bestiary-model.md) representation. They retain source tokens, recognized gameplay tags, nested groups, notes and special descriptions. Each `FDnd5eObjectAbility` stores an `FGameplayTag Ability` (initially invalid) and `int32 Score = 0`. Imported scores range from 1 to 30. A missing score has no array entry.

### FDnd5eObjectStat

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| bHasValue | `bool = false` | Selects a fixed numeric statistic |
| Value | `int32 = 0` | Nonnegative AC or HP when the flag is true |
| Special | `TArray<FDnd5eInlineContent>`, empty | Alternative text with typed references and dice when the flag is false |

For a variable statistic, inspect `Special`. The object definition preserves any formula as authored, including links inside the text.

### FDnd5eObjectAction

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Name | `TArray<FDnd5eInlineContent>`, empty | Required action name |
| Description | `TArray<FDnd5eContentBlock>`, empty | Body of a named `entries` action |
| AttackMode | `FGameplayTag`, invalid | A structured weapon attack uses the shared Melee (`MW`) or Ranged (`RW`) attack mode |
| AttackEntries | `TArray<FDnd5eContentBlock>`, empty | Structured attack roll, range and targeting text |
| HitEntries | `TArray<FDnd5eContentBlock>`, empty | Separate hit result with damage annotations |

The `actions` wrapper supports one structured weapon attack. Its attack and hit arrays are both required. Named `entries` actions keep inline attacks, saves, lists and notes in `Description`.

## Reading and lookup

- `FDnd5eJsonObjectReader::ReadDocuments` in `Dnd5eJson` accepts `TArray<FDnd5eJsonDocument>` with a namespace, relative file path and JSON text per document. It reads `object` and `objectFluff` arrays in any document order.
- Construct and retain a `UDnd5eObjectCatalogObject`. Pass it to `UDnd5eJsonObjectLibrary::BuildCatalog` for in-memory documents or `LoadCatalog` for a local dataset root, namespace and supplementary setting.
- `FDnd5eJsonObjectReadResult` contains `Status` (initially `EDnd5eJsonReadStatus::NotAttempted`), `Records` (`TArray<FDnd5eObjectRecord>`), `Diagnostics` (`TArray<FDnd5eDiagnostic>`), `SupplementsAttached` and `UnmatchedSupplements`. Arrays start empty and both `int32` counters start at zero.
- `FDnd5eObjectCatalog::ReplaceRecords` validates the complete set before publication. Duplicate IDs, invalid statistics, incomplete attacks, invalid Content and unsafe token paths fail the load. Additional primary fields produce located preservation warnings. Primary inheritance and version requests fail explicitly.
- `Dnd5e::Objects::TryMakeId` combines the namespace, `Dnd5e.Category.Object` and normalized name and source. `QueryIds` filters by namespace and kind. An empty namespace includes every namespace and `Unspecified` includes every kind. `TryGetRecord` retrieves a copy by exact ID.
- `MatchSelector` and `ResolveReference` return `EDnd5eOptionMatchStatus`. Only `Matched` authorizes retrieval. `MissingSource` may provide candidate IDs. A conflicting selector and ID or an ID from another namespace yields `InvalidInput`. An absent qualified target yields `NoMatch` and another category yields `UnsupportedCategory`.
- `UDnd5eObjectLibrary::CollectObjectReferences` visits primary and supplementary Content, special statistics, defense text, action names and bodies, and reprints. Paths such as `/Actions/0/HitEntries/0` preserve location. Book, adventure and quick-reference links retain their own Content payloads.

### References to hazards

To look up a hazard from an object, load both catalogs under the same namespace. Pass a reference collected by `CollectObjectReferences` to the [trap and hazard catalog](traps-hazards.md#catalog-and-references) through `ResolveReference`. The catalog returns `Matched` for an exact publication and `MissingSource` for an omitted one. The Objects browser shows these external links as text.

## Shared artwork

A token selector can refer to an image belonging to another name and publication. Its relative path is `objects/tokens/<source>/<name>.webp`. Gallery images instead come from the supplementary rows. A pure `_copy` with a name and explicit source can reuse another supplement in the same namespace. The source can appear later or have no corresponding primary definition. The catalog retains provenance for the matched row and every source in its copy chain.

The reader rejects missing parents, cycles, chains over 32 links and copies with unsupported modifications. In the verified dataset, ten supplementary rows attach directly and one provides images for three of those rows. This shared source counts as one `UnmatchedSupplements` because its own ID has no primary record. All eleven rows contribute to the result.

The [automated checks](testing.md#objects) describe the local data and artwork verification. External records and images stay outside the plugin.
