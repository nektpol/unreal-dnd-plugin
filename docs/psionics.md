# Psionics

The Psionics catalog reads talents and disciplines from `psionics.json`. It exposes the published descriptions, psychic focus, available modes, psi costs and concentration times to Blueprint and C++. Choosing a mode, spending points and maintaining concentration belong to the consuming project.

## Editor browser

1. Open **Tools → Dnd5e → Characters → Psionics → Open Browser** and choose **Dataset settings**.
2. Set **Dataset Root** to the directory containing `psionics.json`. Keep a stable **Dataset Namespace** such as `local-psionics`. The settings are local to the editor user and project.
3. Choose **Load psionics** and select a record. Loading is explicit. A failed reload keeps the last successful catalog and selection.

**Overview** shows the publication, kind and description. A discipline also shows its order, psychic focus and modes in source order. Each mode displays its declared cost and concentration time. Indented submodes have their own rules and costs. Selecting a talent clears all discipline sections.

**References** lists the category, name, publication when supplied, and the path of each reference. An exact link to another loaded psionic opens that record. **Typed details** shows a read-only copy of the complete record, including dice progressions and source evidence.

## Runtime types

The definitions are in `Psionics/Dnd5ePsionic.h` in the `Dnd5e` module. `EDnd5ePsionicKind` distinguishes `Discipline` (source `D`) and `Talent` (source `T`). `Unspecified` is the default and selects both kinds in a query. An imported record must have a concrete kind.

### FDnd5ePsionic

| Field | C++ type and default | Source and behavior |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader{}` | ID, display name, source, optional page, file and JSON pointer |
| Identity | `FDnd5eRecordSelector{}` | Psionic category, name and explicit publication |
| Kind | `EDnd5ePsionicKind::Unspecified` | Required `type` code |
| Order | `FString`, empty | Discipline order as supplied |
| Description | `TArray<FDnd5eContentBlock>`, empty | Required nonempty `entries` in authored order |
| Focus | `TArray<FDnd5eContentBlock>`, empty | Discipline `focus` text converted to a paragraph with inline markup |
| Modes | `TArray<FDnd5ePsionicMode>`, empty | Ordered discipline modes |
| PreservedFields | `TArray<FDnd5eOptionExtension>`, empty | Additional primary declarations with their JSON and locations |
| SourceRecordJson | `FString`, empty | Serialized source row for inspection |

Talents omit `order`, `focus` and `modes`. Disciplines require all three. New order names remain readable without code changes.

### FDnd5ePsionicMode and FDnd5ePsionicEffect

A mode contains an `Effect` of type `FDnd5ePsionicEffect{}` and `Submodes` of type `TArray<FDnd5ePsionicEffect>`, initially empty. This preserves a parent description followed by its alternatives. The same effect type describes each alternative.

| Effect field | C++ type and default | Source and behavior |
| --- | --- | --- |
| Name | `FString`, empty | Required mode or submode name |
| bHasCost | `bool = false` | Whether this effect declares a cost |
| MinCost | `int32 = 0` | Minimum positive psi cost when active |
| MaxCost | `int32 = 0` | Maximum psi cost, at least the minimum |
| bRequiresConcentration | `bool = false` | Whether `concentration` was declared |
| ConcentrationDuration | `FDnd5eTimeSpan{}` | Positive whole duration in rounds (`rnd`), minutes (`min`) or hours (`hr`) |
| Description | `TArray<FDnd5eContentBlock>`, empty | Ordered effect entries, including tables |

Equal cost endpoints indicate a fixed cost. Only a parent with alternatives may omit its cost. Check `bHasCost` before reading the endpoints. A parent without a cost makes no statement about the price of any alternative.

The [shared Content model](shared-models.md) handles formatting, tables and inline annotations. For scaled dice or damage, extract `FDnd5eScaledRoll` with `UDnd5eContentLibrary::TryGetAnnotationScaledRoll`. The `Dnd5e::Scaling::Input::PsiPoints` tag identifies progression by psi points. The roll progression and the mode cost are independent declarations.

## Reading and lookup

- `FDnd5eJsonPsionicReader::ReadDocuments` in `Dnd5eJson` accepts `TArray<FDnd5eJsonDocument>`. Supply a namespace, relative file path and JSON text with a `psionic` array for each document. The file loader reads only `psionics.json`.
- Construct and retain a `UDnd5ePsionicCatalogObject`. Pass it to `UDnd5eJsonPsionicLibrary::BuildCatalog` for in-memory documents or `LoadCatalog` for a local dataset root and namespace. Check `Status` before using the result.
- `FDnd5eJsonPsionicReadResult` contains `Status` (initially `EDnd5eJsonReadStatus::NotAttempted`), `Records` (`TArray<FDnd5ePsionic>`) and `Diagnostics` (`TArray<FDnd5eDiagnostic>`). Both arrays start empty.
- `FDnd5ePsionicCatalog::ReplaceRecords` validates the complete set before publication. Duplicate IDs, malformed costs or durations, missing required data and invalid Content fail the load. Unrecognized primary fields produce preservation warnings. Unsupported inheritance and unknown mode fields fail explicitly.
- `QueryIds` filters by namespace and kind. An empty namespace includes every namespace. `TryGetRecord` retrieves a copy by exact ID. `Dnd5e::Psionics::TryMakeId` uses the namespace, `Dnd5e.Category.Psionic` and a normalized name and publication.
- `MatchSelector` and `ResolveReference` use `EDnd5eOptionMatchStatus`. Only `Matched` indicates success. A missing publication yields `MissingSource` with possible same-name candidates. Inconsistent IDs and selectors yield `InvalidInput`. Other categories yield `UnsupportedCategory`.
- `UDnd5ePsionicLibrary::CollectPsionicReferences` traverses the description, focus, effects and submodes. Paths such as `/Modes/1/Submodes/0/Description/0` preserve the original positions. Supply the corresponding catalog and an explicit publication policy to look up targets outside Psionics.

The [automated checks](testing.md#psionics) cover synthetic records and the user-supplied local dataset. No external records are bundled with the plugin.
