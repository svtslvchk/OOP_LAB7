#pragma once
#include "entities.hpp"
#include "logger.hpp"
#include "factory.hpp"
#include <fstream>
#include <vector>
#include <memory>
#include <string>
#include <sstream>

class Serializer {
public:
    static bool saveNPCs(const std::vector<std::shared_ptr<NPC>>& npcs, const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            Logger::getInstance().log("ERROR: Cannot open file for writing: " + filename);
            return false;
        }
        
        file << npcs.size() << "\n";
        for (const auto& npc : npcs) {
            file << static_cast<int>(npc->type) << " " << npc->x << " " << npc->y << " " << (npc->is_alive() ? 1 : 0) << "\n";
        }
        
        file.close();
        Logger::getInstance().log("Saved " + std::to_string(npcs.size()) + " NPCs to " + filename);
        return true;
    }
    
    static std::vector<std::shared_ptr<NPC>> loadNPCs(const std::string& filename) {
        std::vector<std::shared_ptr<NPC>> npcs;
        std::ifstream file(filename);
        
        if (!file.is_open()) {
            Logger::getInstance().log("ERROR: Cannot open file for reading: " + filename);
            return npcs;
        }
        
        int count;
        file >> count;
        
        for (int i = 0; i < count; ++i) {
            int type, x, y, alive;
            file >> type >> x >> y >> alive;
            
            auto npc = NPCFactory::createNPC(static_cast<NpcType>(type), x, y);
            if (npc) {
                npc->alive = (alive == 1);
                npcs.push_back(npc);
                
                std::string npcType;
                switch(type) {
                    case BearType: npcType = "Bear"; break;
                    case WerewolfType: npcType = "Werewolf"; break;
                    case BanditType: npcType = "Bandit"; break;
                    default: npcType = "Unknown"; break;
                }
                
                Logger::getInstance().log("Loaded " + npcType + 
                                          " at (" + std::to_string(x) + "," + 
                                          std::to_string(y) + ") alive=" + 
                                          std::to_string(alive), false);
            }
        }
        
        file.close();
        Logger::getInstance().log("Loaded " + std::to_string(npcs.size()) + " NPCs from " + filename);
        return npcs;
    }
    
    static bool saveGameState(const std::vector<std::shared_ptr<NPC>>& npcs, const std::string& filename = "game_state.txt") {
        return saveNPCs(npcs, filename);
    }
    
    static std::vector<std::shared_ptr<NPC>> loadGameState(
        const std::string& filename = "game_state.txt") {
        return loadNPCs(filename);
    }
    
    static bool exportStatsToCSV(const std::vector<std::shared_ptr<NPC>>& npcs,
                                const std::string& filename = "stats.csv") {
        std::ofstream file(filename);
        if (!file.is_open()) {
            return false;
        }
        
        file << "Type,X,Y,Alive,MoveDistance,KillDistance\n";
        
        for (const auto& npc : npcs) {
            std::string typeStr;
            switch(npc->type) {
                case BearType: typeStr = "Bear"; break;
                case WerewolfType: typeStr = "Werewolf"; break;
                case BanditType: typeStr = "Bandit"; break;
                default: typeStr = "Unknown"; break;
            }
            
            file << typeStr << ","
                 << npc->x << ","
                 << npc->y << ","
                 << (npc->is_alive() ? "Alive" : "Dead") << ","
                 << npc->move_distance << ","
                 << npc->kill_distance << "\n";
        }
        
        file.close();
        Logger::getInstance().log("Exported stats to " + filename);
        return true;
    }
};