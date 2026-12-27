#pragma once

#include <fstream>
#include <string>
#include <unordered_set>

struct SaveData {
    int lastLevel = 0;
    int dockPos = 0;
    int brushRadius = 8;
    bool soundEnabled = true;
    std::unordered_set<std::string> clearedTitles;
};

class SaveSystem {
public:
    static SaveData load(const std::string& path = "sandlab_save.txt") {
        SaveData data{};
        std::ifstream in(path);
        if (!in.is_open()) return data;

        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            size_t eq = line.find('=');
            if (eq == std::string::npos) continue;

            std::string key = line.substr(0, eq);
            std::string val = line.substr(eq + 1);

            if (key == "lastLevel") {
                try { data.lastLevel = std::stoi(val); } catch (...) {}
            } else if (key == "dockPos") {
                try { data.dockPos = std::stoi(val); } catch (...) {}
            } else if (key == "brushRadius") {
                try { data.brushRadius = std::stoi(val); } catch (...) {}
            } else if (key == "soundEnabled") {
                data.soundEnabled = (val == "1");
            } else if (key == "cleared" && !val.empty()) {
                data.clearedTitles.insert(val);
            }
        }
        return data;
    }

    static void save(const SaveData& data, const std::string& path = "sandlab_save.txt") {
        std::ofstream out(path, std::ios::trunc);
        if (!out.is_open()) return;

        out << "lastLevel=" << data.lastLevel << "\n";
        out << "dockPos=" << data.dockPos << "\n";
        out << "brushRadius=" << data.brushRadius << "\n";
        out << "soundEnabled=" << (data.soundEnabled ? 1 : 0) << "\n";
        for (const auto& title : data.clearedTitles) {
            out << "cleared=" << title << "\n";
        }
    }
};
