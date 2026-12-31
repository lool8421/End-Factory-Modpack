
## plans for v1.2

### midgame
- make molecular disassembler tool appear around tier 4 (it's simply too strong for tier 3)

## dev utilities

To parse updated ritual loot tables into quests, build `tools/generate_ritual_quests.cpp` with `g++ -std=c++17 -O2 tools/generate_ritual_quests.cpp -o generate_ritual_quests` (requires the `nlohmann/json` headers; Debian/Ubuntu package: `nlohmann-json3-dev`)
run the script `./generate_ritual_quests` 
