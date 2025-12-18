#include <iostream>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <thread>
#include <vector>
#include <iomanip>
#include <cstring>
#include <memory>
#include <mutex>
#include <queue>
#include <random>
#include <shared_mutex>
#include "includes/factory.hpp"
#include "includes/fight.hpp"
#include "includes/npc.hpp"
#include "includes/logger.hpp"
#include "includes/serializer.hpp"

const int MAP_SIZE = 100;
const int GAME_DURATION_SEC = 30;

std::vector<std::shared_ptr<NPC>> npcs;
std::shared_mutex npc_mutex;
std::mutex print_mutex;

struct FightEvent {
    std::shared_ptr<NPC> attacker;
    std::shared_ptr<NPC> defender;
};

std::queue<FightEvent> fight_queue;
std::mutex queue_mutex;
std::condition_variable queue_cv;

std::atomic<bool> game_running{true};
std::atomic<int> fights_processed{0};
std::atomic<int> total_moves{0};

int roll_dice() {
    static thread_local std::mt19937 gen(std::random_device{}());
    std::uniform_int_distribution<> dis(1, 6);
    return dis(gen);
}

void movement_thread_func() {
    auto& logger = Logger::getInstance();
    
    while (game_running) {
        {
            std::shared_lock<std::shared_mutex> lock(npc_mutex);

            for (auto &npc : npcs) {
                if (npc->is_alive()) {
                    int old_x = npc->x;
                    int old_y = npc->y;
                    
                    npc->move(MAP_SIZE, MAP_SIZE);
                    total_moves++;
                    
                    if (old_x != npc->x || old_y != npc->y) {
                        std::string npcName;
                        switch(npc->type) {
                            case BearType: npcName = "Bear"; break;
                            case WerewolfType: npcName = "Werewolf"; break;
                            case BanditType: npcName = "Bandit"; break;
                        }
                        logger.logMovement(npcName, old_x, old_y, npc->x, npc->y);
                    }
                }
            }

            for (auto &attacker : npcs) {
                for (auto &defender : npcs) {
                    if (attacker != defender && attacker->is_alive() &&
                        defender->is_alive()) {
                        if (attacker->is_close(defender)) {
                            FightVisitor visitor(attacker);
                            defender->accept(visitor);
                            
                            if (visitor.fight_allowed) {
                                std::lock_guard<std::mutex> q_lock(queue_mutex);
                                fight_queue.push({attacker, defender});
                                queue_cv.notify_one();
                            }
                        }
                    }
                }
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

void fight_thread_func() {
    auto& logger = Logger::getInstance();
    
    while (game_running) {
        FightEvent event;
        {
            std::unique_lock<std::mutex> lock(queue_mutex);

            queue_cv.wait(lock, [] { return !fight_queue.empty() || !game_running; });

            if (!game_running && fight_queue.empty())
                break;

            event = fight_queue.front();
            fight_queue.pop();
        }

        if (event.attacker->is_alive() && event.defender->is_alive()) {
            FightVisitor visitor(event.attacker);
            event.defender->accept(visitor);

            if (visitor.fight_allowed) {
                int attack_roll = roll_dice();
                int defence_roll = roll_dice();
                
                fights_processed++;

                std::string attackerName, defenderName;
                switch(event.attacker->type) {
                    case BearType: attackerName = "Bear"; break;
                    case WerewolfType: attackerName = "Werewolf"; break;
                    case BanditType: attackerName = "Bandit"; break;
                }
                switch(event.defender->type) {
                    case BearType: defenderName = "Bear"; break;
                    case WerewolfType: defenderName = "Werewolf"; break;
                    case BanditType: defenderName = "Bandit"; break;
                }
                
                bool killed = false;
                
                if (attack_roll > defence_roll) {
                    event.defender->alive = false;
                    killed = true;
                    logger.logDeath(defenderName);
                }
                
                logger.logFight(attackerName, defenderName, attack_roll, defence_roll, killed);
            }
        }
    }
}

void print_map() {
    std::shared_lock<std::shared_mutex> lock(npc_mutex);
    std::lock_guard<std::mutex> p_lock(print_mutex);
    
    const int GRID_SCALE = 5;
    const int GRID_SIZE = MAP_SIZE / GRID_SCALE;
    
    std::cout << "\033[2J\033[1;1H";
    
    std::vector<std::string> grid(GRID_SIZE, std::string(GRID_SIZE, '.'));
    
    for (const auto &npc : npcs) {
        if (npc->is_alive()) {
            int x = npc->x / GRID_SCALE;
            int y = npc->y / GRID_SCALE;
            
            if (x >= 0 && x < GRID_SIZE && y >= 0 && y < GRID_SIZE) {
                char symbol = '?';
                switch (npc->type) {
                    case BearType:
                        symbol = 'B';
                        break;
                    case WerewolfType:
                        symbol = 'W';
                        break;
                    case BanditType:
                        symbol = 'R';
                        break;
                    default:
                        break;
                }
                grid[y][x] = symbol;
            }
        }
    }
    
    int alive_count = 0;
    int bears = 0, werewolves = 0, bandits = 0;
    
    for (const auto &npc : npcs) {
        if (npc->is_alive()) {
            alive_count++;
            switch (npc->type) {
                case BearType: bears++; break;
                case WerewolfType: werewolves++; break;
                case BanditType: bandits++; break;
            }
        }
    }
    
    std::cout << "=== NPC DUNGEON SIMULATOR ===" << std::endl;
    std::cout << "Time: " << GAME_DURATION_SEC << "s | Alive: " << alive_count 
              << "/" << npcs.size() << std::endl;
    std::cout << "Bears: " << bears << " | Werewolves: " << werewolves 
              << " | Bandits: " << bandits << std::endl;
    std::cout << "Fights: " << fights_processed << " | Moves: " << total_moves << std::endl;
    std::cout << "\nMAP (" << GRID_SIZE << "x" << GRID_SIZE << "):" << std::endl;
    std::cout << "B=Bear, W=Werewolf, R=Bandit" << std::endl;
    
    for (const auto &row : grid) {
        std::cout << row << std::endl;
    }
}

int main(int argc, char* argv[]) {
    auto& logger = Logger::getInstance();
    bool loadFromFile = false;
    std::string loadFilename;
    
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--load") == 0 && i + 1 < argc) {
            loadFromFile = true;
            loadFilename = argv[++i];
        } else if (strcmp(argv[i], "--save") == 0 && i + 1 < argc) {
            // Сохранение будет обработано позже
        } else if (strcmp(argv[i], "--help") == 0) {
            std::cout << "Usage: " << argv[0] << " [options]\n"
                      << "Options:\n"
                      << "  --load <file>    Load NPCs from file\n"
                      << "  --save <file>    Save NPCs to file after game\n"
                      << "  --help          Show this help\n";
            return 0;
        }
    }
    
    logger.logGameStart();
    
    if (loadFromFile) {
        npcs = Serializer::loadNPCs(loadFilename);
        if (npcs.empty()) {
            std::cout << "No NPCs loaded from file, creating default..." << std::endl;
            loadFromFile = false;
        }
    }
    
    if (!loadFromFile) {
        std::srand(std::time(nullptr));
        for (int i = 0; i < 50; ++i) {
            int type = (std::rand() % 3) + 1;
            int x = std::rand() % MAP_SIZE;
            int y = std::rand() % MAP_SIZE;
            
            auto npc = NPCFactory::createNPC((NpcType)type, x, y);
            if (npc) {
                npcs.push_back(npc);
                
                std::string npcType;
                switch(type) {
                    case 1: npcType = "Bear"; break;
                    case 2: npcType = "Werewolf"; break;
                    case 3: npcType = "Bandit"; break;
                }
                logger.logSpawn(npcType, x, y);
            }
        }
    }
    
    std::cout << "=== GAME START ===" << std::endl;
    std::cout << "Created " << npcs.size() << " NPCs" << std::endl;
    if (loadFromFile) {
        std::cout << "Loaded from: " << loadFilename << std::endl;
    }
    std::cout << "Kill chain: Bear -> Bandit -> Werewolf -> Bear" << std::endl;
    std::cout << "Game duration: " << GAME_DURATION_SEC << " seconds" << std::endl;
    std::cout << "Log file: game_log.txt" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    std::thread move_thread(movement_thread_func);
    std::thread fight_thread(fight_thread_func);
    
    auto start_time = std::chrono::steady_clock::now();
    int seconds_passed = 0;
    
    while (true) {
        auto current_time = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                           current_time - start_time).count();
        
        if (elapsed >= GAME_DURATION_SEC) {
            game_running = false;
            queue_cv.notify_all();
            break;
        }
        
        if (elapsed > seconds_passed) {
            seconds_passed = elapsed;
            print_map();
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    if (move_thread.joinable())
        move_thread.join();
    if (fight_thread.joinable())
        fight_thread.join();
    
    if (argc > 2) {
        for (int i = 1; i < argc; ++i) {
            if (strcmp(argv[i], "--save") == 0 && i + 1 < argc) {
                Serializer::saveNPCs(npcs, argv[i + 1]);
                break;
            }
        }
    }
    
    Serializer::exportStatsToCSV(npcs, "game_stats.csv");
    
    int survivors = 0;
    int bears = 0, werewolves = 0, bandits = 0;
    
    {
        std::lock_guard<std::mutex> p_lock(print_mutex);
        std::cout << "\n\n=== GAME OVER ===" << std::endl;
        
        for (const auto &npc : npcs) {
            if (npc->is_alive()) {
                survivors++;
                switch (npc->type) {
                    case BearType: bears++; break;
                    case WerewolfType: werewolves++; break;
                    case BanditType: bandits++; break;
                }
            }
        }
        
        std::cout << "Total survivors: " << survivors << "/" << npcs.size() << std::endl;
        std::cout << "Bears: " << bears << " | Werewolves: " << werewolves 
                  << " | Bandits: " << bandits << std::endl;
        std::cout << "Total fights: " << fights_processed << std::endl;
        std::cout << "Total moves: " << total_moves << std::endl;
        std::cout << "\nLog saved to: game_log.txt" << std::endl;
        std::cout << "Stats saved to: game_stats.csv" << std::endl;
        
        if (survivors > 0) {
            std::cout << "\nSurvivors list:" << std::endl;
            for (const auto &npc : npcs) {
                if (npc->is_alive()) {
                    npc->print();
                    std::cout << " at (" << npc->x << ", " << npc->y << ")" << std::endl;
                }
            }
        } else {
            std::cout << "No survivors! All NPCs are dead." << std::endl;
        }
    }
    
    logger.logGameEnd(survivors, npcs.size());
    
    return 0;
}