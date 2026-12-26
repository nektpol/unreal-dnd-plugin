# Volume heading and content markup remediation

Follow-up to the [5etools 2.39.0 dataset audit](README.md), measured on 26 December 2026 against the same local dataset.

## Table of contents

The Unreal snapshot loaded **67 books**, **102 adventures**, and **1,224 chapters**. Of the original 96 unlocated headings, **61 now have destinations**. The snapshot resolves **15,106 of 15,141 headings**. It still finds all **68,564 existing source anchors** and follows all **28,321 audited document and area links**. The update adds navigation destinations for index entries.

| Verified evidence | Recovered headings |
| --- | ---: |
| Publication redirect in a chapter consisting of a single linked note | 30 |
| Heading differs only in punctuation or typography | 13 |
| Passage begins with the explicit named record reference | 7 |
| Map title includes a recognized caption suffix | 6 |
| Explicit alphabetical range reaches its first creature stat block | 2 |
| Index label is the unique title of another chapter in the same publication | 2 |
| Class-prefixed label points to its named class statblock wrapper | 1 |

The 30 redirected headings belong to the standalone adventure linked by the book's chapter. The other cross-chapter destinations point at corresponding chapter titles in the same publication. The remaining **35 headings** lack a verified destination. They include 17 old grouping labels, 3 headings internal to an external class statblock, 3 headings whose printed levels differ from the supplied edition, and one absent alphabetic bucket. The editor keeps these labels visible with navigation disabled.

[Outcome for each original heading](volume-heading-recovery.tsv)

## Markup

The local corpus scan extracted **261,935 inline token occurrences** from all 519 JSON files, including ancillary source files. A temporary Unreal audit ran the actual passage reader on the **43,963 distinct source tokens** and weighted results by their occurrence counts. Nested tokens were also measured individually. Literal fallbacks fell from **1,171 to 7**.

- The reader now handles ordinary and uppercase-prefixed area links, comic formatting, recipe unit labels, strike and underline markup, code and keyboard styles, source hex colors and variable names, ability scores and saving throws, coin flips, automatic dice markup, and short subclass selectors.
- The seven preserved literals are four standalone legendary-group references, two upstream loader commands, and one documentation example that uses a placeholder in place of an ability. The four legendary-group references remain available as source markup without a standalone legendary-group catalog destination.
- Shared block tests also cover galleries, wrappers, inline blocks, ordered flow chart entries and generic ability expressions. The inline token measurement does not count these body objects. Existing volume data retains map geometry and other layout hints. The plain preview displays text and link labels, while the models retain the source formatting and navigation data.

[Native parser outcomes by markup kind](markup-recovery.tsv)

The snapshot writes heading positions and destinations to `Saved/Automation/VolumeAudit`. The corpus audit used the original supplied strings and saved only counts and source locations here. It tested the native parser separately from the editor tests for display and navigation.
