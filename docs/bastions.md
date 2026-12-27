# Bastions

Each facility is a published definition. The catalog exposes the available spaces, staffing, orders, prerequisites and descriptions. A project can use these declarations to build its own Bastion. Assigning hirelings, issuing orders and applying rewards remain project decisions.

## Open the browser

1. Choose **Tools → Dnd5e → Characters → Bastions → Dataset Settings**.
2. Set **Dataset Root** to the directory containing `bastions.json`. Use a stable **Dataset Namespace** such as `local-bastions`.
3. **Include Supplementary** also selects `fluff-bastions.json`. Set **Artwork Root** to the local image pack's `img` directory. For a primary-only load, disable **Include Supplementary**.
4. Enable **Load Rewards** to inspect linked [Rewards](rewards.md). **Reward Dataset Root** defaults to the facility directory when empty. This load uses the same namespace and supplementary setting and expects `rewards.json` plus `fluff-rewards.json` when supplements are enabled.
5. Choose **Load bastions**. Settings persist per project and editor user. The editor publishes all selected catalogs together. If any selected input fails, the previous selection remains available.

| Page | What to look for |
| --- | --- |
| Overview | Publication, kind, level, requirements, space alternatives, staffing, orders and rules text |
| Rewards | One preview per matched reward, including its type, publication, description and spell grants. Unmatched links retain their name and source status |
| Lore | Attached text or an indication when the selected facility advertises optional lore |
| Images | Local artwork decoded on demand |
| References | Located occurrences and source files. Select an exact facility link to inspect its target |
| Typed details | Read-only record with structured Content, original declarations and provenance |

A facility can have artwork without separate lore. The primary rules text always appears on **Overview**. To see the reverse links, enable **Load Facilities** in the Reward Browser settings and reload rewards. Each browser owns its selection of catalogs.

## Runtime model

`Bastions/Dnd5eFacility.h` in the `Dnd5e` module defines the Blueprint types. A basic facility requires a space and description. A special facility additionally requires a level from 1 through 20, staffing and at least one order.

### FDnd5eFacility

| Field | C++ type and default | Source and behavior |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader{}` | Record ID, display name and ordered primary and supplementary provenance |
| Identity | `FDnd5eRecordSelector{}` | Facility category, name and explicit publication |
| Kind | `EDnd5eFacilityKind::Unspecified` | `facilityType` selects `Basic` or `Special` |
| Level | `int32 = 0` | Required for special facilities. Basic facilities leave this at zero |
| Spaces | `TArray<EDnd5eFacilitySpace>`, empty | Ordered, distinct `space` options from Cramped, Roomy and Vast |
| Hirelings | `TArray<FDnd5eFacilityStaffing>`, empty | Shared or space-specific staffing |
| Orders | `TArray<EDnd5eFacilityOrder>`, empty | Ordered, distinct options from Craft, Empower, Harvest, Recruit, Research and Trade |
| Prerequisites | `TArray<FDnd5eOptionPrerequisite>`, empty | Shared [prerequisite alternatives](character-options.md#prerequisites) |
| Description | `TArray<FDnd5eContentBlock>`, empty | Required nonempty `entries` in authored order |
| SupplementaryTextHint | `EDnd5eDataAvailability::Unknown` | Declared `hasFluff` |
| SupplementaryImagesHint | `EDnd5eDataAvailability::Unknown` | Declared `hasFluffImages` |
| bHasSupplementaryContent | `bool = false` | A supplementary row matched this exact ID |
| SupplementaryContent | `FDnd5eSupplementaryContent{}` | Attached entries and image descriptors |
| PreservedFields | `TArray<FDnd5eOptionExtension>`, empty | Unrecognized primary declarations, source JSON and locations |
| SourceRecordJson | `FString`, empty | Serialized primary row for inspection |

Basic facilities omit level, staffing, orders and prerequisites. Special facilities can have several alternative prerequisite groups. Within a group all terms apply together. Membership and focus terms keep their named choices. An unrestricted focus or skill uses an explicit flag. A summarized condition retains both its short label and full text.

### FDnd5eFacilityStaffing

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Space | `EDnd5eFacilitySpace::Unspecified` | An unspecified count applies to every offered space |
| Kind | `EDnd5eHirelingCountKind::Unspecified` | `Exact` for `exact`, `Minimum` for `min` alone or `Range` for `min` with `max` |
| Count | `int32 = 0` | Positive exact count or lower bound |
| Maximum | `int32 = 0` | Inclusive upper bound for a range, otherwise zero |

Use a single count with no space, or supply exactly one count per offered space. A minimum of two displays as **2+**. A range from two to four displays as **2-4**. The browser labels each space-specific count with its space.

## Read and publish

- `FDnd5eJsonFacilityReader::ReadDocuments` in `Dnd5eJson` accepts `TArray<FDnd5eJsonDocument>` with a namespace, relative file path and JSON text per document. It reads `facility` and `facilityFluff` arrays in any document order. Supplement joins use the complete ID.
- Construct and retain a `UDnd5eFacilityCatalogObject`. Pass it to `UDnd5eJsonFacilityLibrary::BuildCatalog` for in-memory documents or `LoadCatalog` for local files. Check `Status` before using a result.
- `FDnd5eJsonFacilityReadResult` has `Status` (initially `EDnd5eJsonReadStatus::NotAttempted`), `Records` (`TArray<FDnd5eFacility>`), `Diagnostics` (`TArray<FDnd5eDiagnostic>`), `SupplementsAttached` and `UnmatchedSupplements`. Arrays start empty and both `int32` counters start at zero.
- `FDnd5eFacilityCatalog::ReplaceRecords` validates a complete set before publication. Duplicate IDs, invalid staffing or prerequisites and malformed Content fail the load. The reader rejects duplicate supplements, `_copy` and `_versions`. Additional primary fields produce located preservation warnings.

## Identity and references

`Dnd5e::Bastions::TryMakeId` combines the namespace, `Dnd5e.Category.Facility` and a normalized name and publication. `QueryIds` filters by namespace and kind. An empty namespace includes all namespaces and `Unspecified` includes both kinds. `TryGetRecord` retrieves a copy by exact ID.

`MatchSelector` and `ResolveReference` return `EDnd5eOptionMatchStatus`. Only `Matched` authorizes retrieval. `MissingSource` may return same-name candidates, even a single candidate. A contradictory ID and selector or an ID in a different namespace yields `InvalidInput`. An absent qualified target yields `NoMatch` and another category yields `UnsupportedCategory`.

`UDnd5eFacilityLibrary::CollectFacilityReferences` walks the description, supplementary Content and prerequisites. Named skills retain their paths and omitted source. A collection failure clears partial output. Route reward targets to the reward catalog in the same namespace. The reverse route uses the facility selectors in `FDnd5eReward::Facilities`.

See [automated checks](testing.md#bastions) for the local data audit. The plugin ships without external records or artwork.
