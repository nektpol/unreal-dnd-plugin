# Class editor browser

The editor browser inspects locally imported classes and subclasses through the existing class catalog. It keeps publication-qualified identities, so a subclass for one class publication is not attached to another edition with the same class name. It does not modify imported records.

## Load the dataset

1. Open **Tools → Dnd5e Class Dataset Settings**.
2. Set **Dataset Root** to the local `data/class` directory containing `index.json` and its indexed JSON files.
3. Set **Dataset Namespace** to a stable collection name, such as `local-classes`.
4. Leave **Include Supplementary** enabled to load indexed lore through `fluff-index.json` when supplied.
5. Open **Tools → Dnd5e Class Browser** and click **Load classes**. **Tools → Load Dnd5e Class Dataset** runs the same loader.

Settings are saved per host project in Editor preferences. The files remain in their selected local directory; loading does not package or download a dataset. Load diagnostics appear in the Dnd5e Message Log. A failed reload keeps the previous catalog active and reports the failure.

The sidebar lists class publications separately and supports a simple name filter. Select a class, then choose a source-qualified subclass or **Class only**. Refresh retains an exact selected identity if it still exists; removed or filtered selections clear their detail snapshots.

## Detail pages

| Page | Contents |
| --- | --- |
| Overview | Hit dice, saving throws, primary abilities, edition, casting metadata, starting proficiencies and multiclass requirements |
| Progression | Class/subclass level tables, numeric progressions and fixed spell-level matrices |
| Features | Declared class and selected subclass features in level order, with source labels, readable Content and Inspect buttons |
| Choices & grants | Equipment bundle alternatives, quantities, money, proficiency choices, spell grants/filters, usage pools and progression choices |
| Lore | Attached class and subclass prose with shared rich Content styles |
| Typed details | Read-only reflected class, subclass and inspected feature snapshots |

Spell details distinguish owner-level unlocks from accessible spell levels, shared pools from per-spell uses, and known/prepared/innate/expanded grants. Ability-based counts and filters stay as declarations. Selecting an option does not apply equipment, prepare spells, spend resources or evaluate formulas.

Feature references to loaded class/subclass features can expand into nested previews. Missing targets remain visible. Optional-feature/feat targets require their own imported domains. Source citations and reprint declarations retain their publications. Lore image metadata is available in Typed details; this browser does not yet decode class artwork.

## Preview bounds and ownership

Tables preview at most 64 columns, 256 rows and 4,096 cells, with long cell text available as tooltips. Feature lists preview at most 1,024 links; referenced feature previews have a depth limit of six and a total budget of 256. Visible limit messages point to the full retained typed data.

The editor subsystem owns the active catalog. The inspector owns detached transient record copies, survives garbage collection and disables property editing. The Details view detaches before replacing its reflected backing values. Closing/reopening the tab uses the current session catalog; restarting the editor remembers settings and requires loading the data again.

## Verification

Five `Dnd5e.Classes.Editor` tests cover qualified selection, readable grants, settings persistence, atomic reload, Slate pages, garbage collection and refresh cleanup. The optional `LocalSnapshot` case uses `-Dnd5eClassesRoot=<absolute-data/class-directory>` and checks all 30 classes and 330 correctly attached subclasses in the supplied snapshot. See [Automated tests](testing.md). Tests inspect the production widget tree; they do not establish pixel-level visual parity with another viewer.

API and conversion coverage: [Class data](class-data.md).
