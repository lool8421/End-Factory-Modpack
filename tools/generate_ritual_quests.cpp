#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

using Json = nlohmann::json;
namespace fs = std::filesystem;

constexpr std::array<const char*, 6> kRitualTypes = {
    "wrath", "greed", "pride", "gluttony", "envy", "sloth"};
constexpr int kTierCount = 5;

struct ExistingQuest {
    int x;
    int y;
    std::string id;
    std::vector<std::string> ids;
    std::vector<std::string> taskIds;
};

struct ExistingChapter {
    std::string prefix;
    std::string suffix;
    std::vector<ExistingQuest> quests;
};

struct Task {
    std::string id;
    std::string title;
    std::string snbt;
};

struct GeneratedQuest {
    std::string id;
    std::string title;
    std::string description;
    std::vector<Task> tasks;
    std::string snbt;
};

struct ItemDetails {
    int minimum = 1;
    int maximum = 1;
    int enchantingLevel = 0;
    bool hasEnchantingLevel = false;
    std::string storedEntity;
};

std::string readFile(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Could not open " + path.string());
    }
    std::ostringstream contents;
    contents << input.rdbuf();
    if (input.bad()) {
        throw std::runtime_error("Could not read " + path.string());
    }
    return contents.str();
}

void writeFile(const fs::path& path, const std::string& contents) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::runtime_error("Could not open " + path.string() + " for writing");
    }
    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    if (!output) {
        throw std::runtime_error("Could not write " + path.string());
    }
}

std::size_t findMatchingDelimiter(const std::string& text, std::size_t openIndex,
                                  char open, char close) {
    int depth = 0;
    bool inString = false;
    bool escaped = false;
    for (std::size_t i = openIndex; i < text.size(); ++i) {
        const char current = text[i];
        if (inString) {
            if (escaped) {
                escaped = false;
            } else if (current == '\\') {
                escaped = true;
            } else if (current == '"') {
                inString = false;
            }
            continue;
        }
        if (current == '"') {
            inString = true;
        } else if (current == open) {
            ++depth;
        } else if (current == close && --depth == 0) {
            return i;
        }
    }
    throw std::runtime_error("Unmatched delimiter in existing chapter file");
}

std::vector<std::string> findObjectBlocks(const std::string& listContents) {
    std::vector<std::string> blocks;
    int depth = 0;
    std::size_t blockStart = std::string::npos;
    bool inString = false;
    bool escaped = false;

    for (std::size_t i = 0; i < listContents.size(); ++i) {
        const char current = listContents[i];
        if (inString) {
            if (escaped) {
                escaped = false;
            } else if (current == '\\') {
                escaped = true;
            } else if (current == '"') {
                inString = false;
            }
            continue;
        }
        if (current == '"') {
            inString = true;
        } else if (current == '{') {
            if (depth == 0) {
                blockStart = i;
            }
            ++depth;
        } else if (current == '}') {
            if (--depth < 0) {
                throw std::runtime_error("Unexpected closing brace in existing chapter file");
            }
            if (depth == 0 && blockStart != std::string::npos) {
                blocks.push_back(listContents.substr(blockStart, i - blockStart + 1));
                blockStart = std::string::npos;
            }
        }
    }
    if (depth != 0 || inString) {
        throw std::runtime_error("Unmatched structure in existing chapter file");
    }
    return blocks;
}

ExistingChapter parseExistingChapter(const std::string& text) {
    const std::size_t key = text.find("quests:");
    if (key == std::string::npos) {
        throw std::runtime_error("Existing chapter is missing its quests list");
    }
    const std::size_t open = text.find('[', key);
    if (open == std::string::npos) {
        throw std::runtime_error("Existing chapter has an invalid quests list");
    }
    const std::size_t close = findMatchingDelimiter(text, open, '[', ']');
    ExistingChapter chapter{
        text.substr(0, open),
        text.substr(close + 1),
        {},
    };
    const std::string questList = text.substr(open + 1, close - open - 1);
    const std::regex idPattern(R"regex(id:\s*"([A-F0-9]{16})")regex");
    const std::regex xPattern(R"(\bx:\s*(-?\d+(?:\.\d+)?)d)");
    const std::regex yPattern(R"(\by:\s*(-?\d+(?:\.\d+)?)d)");

    for (const std::string& body : findObjectBlocks(questList)) {
        std::smatch match;
        if (!std::regex_search(body, match, xPattern)) {
            throw std::runtime_error("A quest in the existing chapter has no x coordinate");
        }
        const double rawX = std::stod(match[1].str());
        if (std::abs(rawX - std::round(rawX)) > 0.0001) {
            throw std::runtime_error("Existing ritual quest x coordinates must be whole numbers");
        }
        const int x = static_cast<int>(std::round(rawX));
        if (!std::regex_search(body, match, yPattern)) {
            throw std::runtime_error("A quest in the existing chapter has no y coordinate");
        }
        const double rawY = std::stod(match[1].str());
        if (std::abs(rawY - std::round(rawY)) > 0.0001) {
            throw std::runtime_error("Existing ritual quest y coordinates must be whole numbers");
        }
        const int y = static_cast<int>(std::round(rawY));

        std::vector<std::string> ids;
        for (std::sregex_iterator it(body.begin(), body.end(), idPattern), end; it != end; ++it) {
            ids.push_back((*it)[1].str());
        }
        if (ids.empty()) {
            throw std::runtime_error("A quest in the existing chapter has no ID");
        }

        const std::size_t tasksKey = body.find("tasks:");
        const std::size_t tasksOpen =
            tasksKey == std::string::npos ? std::string::npos : body.find('[', tasksKey);
        if (tasksOpen == std::string::npos) {
            throw std::runtime_error("A quest in the existing chapter has no tasks list");
        }
        const std::size_t tasksClose = findMatchingDelimiter(body, tasksOpen, '[', ']');
        const std::string taskList = body.substr(tasksOpen + 1, tasksClose - tasksOpen - 1);
        std::vector<std::string> taskIds;
        for (const std::string& task : findObjectBlocks(taskList)) {
            std::smatch taskId;
            if (!std::regex_search(task, taskId, idPattern)) {
                throw std::runtime_error("A task in the existing chapter has no ID");
            }
            taskIds.push_back(taskId[1].str());
        }
        chapter.quests.push_back(
            {x, y, ids.front(), std::move(ids), std::move(taskIds)});
    }
    if (chapter.quests.size() != kRitualTypes.size() * kTierCount) {
        throw std::runtime_error("Expected exactly 30 existing ritual quests to preserve their IDs");
    }
    return chapter;
}

std::string titleCase(std::string value) {
    bool capitalize = true;
    for (char& character : value) {
        if (character == '_' || character == '-') {
            character = ' ';
            capitalize = true;
        } else if (capitalize) {
            character = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
            capitalize = false;
        }
    }
    return value;
}

std::string itemDisplayName(const std::string& itemId) {
    const std::size_t separator = itemId.find(':');
    return titleCase(itemId.substr(separator == std::string::npos ? 0 : separator + 1));
}

std::string snbtString(const std::string& value) {
    std::string result = "\"";
    for (const char character : value) {
        if (character == '\\' || character == '"') {
            result += '\\';
        }
        if (character == '\n') {
            result += "\\n";
        } else if (character == '\r') {
            result += "\\r";
        } else if (character == '\t') {
            result += "\\t";
        } else {
            result += character;
        }
    }
    result += '"';
    return result;
}

std::string stableId(const std::string& key) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (const unsigned char character : key) {
        hash ^= character;
        hash *= 1099511628211ULL;
    }
    std::ostringstream result;
    result << std::uppercase << std::hex << std::setw(16) << std::setfill('0') << hash;
    return result.str();
}

int requiredInteger(const Json& value, const std::string& field) {
    if (!value.is_number_integer() || value.get<long long>() < 0 ||
        value.get<long long>() > 2147483647LL) {
        throw std::runtime_error("Invalid non-negative integer for " + field);
    }
    return value.get<int>();
}

ItemDetails parseItemDetails(const Json& entry) {
    ItemDetails details;
    bool foundCount = false;
    const auto functions = entry.find("functions");
    if (functions != entry.end()) {
        if (!functions->is_array()) {
            throw std::runtime_error("Loot entry functions must be an array");
        }
        for (const Json& function : *functions) {
            const std::string type = function.value("function", "");
            if (type == "minecraft:set_count") {
                if (foundCount) {
                    throw std::runtime_error("Loot entry contains multiple set_count functions");
                }
                foundCount = true;
                const Json count = function.at("count");
                if (count.is_number_integer()) {
                    details.minimum = details.maximum = requiredInteger(count, "set_count");
                } else if (count.is_object()) {
                    details.minimum = requiredInteger(count.at("min"), "set_count.min");
                    details.maximum = requiredInteger(count.at("max"), "set_count.max");
                    if (details.minimum > details.maximum) {
                        throw std::runtime_error("Loot entry set_count minimum exceeds its maximum");
                    }
                } else {
                    throw std::runtime_error("Unsupported set_count format");
                }
            } else if (type == "minecraft:set_components") {
                const Json& components = function.at("components");
                const auto entity = components.find("thevoidcult:stored_entity");
                if (entity != components.end()) {
                    if (!entity->is_string()) {
                        throw std::runtime_error("stored_entity component must be a string");
                    }
                    details.storedEntity = entity->get<std::string>();
                }
            } else if (type == "minecraft:enchant_with_levels") {
                if (details.hasEnchantingLevel) {
                    throw std::runtime_error(
                        "Loot entry contains multiple enchant_with_levels functions");
                }
                details.enchantingLevel =
                    requiredInteger(function.at("levels"), "enchant_with_levels.levels");
                details.hasEnchantingLevel = true;
            } else {
                throw std::runtime_error("Unsupported loot function: " + type);
            }
        }
    }
    return details;
}

std::string enchantedBookDisplayName(int enchantingLevel) {
    if (enchantingLevel <= 10) {
        return "Enchanted Book (weak)";
    }
    if (enchantingLevel <= 20) {
        return "Enchanted Book (medium)";
    }
    return "Enchanted Book (strong)";
}

Task makeCheckmarkTask(const std::string& title, const std::string& id) {
    std::ostringstream snbt;
    snbt << "\t\t\t\t{\n"
         << "\t\t\t\t\tdisable_toast: true\n"
         << "\t\t\t\t\tid: " << snbtString(id) << "\n"
         << "\t\t\t\t\ttype: \"checkmark\"\n"
         << "\t\t\t\t}";
    return {id, title, snbt.str()};
}

Task makeItemTask(const Json& entry, const std::string& ritual, int tier,
                  const std::string& id) {
    const std::string sourceItemId = entry.at("name").get<std::string>();
    const bool isAir = sourceItemId == "minecraft:air";
    const int weight = requiredInteger(entry.at("weight"), "weight");
    const ItemDetails details = parseItemDetails(entry);
    const bool isEnchantedBook =
        sourceItemId == "minecraft:book" && details.hasEnchantingLevel;
    const std::string itemId =
        isAir ? "minecraft:barrier"
              : isEnchantedBook ? "minecraft:enchanted_book" : sourceItemId;
    const bool isMobPearl = itemId == "thevoidcult:mob_pearl";
    if (isMobPearl && details.storedEntity.empty()) {
        throw std::runtime_error("Mob pearl entry is missing its stored_entity component in " +
                                 ritual + " " + std::to_string(tier));
    }

    std::string amount;
    if (isMobPearl) {
        amount = details.minimum == details.maximum
                     ? std::to_string(details.minimum)
                     : std::to_string(details.minimum) + "-" + std::to_string(details.maximum);
    } else if (details.minimum == 1 && details.maximum == 1) {
        amount = "1";
    } else {
        amount = std::to_string(details.minimum) + "-" + std::to_string(details.maximum);
    }

    std::string displayName;
    if (isAir) {
        displayName = "Nothing";
    } else if (isEnchantedBook) {
        displayName = enchantedBookDisplayName(details.enchantingLevel);
    } else if (isMobPearl) {
        displayName = "Mob Pearl - " + itemDisplayName(details.storedEntity);
    } else {
        displayName = itemDisplayName(itemId);
    }
    std::string title = displayName + " - Weight: " + std::to_string(weight);
    if (!isAir) {
        title += ", Amount: " + amount;
    }
    std::ostringstream snbt;
    snbt << "\t\t\t\t{\n"
         << "\t\t\t\t\tdisable_toast: true\n"
         << "\t\t\t\t\tid: " << snbtString(id) << "\n";
    if (isMobPearl) {
        snbt << "\t\t\t\t\titem: { components: { \"thevoidcult:stored_entity\": "
             << snbtString(details.storedEntity)
             << " }, count: 1, id: \"thevoidcult:mob_pearl\" }\n"
             << "\t\t\t\t\tmatch_components: \"fuzzy\"\n";
    } else {
        snbt << "\t\t\t\t\titem: { count: 1, id: " << snbtString(itemId) << " }\n";
    }
    if (isAir) {
        snbt << "\t\t\t\t\toptional_task: true\n";
    }
    snbt << "\t\t\t\t\ttype: \"item\"\n"
         << "\t\t\t\t}";
    return {id, title, snbt.str()};
}

GeneratedQuest generateQuest(const Json& table, const std::string& ritual, int tier,
                            int column, const std::string& questId,
                            const std::vector<std::string>& existingTaskIds,
                            std::unordered_set<std::string>& usedIds) {
    if (!table.contains("pools") || !table["pools"].is_array() ||
        table["pools"].size() != 1) {
        throw std::runtime_error("Expected exactly one loot pool in " + ritual + " " +
                                 std::to_string(tier));
    }
    const Json& pool = table["pools"][0];
    if (!pool.contains("rolls") || !pool["rolls"].is_number_integer() ||
        !pool.contains("entries") || !pool["entries"].is_array()) {
        throw std::runtime_error("Invalid loot pool in " + ritual + " " + std::to_string(tier));
    }
    const int rolls = requiredInteger(pool["rolls"], "rolls");
    const std::string ritualTitle = titleCase(ritual);
    GeneratedQuest quest{
        questId,
        ritualTitle + " " + std::to_string(tier),
        "The loot table performs " + std::to_string(rolls) +
            (rolls == 1 ? " roll." : " rolls."),
        {},
        {},
    };
    if (!usedIds.insert(quest.id).second) {
        throw std::runtime_error("Duplicate quest ID: " + quest.id);
    }

    const std::string taskPrefix = "task/" + ritual + "/" + std::to_string(tier) + "/";
    std::size_t entryIndex = 0;
    for (const Json& entry : pool["entries"]) {
        const std::string type = entry.value("type", "");
        const std::string taskKey = taskPrefix + std::to_string(entryIndex);
        const std::string taskId = entryIndex < existingTaskIds.size()
                                       ? existingTaskIds[entryIndex]
                                       : stableId(taskKey);
        Task task;
        if (type == "minecraft:item") {
            task = makeItemTask(entry, ritual, tier, taskId);
        } else if (type == "minecraft:loot_table") {
            const std::string value = entry.at("value").get<std::string>();
            const std::regex target(R"(ritual_([a-z]+)_([1-5])$)");
            std::smatch match;
            const std::size_t slash = value.find_last_of('/');
            const std::string reference = value.substr(slash == std::string::npos ? 0 : slash + 1);
            if (!std::regex_match(reference, match, target)) {
                throw std::runtime_error("Unsupported ritual loot table reference: " + value);
            }
            const int weight = requiredInteger(entry.at("weight"), "weight");
            const std::string title = titleCase(match[1].str()) + " " + match[2].str() +
                                      " Ritual - Weight: " + std::to_string(weight);
            task = makeCheckmarkTask(title, taskId);
        } else {
            throw std::runtime_error("Unsupported loot entry type: " + type);
        }
        if (!usedIds.insert(task.id).second) {
            throw std::runtime_error("Duplicate task ID: " + task.id);
        }
        quest.tasks.push_back(std::move(task));
        ++entryIndex;
    }

    std::ostringstream snbt;
    snbt << "\t\t{\n"
         << "\t\t\tdisable_toast: true\n"
         << "\t\t\ticon: {\n"
         << "\t\t\t\tid: \"thevoidcult:fruit_of_" << ritual << "\"\n"
         << "\t\t\t}\n"
         << "\t\t\tid: " << snbtString(quest.id) << "\n"
         << "\t\t\ttasks: [\n";
    for (const Task& task : quest.tasks) {
        snbt << task.snbt << '\n';
    }
    snbt << "\t\t\t]\n"
         << "\t\t\tx: " << column << ".0d\n"
         << "\t\t\ty: " << (tier - 1) << ".0d\n"
         << "\t\t}";
    quest.snbt = snbt.str();
    return quest;
}

std::map<std::pair<int, int>, const ExistingQuest*> existingQuests(
    const ExistingChapter& chapter) {
    std::map<std::pair<int, int>, const ExistingQuest*> quests;
    for (const ExistingQuest& quest : chapter.quests) {
        if (quest.x < 0 || quest.x >= static_cast<int>(kRitualTypes.size()) || quest.y < 0 ||
            quest.y >= kTierCount) {
            throw std::runtime_error("Existing ritual quest coordinates are outside the 6x5 grid");
        }
        if (!quests.emplace(std::make_pair(quest.x, quest.y), &quest).second) {
            throw std::runtime_error("Duplicate quest coordinates in the existing chapter");
        }
    }
    if (quests.size() != kRitualTypes.size() * kTierCount) {
        throw std::runtime_error("Existing ritual chapter does not contain a complete 6x5 grid");
    }
    return quests;
}

std::string generateChapter(const ExistingChapter& oldChapter,
                            const std::vector<GeneratedQuest>& quests) {
    std::ostringstream output;
    output << oldChapter.prefix << "[\n";
    for (std::size_t i = 0; i < quests.size(); ++i) {
        output << quests[i].snbt << (i + 1 == quests.size() ? "\n" : "\n");
    }
    output << "\t]" << oldChapter.suffix;
    return output.str();
}

std::string generateLanguageFile(const std::string& original,
                                 const std::set<std::string>& obsoleteIds,
                                 const std::vector<GeneratedQuest>& quests) {
    const std::size_t rootOpen = original.find_first_not_of(" \t\r\n");
    if (rootOpen == std::string::npos || original[rootOpen] != '{') {
        throw std::runtime_error("English language file must have an SNBT compound root");
    }
    const std::size_t rootClose = findMatchingDelimiter(original, rootOpen, '{', '}');

    std::istringstream trailing(original.substr(rootClose + 1));
    std::string trailingLine;
    const std::regex translationKey(R"(^\s*(?:quest|task)\.([A-F0-9]{16})\.)");
    while (std::getline(trailing, trailingLine)) {
        if (trailingLine.find_first_not_of(" \t\r\n") == std::string::npos) {
            continue;
        }
        std::smatch match;
        if (!std::regex_search(trailingLine, match, translationKey) ||
            obsoleteIds.count(match[1].str()) == 0) {
            throw std::runtime_error(
                "Unexpected content follows the English language file's closing brace");
        }
    }

    std::istringstream input(
        original.substr(rootOpen + 1, rootClose - rootOpen - 1));
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(input, line)) {
        std::smatch match;
        if (std::regex_search(line, match, translationKey) &&
            obsoleteIds.count(match[1].str()) != 0) {
            continue;
        }
        lines.push_back(line);
    }

    while (!lines.empty() && lines.front().empty()) {
        lines.erase(lines.begin());
    }
    while (!lines.empty() && lines.back().empty()) {
        lines.pop_back();
    }

    std::ostringstream output;
    output << original.substr(0, rootOpen + 1) << '\n';
    for (const std::string& retainedLine : lines) {
        output << retainedLine << '\n';
    }
    if (!lines.empty()) {
        output << '\n';
    }
    for (const GeneratedQuest& quest : quests) {
        output << "\tquest." << quest.id << ".quest_desc: ["
               << snbtString(quest.description) << "]\n"
               << "\tquest." << quest.id << ".title: " << snbtString(quest.title) << '\n';
        for (const Task& task : quest.tasks) {
            output << "\ttask." << task.id << ".title: " << snbtString(task.title) << '\n';
        }
    }
    output << "}\n";
    return output.str();
}

void generate(const fs::path& root) {
    const fs::path inputDirectory =
        root / "config/openloader/packs/EndFactoryData/data/thevoidcult/loot_table/"
              "thevoidcult_rituals";
    const fs::path chapterPath =
        root / "config/ftbquests/quests/chapters/ritual_loot_tables.snbt";
    const fs::path languagePath = root / "config/ftbquests/quests/lang/en_us.snbt";
    const ExistingChapter oldChapter = parseExistingChapter(readFile(chapterPath));
    const auto oldQuests = existingQuests(oldChapter);
    const std::string oldLanguage = readFile(languagePath);

    std::set<std::string> obsoleteIds;
    for (const ExistingQuest& quest : oldChapter.quests) {
        obsoleteIds.insert(quest.ids.begin(), quest.ids.end());
    }

    std::unordered_set<std::string> usedIds;
    std::vector<GeneratedQuest> quests;
    for (int tier = 1; tier <= kTierCount; ++tier) {
        for (std::size_t column = 0; column < kRitualTypes.size(); ++column) {
            const std::string ritual = kRitualTypes[column];
            const fs::path tablePath =
                inputDirectory / ("ritual_" + ritual + "_" + std::to_string(tier) + ".json");
            const Json table = Json::parse(readFile(tablePath));
            const ExistingQuest& oldQuest =
                *oldQuests.at({static_cast<int>(column), tier - 1});
            GeneratedQuest quest =
                generateQuest(table, ritual, tier, static_cast<int>(column), oldQuest.id,
                              oldQuest.taskIds, usedIds);
            for (const Task& task : quest.tasks) {
                obsoleteIds.insert(task.id);
            }
            quests.push_back(std::move(quest));
        }
    }

    const std::string chapter = generateChapter(oldChapter, quests);
    const std::string language = generateLanguageFile(oldLanguage, obsoleteIds, quests);
    writeFile(chapterPath, chapter);
    writeFile(languagePath, language);
    std::cout << "Updated " << chapterPath << " and " << languagePath << " from 30 loot tables.\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Usage: " << argv[0] << " [instance-root]\n";
        return 2;
    }
    try {
        generate(argc == 2 ? fs::path(argv[1]) : fs::current_path());
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Failed to generate ritual quests: " << error.what() << '\n';
        return 1;
    }
}
