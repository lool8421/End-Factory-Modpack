
## plans for v1.2

### midgame
- make molecular disassembler tool appear around tier 4 (it's simply too strong for tier 3)
- remove enderman mob pearls from tier 4-5 rituals for "lore reasons"
- remove orechid ingem recipe, it generates a progress skip.
- actually remove tridents from tier 3 gluttony, drowneds make it obtainable already
- but instead, add dragon survival smithing templates into tier 4 for light/dark armor
- probably use a different gravestone mod that doesn't interfere with keep inventory

## dev utilities

To parse updated ritual loot tables into quests, build `tools/generate_ritual_quests.cpp` with `g++ -std=c++17 -O2 tools/generate_ritual_quests.cpp -o generate_ritual_quests` (requires the `nlohmann/json` headers; Debian/Ubuntu package: `nlohmann-json3-dev`)
run the script `./generate_ritual_quests` 
