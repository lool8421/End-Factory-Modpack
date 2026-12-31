
## plans for v1.1

### fixes:
- make loot table quest tab consider the item components for mob pearls and null drops in sloth rituals.
- fix my stupid grammar in grout and HDPE pellet quest
- remove the doubled end crystal/beacon recipe
- remove double iron chests mod due to a dupe risk (suspicious behavior with storage mods)
- resolve recipe conflict between copper chest upgrade and energy acceptor
- swap amounts for blocks in terrasteel crafting plate thing (4 lapis blocks, not 5)
- make tier 4 resources quest not ask for draconium ore
- check that weird behavior with thrown volatile portal matter damaging void worm without impact

### early game balances:
- make pride rituals start off even slimmer, by giving it even less weight on the flowers to make it less rng depndent (done)
- increase low tier drop amounts for envy rituals slightly at higher tiers to account for pools getting diluted
- make it so pride 1 can give chorus flowers
- make it possible to turn chorus flowers into 4 chorus fruit 

### midgame balances:
- make netherite smithing templates obtainable 
- make certain structure exclusive items obtainable such as heavy cores, tridents through sloth rituals
- remove liquid ethene bucket requirement from the condensator quest
- remove ancient debris crushing recipe
- move nether warts down to tier 3 pride
- move breezes down to tier 3 wrath
- tier 3 sloth can give blacker lotus flowers to make mana gathering easier

### misc changes:
- add some gravestone mod so obsidian is less likely to be lost early on
- remove item blacklist from being a dragon
- make tinkers quest book quest also include the other 5 books which also apparently exist (optional, the 1st book already mentions other ones)
- also include tinkers in the "misc tools" tab as an optional progression path
- sloth rituals can rarely give warped blocks (up to current tier), also effigies and end crystals with extremely low chance

### to do for development purposes (not part of changelog):
- add a C++ program that processes ritual loot tables into quests and updates `ritual_loot_tables.snbt` and the related language file:
    - Creates a 6x5 grid of quests, columns are ritual types, rows are ritual tiers. Quest icons use corresponing sin fruit to the ritual type
    - Each quest has tasks, one of 2 types: item or checkmark
    - item tasks are named in the format: `<Item Name> - Weight: <Weight>, Amount: <Min>-<Max>` with the following exceptions:
        - if the item amount is 1, use `<Item Name> - Weight: <Weight>, Amount: 1` (without a semicolon)
        - if it's a mob pearl, task name is formatted as `<Mob Pearl> - <Stored Entity> - Weight: <Weight>, Amount: <Min>-<Max>` or with just amount instead of min-max in case of constant amounts, additionally the task requires an item with corresponding components rather than a raw mob pearl with any data.
    - loot tables refering to other rituals are checkmark tasks, those are formatted as `<Referred ritual type> <ritual tier> Ritual - Weight: <weight>`
    - air loot table entries become optional barrier item tasks, formatted as `Nothing - Weight: <weight>`
    - Each quest description says how many times its loot table rolls
    - all tasks/quests have completion toast disabled
- Run the generator after closing Minecraft and after its latest save; FTB Quests can rewrite task IDs while saving, so this syncs title keys to the persisted IDs. Build `tools/generate_ritual_quests.cpp` with `g++ -std=c++17 -O2 tools/generate_ritual_quests.cpp -o generate_ritual_quests` (requires the `nlohmann/json` headers; Debian/Ubuntu package: `nlohmann-json3-dev`), then run `./generate_ritual_quests` from the instance root.
- Existing quest and task IDs are preserved; new tasks receive stable IDs so their language keys stay associated with them.