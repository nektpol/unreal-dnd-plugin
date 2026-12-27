# Traps and Hazards

A single catalog reads the trap and hazard arrays from the same publication files. Record IDs include a separate category for each array. A trap and a hazard can share a name and a publication without sharing artwork or lookup results. The plugin presents the rules. A consuming project decides when to activate a trap, advance an initiative count or apply damage.

## Editor browser

1. Open **Tools → Dnd5e → Creatures and Encounters → Traps and Hazards → Dataset Settings**.
2. Set **Dataset Root** to the directory containing `trapshazards.json`. Set **Dataset Namespace** to a stable name. The default is `local-traps-hazards`.
3. With **Include Supplementary** enabled, the reader also loads `fluff-trapshazards.json`. Set **Artwork Root** to the image pack's `img` directory, which contains both `traps/` and `hazards/`. Disable the supplementary option to load only the primary file.
4. Choose **Load traps and hazards**. A successful load replaces the editor catalog. A failed reload keeps the last successful catalog and selection. Settings persist per project and editor user.

| Page | Contents |
| --- | --- |
| Stat Block | Classification and per-tier threat, description, authored trap sections, durations, initiative, detection and any attached lore |
| Images | Gallery loaded on demand, with captions and credits when provided |
| References | Links with model paths, reprints, other publications and contributing file locations. A matched trap or hazard opens directly |
| Typed details | Read-only record copy with nested Content, provenance, source memberships and original primary JSON |

### Examples from the 2.39.0 dataset

- **Pits** in `DMG` has two links under **References**. Open either **Hidden Pit** or **Spiked Pit** in `XDMG`.
- **Sphere of Crushing Doom** in `XGE` includes an initiative note. **Path of Blades** also has constant elements. The complex trap descriptions keep the active, dynamic and constant elements separate.
- **Rolling Stone** in `XDMG` has two threat ratings and a conditional duration. Both ratings appear in source order.
- **Morbid Memory** in `VRGR` has a supplied haunt bonus of +0. The browser shows a passive Wisdom (Perception) threshold of 10. **Faceless Malice** in the same source also has artwork.
- **Green Slime** in `XDMG` has its own illustration. Select the publication shown in the row to distinguish it from the older version.

## Runtime model

The runtime types live in [Dnd5eTrapHazardRecord.h](../Source/Dnd5e/Public/TrapsHazards/Dnd5eTrapHazardRecord.h). All fields below are available to Blueprint.

### FDnd5eTrapHazardRecord

| Field | C++ type and default | Source and behavior |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader{}` | ID, display name, primary provenance, optional supplementary origin and declared source memberships |
| Identity | `FDnd5eRecordSelector{}` | Category, name and publication |
| Kind | `EDnd5eTrapHazardKind::Unspecified` | Maps `trapHazType` within the owning category |
| Ratings | `TArray<FDnd5eTrapHazardRating>`, empty | Ordered `rating` rows |
| Description | `TArray<FDnd5eContentBlock>`, empty | Required nonempty `entries` |
| Trigger | `TArray<FDnd5eContentBlock>`, empty | `trigger` |
| Durations | `TArray<FDnd5eDuration>`, empty | `duration` alternatives using [shared durations](shared-models.md#duration) |
| bHasHauntBonus | `bool = false` | Whether the row supplied `hauntBonus` |
| HauntBonus | `int32 = 0` | Signed bonus. The editor displays a detection threshold of 10 plus this value when present |
| Effect | `TArray<FDnd5eContentBlock>`, empty | `effect`, including authored attacks, dice and DCs |
| Initiative | `EDnd5eTrapInitiative::Unspecified` | Codes 1, 2 and 3 indicate count 10, count 20 and both counts in descending order |
| InitiativeNote | `TArray<FDnd5eInlineContent>`, empty | `initiativeNote` applies to the supplied initiative |
| ActiveElements | `TArray<FDnd5eContentBlock>`, empty | `eActive` |
| DynamicElements | `TArray<FDnd5eContentBlock>`, empty | `eDynamic` |
| ConstantElements | `TArray<FDnd5eContentBlock>`, empty | `eConstant` |
| Countermeasures | `TArray<FDnd5eContentBlock>`, empty | `countermeasures` |
| ReprintSelectors | `TArray<FDnd5eRecordSelector>`, empty | Each `reprintedAs` target names a publication within the same category |
| OtherSources | `TArray<FDnd5eRecordProvenance>`, empty | Additional citations from `otherSources` with optional pages |
| SupplementaryTextHint | `EDnd5eDataAvailability::Unknown` | Authored `hasFluff` hint |
| SupplementaryImagesHint | `EDnd5eDataAvailability::Unknown` | Authored `hasFluffImages` hint |
| bHasSupplementaryContent | `bool = false` | A supplement matched this record's full ID |
| SupplementaryContent | `FDnd5eSupplementaryContent{}` | Matched entries and images |
| PreservedFields | `TArray<FDnd5eOptionExtension>`, empty | Unknown primary fields with their original JSON and source locations |
| SourceRecordJson | `FString`, empty | Serialized primary row |

### Kinds and ratings

| Category | Source codes and corresponding kinds |
| --- | --- |
| `Dnd5e.Category.Trap` | `MECH` MechanicalTrap, `MAG` MagicalTrap, `SMPL` SimpleTrap, `CMPX` ComplexTrap, `HAUNT` HauntedTrap, `TRP` Trap |
| `Dnd5e.Category.Hazard` | `WTH` Weather, `ENV` EnvironmentalHazard, `WLD` WildernessHazard, `GEN` Generic, `EST` EldritchStorm, `HAZ` or omitted type Hazard |

`FDnd5eTrapHazardRating` stores `int32 Tier = 0` and `EDnd5eThreat Threat = EDnd5eThreat::Unspecified`. Each supplied rating requires a unique tier from 1 through 4 and a threat of Setback, Nuisance, Moderate, Dangerous or Deadly. The editor maps those tiers to levels 1–4, 5–10, 11–16 and 17–20. Unrated records leave the array empty.

The reader accepts instantaneous durations and special durations with a nonempty string condition. It reads a special condition into `FDnd5eDuration::Description` as Content so references remain accessible. Trap-specific fields on a hazard, an initiative note without an initiative, unknown duration types, primary inheritance and version requests fail the load with diagnostics.

## Catalog and references

- In C++, call `FDnd5eJsonTrapHazardReader::ReadDocuments` with a `TArray<FDnd5eJsonDocument>`. Each document supplies a namespace, relative path and JSON text. Primary arrays `trap` and `hazard` and supplementary arrays `trapFluff` and `hazardFluff` can appear in separate documents in either order.
- In Blueprint, construct and retain a `UDnd5eTrapHazardCatalogObject`. Use `UDnd5eJsonTrapHazardLibrary::BuildCatalog` for documents or `LoadCatalog` for files. Both publish only after validation. The native catalog is `FDnd5eTrapHazardCatalog`.
- `FDnd5eJsonTrapHazardReadResult` contains `Status` (initially `EDnd5eJsonReadStatus::NotAttempted`), `Records` (`TArray<FDnd5eTrapHazardRecord>`), `Diagnostics` (`TArray<FDnd5eDiagnostic>`), `SupplementsAttached` and `UnmatchedSupplements`. Arrays start empty and both `int32` counters start at zero.
- `QueryIds` accepts a namespace and a kind. An empty namespace includes all namespaces and `Unspecified` includes every kind. `TryGetRecord` returns a copy. `ReplaceRecords` validates the complete set and rejects duplicate IDs.
- The shared Content reader recognizes `{@trap ...}` and `{@hazard ...}`. `Dnd5e::TrapsHazards::TryMakeId` requires a category, namespace, name and explicit source. Use the same namespace when importing related [Objects](objects.md) and hazards if you intend to resolve references between the two catalogs.
- `MatchSelector` and `ResolveReference` authorize retrieval only on `Matched`. An omitted source returns `MissingSource` with candidates restricted to the same category and namespace. Unavailable qualified records return `NoMatch`. Conflicting IDs and selectors return `InvalidInput`. Other domains return `UnsupportedCategory`.
- `UDnd5eTrapHazardLibrary::CollectTrapHazardReferences` visits description, trap sections, initiative note, duration conditions, supplementary Content and reprints. Paths such as `/Durations/0/Description/0` identify the field containing the reference.

## Blueprint example

To list complex traps in a host project, connect these nodes in execution order.

1. Use **Construct Object from Class** with `UDnd5eTrapHazardCatalogObject`. Keep the result in a variable so the catalog stays alive.
2. Call **Load Catalog** from `UDnd5eJsonTrapHazardLibrary` with that variable, the data directory, your namespace and **Include Supplementary**. The runtime loader takes these arguments directly. It does not read Editor Preferences.
3. Break the returned `FDnd5eJsonTrapHazardReadResult`. Continue only when **Status** is **Success**. If it failed, inspect **Diagnostics**. The catalog may still contain the previous successful data.
4. Call **Query Ids** on the same variable with the same namespace and **Kind** set to **Complex Trap**. The complete 2.39.0 dataset returns four IDs.
5. For each ID call **Try Get Record**. On a true return value, break the record to access **Header → Display Name**, **Initiative**, **Active Elements**, **Dynamic Elements** and **Countermeasures**.

See [automated verification](testing.md#traps-and-hazards) for the local data audit. The plugin contains no dataset files or artwork.
