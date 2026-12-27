# Cults and boons

Each record describes a cult or a boon in one publication. The two kinds share a catalog and retain distinct identities. This reader covers the `cult` and `boon` arrays in `cultsboons.json`. [Rewards](rewards.md) and feats have their own catalogs, even when their names include “boon”.

## Editor browser

Open **Tools → Dnd5e → Creatures and Encounters → Cults and Boons → Dataset Settings**. Set **Dataset Root** to the directory containing `cultsboons.json` and supply a **Dataset Namespace**. Return to the browser and choose **Load cults and boons**. The editor keeps these settings per project and user. A failed reload leaves the last successful catalog available.

| Page | What to look for |
| --- | --- |
| Overview | Classification and kind, followed by any goal, typical cultists, ability score adjustment, signature spells and the structured description |
| References | Reprints, earlier printings, references from the text, additional citations and the location of the original record |
| Typed details | A copy of the selected record, including the original reprint tag and UID, the effective target and serialized source row |

The data has no artwork fields. These three pages require only the JSON file. To compare publications, open **Demonic Boon of Baphomet** from MTF. Under **References**, follow **Reprinted as Cult of Baphomet** to MPMM. **Earlier printings** takes you back.

## Runtime model

The headers live under `CultsBoons/` and `Catalog/CultsBoons/` in the Dnd5e module. `EDnd5eCultBoonKind` contains `Unspecified`, `Cult` and `Boon`. Use `Unspecified` to query both kinds. A published record always has a concrete kind.

### FDnd5eCultBoonRecord

| Field | C++ type and default | Source and meaning |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader{}` | ID, display name, publication, page, memberships, source file and JSON pointer |
| Identity | `FDnd5eRecordSelector{}` | Category, name and explicit source |
| Kind | `EDnd5eCultBoonKind::Unspecified` | Determined by the containing array |
| Classification | `FString{}` | Required `type`, such as Demonic or Diabolical |
| Goal | `TArray<FDnd5eInlineContent>{}` | Cult-only `goal.entry` |
| TypicalCultists | `TArray<FDnd5eInlineContent>{}` | Cult-only `cultists.entry` with creature selectors and display labels |
| AbilityAdjustment | `TArray<FDnd5eInlineContent>{}` | Boon-only `abilityEntry` with the original choices, limits and penalties |
| SignatureSpells | `TArray<FDnd5eInlineContent>{}` | `signatureSpells.entry` with typed spell references and their surrounding level labels in source order |
| Description | `TArray<FDnd5eContentBlock>{}` | Required nonempty `entries` using [shared Content](shared-models.md) |
| Reprints | `TArray<FDnd5eCultBoonReprint>{}` | Each `reprintedAs` target in order |
| OtherSources | `TArray<FDnd5eRecordProvenance>{}` | Additional citations from `otherSources` |
| PreservedFields | `TArray<FDnd5eOptionExtension>{}` | Unknown top-level fields, their source locations and JSON |
| SourceRecordJson | `FString{}` | Serialized input row |

Ability adjustments and spell levels are authored descriptions. A consuming project decides how to apply changes or grant spells. The importer keeps missing fields empty.

## Reprints

| FDnd5eCultBoonReprint field | C++ type and default | Meaning |
| --- | --- | --- |
| SourceTag | `FString{}` | Original object tag, empty for a string UID |
| SourceUid | `FString{}` | Original source-qualified `name\|source` |
| Target | `FDnd5eRecordSelector{}` | Selector used by the catalog and browser |

A string UID inherits the owner's category. For an object with `tag` and `uid`, the reader checks the named category first, after reading all documents. In 2.39.0 nine reprints tagged `boon` lead to records in the `cult` array. If the named boon is absent and an exact cult exists in the same dataset namespace and publication, the reader selects that cult and emits an informational `Dnd5e.CultsBoons.ReprintCategory` diagnostic at the original tag. The original UID and tag remain visible.

An exact boon takes precedence. If neither target exists, the authored selector stays available for inspection. Ordinary `@cult` and `@boon` references always use their own category. An omitted publication returns `MissingSource` even with a single candidate.

## Loading and lookup

1. Construct a `UDnd5eCultBoonCatalogObject`. Use `UDnd5eJsonCultBoonLibrary::LoadCatalog(Catalog, DatasetRoot, DatasetNamespace)` for a directory or `BuildCatalog(Catalog, Documents)` for in-memory documents. C++ callers can use `FDnd5eJsonCultBoonReader::ReadDocuments` directly.
2. Check `FDnd5eJsonCultBoonReadResult::Status` for `EDnd5eJsonReadStatus::Success`. The result also contains `TArray<FDnd5eCultBoonRecord> Records` and `TArray<FDnd5eDiagnostic> Diagnostics`. A failure returns no partial records.
3. Call `QueryIds(Namespace, Kind)`, then `TryGetRecord(Id, Out)`. An empty query namespace includes every dataset. The ID uses the dataset namespace and category together with a normalized key beginning with `dnd5e:cult:v1:` or `dnd5e:boon:v1:`.
4. Call `UDnd5eCultBoonLibrary::CollectCultBoonReferences` to retrieve references with paths to their fields. Pass cult and boon selectors to `MatchSelector`, or complete references to `ResolveReference`. Require `Matched` before using a result. Route other categories to their own catalogs.
5. Call `FindPriorPrintings(Id)` for the direct incoming reprints in the loaded set. Each referring record appears once.

`FDnd5eCultBoonCatalog::ReplaceRecords` validates the complete set before replacing either index. Duplicate identities, contradictory fields, self-reprints and malformed Content fail validation. The reader also rejects unsupported `_copy` and `_versions` directives. Unknown top-level declarations produce a warning and remain accessible in `PreservedFields`.

See [automated coverage](testing.md#cults-and-boons) for the local dataset checks.
