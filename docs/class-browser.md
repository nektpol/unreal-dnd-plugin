# Class editor browser

The editor browser inspects locally imported classes and subclasses through the existing class catalog. It keeps publication-qualified identities, so a subclass for one class publication is not attached to another edition with the same class name. It does not modify imported records.

## Load the dataset

1. Open **Tools → Dnd5e → Characters → Classes → Dataset Settings**.
2. Set **Dataset Root** to the local `data/class` directory containing `index.json` and its indexed JSON files.
3. Set **Dataset Namespace** to a stable collection name, such as `local-classes`.
4. Leave **Include Supplementary** enabled to load indexed lore through `fluff-index.json` when supplied.
5. Enable **Load Character Options** and set **Option Dataset Root** to the containing `data` directory. Leaving it empty uses the parent of the class directory.
6. Set **Artwork Root** to the local image pack's `img` directory to display class/subclass and option artwork.
7. Open **Tools → Dnd5e → Characters → Classes → Open Browser** and click **Load classes**. **Tools → Dnd5e → Characters → Classes → Load Dataset** runs the same loader.

Settings are saved per host project in Editor preferences. The files remain in their selected local directory; loading does not package or download a dataset. Load diagnostics appear in the Dnd5e Message Log. When options are enabled, both catalogs are staged and published together. A failed reload keeps both previous catalogs active and reports the failure.

The sidebar lists class publications separately and supports a simple name filter. Select a class, then choose a source-qualified subclass or **Class only**. Refresh retains an exact selected identity if it still exists; removed or filtered selections clear their detail snapshots.

## Detail pages

| Page | Contents |
| --- | --- |
| Overview | Hit dice, saving throws, primary abilities, edition, casting metadata, starting proficiencies and multiclass requirements |
| Progression | Class/subclass level tables, numeric progressions and fixed spell-level matrices |
| Features | Declared class and selected subclass features in level order, with source labels, readable Content and Inspect buttons |
| Choices & grants | Equipment bundle alternatives, quantities, money, proficiency choices, spell grants/filters, usage pools and progression choices |
| Lore | Attached class and subclass prose with shared rich Content styles |
| Typed details | Read-only reflected class, subclass, inspected feature and selected option snapshots |
| Options & feats | Character creation options, optional features and feats with prerequisites, notes, prose, grants, lore, citations and reprints |
| Images | Local class/subclass or selected option artwork, title, credit and background hints |
| References | Located Content and structured targets for the class, subclass and declared feature records |

Spell details distinguish owner-level unlocks from accessible spell levels, shared pools from per-spell uses, and known/prepared/innate/expanded grants. Ability-based counts and filters stay as declarations. Selecting an option does not apply equipment, prepare spells, spend resources or evaluate formulas.

Feature references to loaded class/subclass features can expand into nested previews. Missing targets remain visible. Imported optional-feature/feat targets now resolve through the [option catalog](character-options.md). Explicit matches have Inspect buttons. Progression groups list matching definitions with their publications; this does not evaluate character eligibility. Missing-source references retain their status without silently choosing a publication. Source citations and reprint declarations retain their publications. The Images page loads local PNG/JPEG/WebP artwork through the same shared decoder as Bestiary. It keeps texture ownership through garbage collection, honors light/dark background hints, and displays titles, credits and alternate-text tooltips. Selecting another class/subclass or option resets the gallery. Artwork loading is bounded to eight displayed images and 256 inspected image/gallery entries; full references remain in Typed details. External image URLs stay as explicit references and are not fetched.

## Inspect character creation options

1. After **Load classes**, open **Options & feats**. The complete 2.39.0 dataset shows 579 definitions.
2. Select **Character creation only (44)**. The browser selects the first creation record. In a creation-only dataset the list already contains just those records.
3. Choose a publication and type in the dropdown. For a Character Secret with a prerequisite, the note appears below the conditions. For a Background Replacement Feature, any background reprint shows its destination and publication.
4. For a record with an image, choose **View artwork**. Return to **Options & feats** or open **Typed details** to inspect the structured data.
5. Clear the checkbox to see feats and optional features again. Opening a linked feat also restores the complete list.

The creation definitions come from the [option dataset](character-options.md). They are available independently of which class is selected. The References page continues to show the class and its features.

## Preview bounds and ownership

Tables preview at most 64 columns, 256 rows and 4,096 cells, with long cell text available as tooltips. Feature lists preview at most 1,024 links; referenced feature previews have a depth limit of six and a total budget of 256. Visible limit messages point to the full retained typed data.

The editor subsystem owns the active catalog. The inspector owns detached transient record copies, survives garbage collection and disables property editing. The Details view detaches before replacing its reflected backing values. Images and References are built when opened. Inspect links preserve source-qualified class/subclass navigation and exact option selection. Labels expand known feature/feat category codes while retaining the original code; custom codes stay visible. Closing/reopening the tab uses the current session catalog; restarting the editor remembers settings and requires loading the data again.

## Verification

Five `Dnd5e.Classes.Editor` tests cover qualified selection, readable grants, settings persistence, atomic reload, Slate pages, garbage collection and refresh cleanup. Additional tests cover lazy artwork/reference pages, local path rejection, PNG ownership through GC, the complete class reference inventory, and decoding every unique image in the supplied class snapshot. The optional `LocalSnapshot` case uses `-Dnd5eClassesRoot=<absolute-data/class-directory>` and checks all 30 classes and 330 correctly attached subclasses in the supplied snapshot. See [Automated tests](testing.md). Tests inspect the production widget tree; they do not establish pixel-level visual parity with another viewer.

API and conversion coverage: [Class data](class-data.md).

The supplied class snapshot has 189 unique local artwork references; the complete inspection audit decodes all 189 and finds no missing images. The reference collector traverses all 2,536 class records and reports 13,680 located occurrences across Content and structured declarations.
