# Rewards

Rewards describe benefits, drawbacks and other gifts in the supplied reference data. The plugin reads their declarations, displays them and exposes their references. Character ownership, spending charges and applying effects stay with the consuming project.

The [Deities browser](deities.md#editor-browser) can also load primary reward definitions in its own namespace. Its References page displays the linked piety benefits and their spell grants.

## Open the browser

1. Open **Tools → Dnd5e → Characters → Rewards → Open Browser** and choose **Dataset settings**.
2. Set **Dataset Root** to the directory containing `rewards.json`. Set a stable **Dataset Namespace** such as `local-rewards`.
3. **Include Supplementary** also reads `fluff-rewards.json`. Turn it off for a primary-only directory. **Artwork Root** selects a local image directory for supplied images.
4. Enable **Load Character Options** to expand reprints published as feats. An empty **Option Dataset Root** uses the reward directory. The [option loader](character-options.md) uses the same namespace and supplementary setting.
5. Enable **Load Facilities** to expand related [Bastions](bastions.md) in the overview. An empty **Facility Dataset Root** uses the reward directory. The facility loader shares the reward namespace and supplementary setting.
6. Choose **Load rewards**. Loading is explicit. Settings persist per project and user. A failed reload keeps the last successful selection of catalogs available.

**Overview** shows the reward type, supplied rarity, description, inline object statistics, facility links, reprints and additional citations. Select a matched reward reprint to open that publication. Expand a matched feat to inspect its definition. A missing definition leaves its target visible.

**Spell grants** lists the separate spell declarations with their usage, ability and casting information. **Lore** and **Images** show supplementary material when supplied. **References** shows reference paths and source locations. **Typed details** exposes a read-only copy of the selected record.

## Runtime model

`FDnd5eReward` is a Blueprint value in `Rewards/Dnd5eReward.h` in the `Dnd5e` module. Type and rarity preserve the dataset's labels. Both remain open to new spellings.

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader{}` | Record ID, display name and ordered primary and supplementary provenance |
| Identity | `FDnd5eRecordSelector{}` | Reward category, name and explicit source |
| RewardType | `FString`, empty | Required `type` label |
| Rarity | `FString`, empty | Optional authored rarity |
| Description | `TArray<FDnd5eContentBlock>`, empty | Ordered `entries`, including embedded object stat blocks |
| AdditionalSpells | `TArray<FDnd5eSpellGrantSet>`, empty | Shared grant groups with spell selectors, cast levels, choices and usage |
| Facilities | `TArray<FDnd5eRecordSelector>`, empty | Ordered `seeAlsoFacility` references with the Facility category |
| ReprintSelectors | `TArray<FDnd5eRecordSelector>`, empty | Reward or feat targets from `reprintedAs` |
| OtherSources | `TArray<FDnd5eRecordProvenance>`, empty | Other publication citations |
| bHasSupplementaryContent | `bool = false` | A supplementary record matched this exact ID |
| SupplementaryContent | `FDnd5eSupplementaryContent{}` | Attached entries and local image descriptors |
| PreservedFields | `TArray<FDnd5eOptionExtension>`, empty | Unrecognized declarations with their JSON and locations |
| SourceRecordJson | `FString`, empty | Serialized primary row for inspection |

Use `UDnd5eContentLibrary::TryGetInlineObject` to extract an embedded object from its original position in the description. [Shared models](shared-models.md#inline-object-stat-blocks) describes the payload. An embedded object belongs to its containing reward and has no independent catalog ID. See [Objects](objects.md) for standalone definitions.

## Read and publish

- `FDnd5eJsonRewardReader::ReadDocuments` in `Dnd5eJson` reads `TArray<FDnd5eJsonDocument>` with a namespace and relative path for each document. Supply `reward`, `rewardFluff` or both. Supplementary rows join by ID regardless of input order.
- In Blueprint, construct a `UDnd5eRewardCatalogObject` and keep the object reference. Use `UDnd5eJsonRewardLibrary::BuildCatalog` for supplied documents or `LoadCatalog` for the local files. Check `Status` before using the new result.
- `FDnd5eJsonRewardReadResult` returns `Status` (initially `NotAttempted`), `Records` (`TArray<FDnd5eReward>`), `Diagnostics` (`TArray<FDnd5eDiagnostic>`), and the `int32` counters `SupplementsAttached` and `UnmatchedSupplements`. Both arrays start empty and counters start at zero.
- `FDnd5eRewardCatalog::ReplaceRecords` validates a complete replacement before publishing it. Duplicate record IDs, malformed grants and invalid links fail the load. Duplicate supplements fail the reader. Unknown primary fields produce located preservation warnings. Unsupported inheritance requests (`_copy` and `_versions`) fail explicitly.

## Lookups and references

`Dnd5e::Rewards::TryMakeId` combines a dataset namespace, `Dnd5e.Category.Reward` and an escaped, normalized name and source key. Equal names from different publications stay distinct. `QueryIds` accepts namespace and reward type filters. An empty filter admits every value for that field. Use `TryGetRecord` to retrieve a copy by exact ID.

`MatchSelector` and `ResolveReference` return `EDnd5eOptionMatchStatus`. Only `Matched` authorizes retrieval. `MissingSource` can return candidate IDs, even a single candidate. A contradictory ID and selector produce `InvalidInput`. Another category gives `UnsupportedCategory` and an absent qualified target gives `NoMatch`.

`UDnd5eRewardLibrary::CollectRewardReferences` collects located occurrences from primary and supplementary Content, named spells, reprints and facilities. A failure clears partial output. A reference occurrence describes the source declaration whether or not a target catalog is loaded. Route feat targets to the option catalog. Source-qualified `seeAlsoFacility` references carry exact IDs. Use `UDnd5eFacilityCatalogObject::ResolveReference` in the same namespace to look up the facility. Omitted spell publications stay omitted.

## Verified local data

The inspected 2.39.0 data contains 278 rewards across nine types. Its 89 spell-grant sets contain 113 named spell selections, including 18 explicit cast levels. Of the 25 reprints, 14 target rewards and 11 target feats. The data also includes three embedded objects and 30 links from 29 rewards to 12 facilities. All 30 pairs have matching links in the facility descriptions. The supplementary array is empty, so this snapshot supplies no separate lore or images.

[Automated tests](testing.md#rewards) describe the reproducible local check. The plugin ships without the source dataset.
