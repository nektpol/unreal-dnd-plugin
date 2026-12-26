# Cross-catalog reference audit

Follow-up to the [5etools 2.39.0 coverage audit](README.md) and its reader remediation. The input inventory is the same 520 files under `data/`. The source survey examined all 519 JSON files, including extracted companion data and Foundry or website inputs. It indexes source rows across spells, items, item definitions, Bestiary, classes, origins, shared rules, options, tables, loot, encounters, other record catalogs and volume indexes.

## Source survey

| Outcome | Occurrences in import inputs |
| --- | ---: |
| Explicit target present | 77,455 |
| Target present after applying a source-format default | 73,393 |
| Explicit target absent | 333 |
| Default target absent | 489 |
| Name matches a generic variant template alone | 769 |
| Ambiguous target | 48 |
| Source omitted with no applicable default | 29 |
| Structural selector with specialized identity | 412 |
| Book or adventure present in the volume index | 6,935 |
| Area ID present in its owning volume file | 22,743 |
| Area requires navigation verification | 1,173 |
| External or specialized navigation | 3,105 |

These 186,884 occurrences include nested tagged links, supported structured item selectors, copy and reprint fields, and document destinations. The 1,855 occurrences from other source files are grouped separately. The source survey matches ordinary names, declared aliases, definition abbreviations and qualified keys for class features, subclasses, cards and deities. It uses the supplied renderer defaults and parent-publication rules for class features. Compound subrace names follow the origin reader's assembly rule.

A positive source match is evidence that the identity is available in this snapshot. Native catalog membership depends on the loaded roots, variant generation, edition filters and specialized record assembly. The source scan leaves affected cross-catalog edges visible in the outcome tables so those requirements can be checked in the appropriate loader. Book and adventure results check the volume ID. The volume snapshot tests cover chapter and map navigation independently.

- [Reference outcomes for every source file](reference-outcomes-by-file.tsv)
- [Outcomes by origin family and reference kind](reference-outcomes-by-family.tsv)

## Resolution changes

- Explicit item and creature references now construct catalog IDs in the shared content reader. The source scan found supplied targets for 13,463 explicit item links and 33,862 explicit creature links from import inputs.
- Explicit reprints on item definitions now carry a category-qualified candidate target while preserving the original reprint declaration.
- The [reference index](../../catalog-references.md) confirms results against loaded headers and handles case variants, unique qualified aliases, named item groups and a caller-selected 5etools default policy. It keeps missing and ambiguous results distinct. The data still omits a publication wherever the original markup omitted it.

The external primary item load still published 2,861 records and 102 definitions. Its unresolved-reference diagnostics fell from 3,870 to 2,791. Both runs reported 4,293 preserved-metadata diagnostics and zero content fallbacks. These are diagnostics emitted during that loader test, counted separately from the source survey.

## Remaining categories

- The largest unresolved item group needs specific-variant generation or publication coverage. Source template matches are counted separately from loaded specific items. A caller can add generated headers to the reference index as they become available.
- Source records can still omit publications or point to records absent in particular editions. The runtime index stays within the requested dataset namespace and publication. Bestiary templates and other domain-specific copy operations use their existing loaders.
- The audit retains generated site destinations, chapter anchors and external links as navigation work. An unmatched area in the source scan can still resolve through the volume navigation catalog.
