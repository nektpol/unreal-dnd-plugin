# Content validation

`UDnd5eContentValidationLibrary::ValidateSpellContent(const FDnd5eSpell&)` is a static BlueprintCallable Core operation declared in [Dnd5eContentValidationLibrary.h](../Source/Dnd5e/Public/Content/Dnd5eContentValidationLibrary.h). It returns the shared [validation result and issue values](shared-models.md#fdnd5econtentvalidationresult). It reads no JSON/files, resolves no targets, evaluates no expressions, and does not modify the supplied spell.

## Result and locations

bValid is true only after the entire selected Content graph validates. Issues contain copied OwnerRecordId, ContentPath, and Diagnostic. ContentPath is a current-model location such as `/Description/0/Payload/Inlines/1/Payload/Value`. Diagnostic.RelativeFilePath and JsonPointer remain empty; model paths are not original source locations. The first structural/value error stops traversal and returns bValid=false. Opaque leaves with intact evidence are valid but yield an aggregate Warning; validity does not assert their rules are understood.

Description and HigherLevelDescription are always checked. SupplementaryContent.Entries/Images are checked only when bHasSupplementaryContent is true. All roots share a maximum depth of 64 (root wrapper depth zero) and 10,000 visited Content structs. Invalid limits fail rather than truncate. The validator does not validate every non-Content spell field or perform a catalog lookup.

`ValidateContent(Owner, Blocks)` provides the same bounded structural/value checks for a standalone `TArray<FDnd5eContentBlock>`, independent of the spell model. Its issue paths start at `/Content` and retain the supplied owner ID. Shared rule definition catalogs use this operation for their descriptions and other Content arrays. `ValidateSpellContent` retains its existing spell-specific paths and traversal. Neither operation resolves catalog references or interprets prose mechanics.

Choice blocks validate optional positive counts against the number of ordered options. Class/subclass feature qualifiers retain their parent and level requirements; a subclass selector additionally declares its owning class and optional class publication.

## Checks

| Family | Implemented checks |
| --- | --- |
| Wrappers | Known exact kind and exact nonempty payload type; parent/child tag matching is insufficient |
| Numbers/annotations | Active number kind, finite decimals, nonblank literal/formula evidence, exact role/value types, nonnegative integer DC, d20 sides=20, chance 0–100 and recursive outcomes |
| Scaling | Nonempty base expressions/increment and syntax, supported axis, positive sorted unique inputs; slot levels at most 9, psi inputs not given a universal spell-slot ceiling; base/input arrays individually at most 10,000 |
| References | Active selector category/name/source and class-feature qualifier/level, bounded separate navigation fragment; active target ID completeness; paired retained format/token evidence; no inferred target existence |
| Labels | All Display arrays use ordinary recursive inline checks, preserving nested-label compatibility |
| Lists/tables | Nonnegative list start, positive supplied column count, finite positive supplied weights, spans 1–4096, finite range ordering/nonnegative padding, rows no wider than declared columns; ragged rows accepted |
| Media | Active relative-path or basic HTTP(S)-locator policy, active thumbnail/dimensions; gallery/supplement image arrays contain Image or Unsupported wrappers |
| Destinations | Required document/topic/page identities, nonnegative supplied indices, nonempty ordered query clauses with field/source evidence; DSL values remain unevaluated |
| Fallbacks | Nonblank source format, Text/Json fragment kind, nonempty retained source fragment |

Tables permit at most 4096 columns, 10,000 rows across header/body, and 10,000 cells before recursive checks. Query clauses are bounded at 10,000. Inactive optional fields are ignored. Custom registered selector categories may be represented without a qualifier; class-feature qualifiers have their explicit shared contract. The validator checks stored formula/locator structure, not a complete dice language, network reachability, physical filesystem containment, or all D&D prose semantics.

## Catalog integration

BuildRequest.bValidateContent and LoadRequest.bValidateContent default false. When true, the builder validates candidates after supplementary joins and before atomic replacement. Result.ContentValidationIssues retains dedicated model issues even on a failed build, while ordinary Diagnostics receives a summary Error. Failure preserves the previous catalog; candidate records and unmatched supplementary rows are not exposed as a partial success. A successful result may carry opaque-content warnings.

These options are available through the existing native/Blueprint request operations. Editor settings currently expose primary/availability selection only and do not silently enable validation. See [automated verification](testing.md) for the tested synthetic and supplied-data boundaries.

## Class Content extensions

Validation recognizes Tooltip and PageLink inline payloads, and RecordReference blocks sharing the reference payload. Tooltip titles remain literal strings, while their Display arrays recurse normally. Source page links require a safe relative .html path and a separate bounded fragment; no external host is inferred.

DifficultyClass/AttackRoll annotations can carry an exact FDnd5eAbilityFormula instead of a numeric/DC or d20 value. Its base must be nonnegative and exactly one ability source must be active: explicit known Ability tags, or contextual spellcasting ability. Multiple explicit tags are alternatives. The validator checks structure without evaluating character statistics.

Choice options, tooltip/page-link displays and embedded reference blocks also participate in the bounded reference collector. The supplied class audit validates all description, level-table, lore/image, equipment and proficiency presentation Content and requires no opaque Content warnings from either walker.
