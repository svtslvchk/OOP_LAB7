#include <iostream>
#include <memory>
#include <mutex>
#include <ostream>
#include <algorithm>
#include <string>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <queue>
#include <random>
#include <shared_mutex>
#include "includes/factory.hpp"
#include "includes/fight.hpp"
#include "includes/npc.hpp"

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

int roll_dice() {
  static thread_local std::mt19937 gen(std::random_device{}());
  std::uniform_int_distribution<> dis(1, 6);
  return dis(gen);
}

void movement_thread_func() {
  while (game_running) {
    {
      std::shared_lock<std::shared_mutex> lock(npc_mutex);

      for (auto &npc : npcs) {
        if (npc->is_alive()) {
          npc->move(MAP_SIZE, MAP_SIZE);
        }
      }

      for (auto &attacker : npcs) {
        for (auto &defender : npcs) {
          if (attacker != defender && attacker->is_alive() && defender->is_alive()) {
            if (attacker->is_close(defender)) {
              std::lock_guard<std::mutex> q_lock(queue_mutex);
              fight_queue.push({attacker, defender});
              queue_cv.notify_one();
            }
          }
        }
      }
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
  }
}

void fight_thread_func() {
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

        {
          std::lock_guard<std::mutex> p_lock(print_mutex);
          std::cout << "fight: ";
          event.attacker->print();
          std::cout << " attacks ";
          event.defender->print();
          std::cout << " (atk=" << attack_roll << " vs def=" << defence_roll << ")";
        }

        if (attack_roll > defence_roll) {
          event.defender->alive = false;
          {
            std::lock_guard<std::mutex> p_lock(print_mutex);
            std::cout << " -> killed" << std::endl;
          }
        } else {
          std::lock_guard<std::mutex> p_lock(print_mutex);
          std::cout << " -> missed" << std::endl;
        }
      }
    }
  }
}

void print_map() {
  std::shared_lock<std::shared_mutex> lock(npc_mutex);
  std::lock_guard<std::mutex> p_lock(print_mutex);

  const int GRID_SCALE = 5;
  const int GRID_SIZE = 20;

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

  std::cout << "\n=== DUNGEON MAP ===" << std::endl;
  for (const auto &row : grid) {
    std::cout << row << "\n";
  }
  std::cout << "B=Bear, W=Werewolf, R=Bandit" << std::endl;
  std::cout << "===================\n";
}

int main() {
  std::srand(std::time(nullptr));

  for (int i = 0; i < 50; ++i) {
    int type = (std::rand() % 3) + 1;
    int x = std::rand() % MAP_SIZE;
    int y = std::rand() % MAP_SIZE;

    auto npc = NPCFactory::createNPC((NpcType)type, x, y);
    if (npc)
      npcs.push_back(npc);
  }

  std::cout << "=== GAME START ===" << std::endl;
  std::cout << "Created 50 NPCs (Bear, Werewolf, Bandit)" << std::endl;
  std::cout << "Kill chain: Bear -> Bandit -> Werewolf -> Bear" << std::endl;
  std::cout << "Game duration: " << GAME_DURATION_SEC << " seconds" << std::endl;
  std::this_thread::sleep_for(std::chrono::seconds(2));
  std::thread move_thread(movement_thread_func);
  std::thread fight_thread(fight_thread_func);
  auto start_time = std::chrono::steady_clock::now();

  while (true) {
    auto current_time = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(current_time - start_time).count();
    if (elapsed >= GAME_DURATION_SEC) {
      game_running = false;
      queue_cv.notify_all();
      break;
    }

    print_map();
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }

  if (move_thread.joinable())
    move_thread.join();
  if (fight_thread.joinable())
    fight_thread.join();

  std::cout << "\n=== GAME OVER ===" << std::endl;
  int survivors = std::count_if(npcs.begin(), npcs.end(), [](const auto &n) { return n->is_alive(); });

  std::cout << "Survivors count: " << survivors << "\n";

  if (survivors > 0) {
    std::cout << "\nSurvivors list:" << std::endl;
    for (const auto &npc : npcs) {
      if (npc->is_alive()) {
        npc->print();
        std::cout << " at (" << npc->x << ", " << npc->y << ")\n";
      }
    }
  }

  return 0;
}