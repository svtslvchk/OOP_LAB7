#pragma once
#include "entities.hpp"
#include "npc.hpp"
#include <cstddef>
#include <memory>

class NPCFactory {
public:
  static std::shared_ptr<NPC> createNPC(NpcType type, int x, int y) {
    switch (type) {
    case BearType:
      return std::make_shared<Bear>(x, y);
    case WerewolfType:      
      return std::make_shared<Werewolf>(x, y);
    case BanditType:        
      return std::make_shared<Bandit>(x, y);
    default:
      return nullptr;
    }
  }
};