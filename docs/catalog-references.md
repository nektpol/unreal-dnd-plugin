# Resolving catalog references

Shared JSON content emits a typed selector with a reference's authored publication, display text and fragment. Explicit item and creature selectors now also receive the same candidate ID used by their catalog readers. A candidate ID can point to a record from a publication the caller has not loaded. Item definition reprints use the appropriate type, property or mastery identity when the source provides a key and publication.

Use `FDnd5eJsonReferenceIndex` on a set of related catalogs when resolving references against records that are actually loaded. Pass each target's `FDnd5eRecordHeader` to `Add`, then pass the owner dataset namespace and the collected `FDnd5eReferenceContent` to `Resolve`. Rebuild the index when the catalog membership changes. `Matched` returns the concrete ID to use with the catalog's own retrieval API. An ID is cleared on all other outcomes.

| Outcome | Meaning |
| --- | --- |
| `Matched` | A canonical ID was present or a source-qualified name or alias matched one record |
| `MissingSource` | The selector omitted a publication and the selected lookup policy could not supply one |
| `TargetNotFound` | The matching record was absent from the supplied index |
| `Ambiguous` | More than one loaded record matched the applicable name or alias |
| `InvalidReference` | The input lacked a usable identity |

The lookup first checks the canonical ID, then checks names within the same namespace, category and publication where the selector has no composite qualifier. Case differences in ordinary names and source identifiers are accepted during that name check. The stored ID retains the catalog's exact spelling. A primary name takes precedence over an alias. An item reference may reach a named item group if no item matches the authored name or alias. Generated variants can resolve through their actual loaded header. Feature levels, parent classes, subclass identities, card sets and deity pantheons participate in canonical matching.

The default mode requires the supplied publication. The optional fourth argument to `Resolve` enables 5etools defaults for references with the 5etools source format. For example, an unqualified spell uses `PHB`, an item uses `DMG` and a creature uses `MM`. Class feature defaults follow the class publication and subclass feature defaults follow the subclass publication. A missing default target stays missing even when another edition contains an identically named record. The original source and qualifier flags, display and fragment remain in the reference payload.

Book and adventure destinations, map areas and generated website links use their own navigation data. Copy and inheritance opcodes continue to be resolved by their domain readers.

[Native reference index](../Source/Dnd5eJson/Public/Readers/Dnd5eJsonReferenceIndex.h)
