#include "../includes/entities.hpp"
#include "../includes/factory.hpp"
#include "../includes/fight.hpp"
#include "../includes/npc.hpp"
#include "../includes/visitor.hpp"
#include <gtest/gtest.h>
#include <memory>

TEST(FactoryTest, CreateNPC) {
    auto bear = NPCFactory::createNPC(BearType, 10, 20);
    ASSERT_NE(bear, nullptr);
    EXPECT_EQ(bear->type, BearType);
    EXPECT_EQ(bear->x, 10);
    EXPECT_EQ(bear->y, 20);
    EXPECT_EQ(bear->move_distance, 5);    
    EXPECT_EQ(bear->kill_distance, 10);   

    auto werewolf = NPCFactory::createNPC(WerewolfType, 0, 0);
    ASSERT_NE(werewolf, nullptr);
    EXPECT_EQ(werewolf->type, WerewolfType);
    EXPECT_EQ(werewolf->move_distance, 40);   
    EXPECT_EQ(werewolf->kill_distance, 5);    
    auto bandit = NPCFactory::createNPC(BanditType, 5, 5);
    ASSERT_NE(bandit, nullptr);
    EXPECT_EQ(bandit->type, BanditType);
    EXPECT_EQ(bandit->move_distance, 10);   
    EXPECT_EQ(bandit->kill_distance, 10);  

    auto unknown = NPCFactory::createNPC(Unknown, 0, 0);
    EXPECT_EQ(unknown, nullptr);
}

TEST(FightTest, BearCanKillBandit) {
    auto bear = std::make_shared<Bear>(0, 0);
    auto bandit = std::make_shared<Bandit>(0, 0);
    
    FightVisitor visitor(bear);
    bandit->accept(visitor);
    EXPECT_TRUE(visitor.fight_allowed) << "Bear should be able to kill Bandit";
}

TEST(FightTest, BearCannotKillWerewolf) {
    auto bear = std::make_shared<Bear>(0, 0);
    auto werewolf = std::make_shared<Werewolf>(0, 0);
    FightVisitor visitor(bear);
    werewolf->accept(visitor);
    EXPECT_FALSE(visitor.fight_allowed) << "Bear should NOT be able to kill Werewolf";
}

TEST(FightTest, WerewolfCanKillBear) {
    auto werewolf = std::make_shared<Werewolf>(0, 0);
    auto bear = std::make_shared<Bear>(0, 0);
    FightVisitor visitor(werewolf);
    bear->accept(visitor);
    EXPECT_TRUE(visitor.fight_allowed) << "Werewolf should be able to kill Bear";
}

TEST(FightTest, WerewolfCannotKillBandit) {
    auto werewolf = std::make_shared<Werewolf>(0, 0);
    auto bandit = std::make_shared<Bandit>(0, 0);
    FightVisitor visitor(werewolf);
    bandit->accept(visitor);
    EXPECT_FALSE(visitor.fight_allowed) << "Werewolf should NOT be able to kill Bandit";
}

TEST(FightTest, BanditCanKillWerewolf) {
    auto bandit = std::make_shared<Bandit>(0, 0);
    auto werewolf = std::make_shared<Werewolf>(0, 0);
    FightVisitor visitor(bandit);
    werewolf->accept(visitor);
    EXPECT_TRUE(visitor.fight_allowed) << "Bandit should be able to kill Werewolf";
}

TEST(FightTest, BanditCannotKillBear) {
    auto bandit = std::make_shared<Bandit>(0, 0);
    auto bear = std::make_shared<Bear>(0, 0);
    FightVisitor visitor(bandit);
    bear->accept(visitor);
    EXPECT_FALSE(visitor.fight_allowed) << "Bandit should NOT be able to kill Bear";
}

TEST(FightTest, SelfCannotKillSelf) {
    auto bear1 = std::make_shared<Bear>(0, 0);
    auto bear2 = std::make_shared<Bear>(0, 0);
    FightVisitor visitor(bear1);
    bear2->accept(visitor);
    EXPECT_FALSE(visitor.fight_allowed) << "Bear should NOT be able to kill another Bear";
    auto werewolf1 = std::make_shared<Werewolf>(0, 0);
    auto werewolf2 = std::make_shared<Werewolf>(0, 0);
    FightVisitor visitor2(werewolf1);
    werewolf2->accept(visitor2);
    EXPECT_FALSE(visitor2.fight_allowed) << "Werewolf should NOT be able to kill another Werewolf";
    auto bandit1 = std::make_shared<Bandit>(0, 0);
    auto bandit2 = std::make_shared<Bandit>(0, 0);
    FightVisitor visitor3(bandit1);
    bandit2->accept(visitor3);
    EXPECT_FALSE(visitor3.fight_allowed) << "Bandit should NOT be able to kill another Bandit";
}

TEST(DistanceTest, DistanceCheck) {
    auto attacker = std::make_shared<Bear>(10, 10);
    auto victimClose = std::make_shared<Bandit>(10, 15); 
    EXPECT_TRUE(attacker->is_close(victimClose)) << "Should be close (distance 5 < kill 10)";
    auto victimEdge = std::make_shared<Bandit>(20, 10); 
    EXPECT_TRUE(attacker->is_close(victimEdge)) << "Should be close (distance 10 == kill 10)";
    auto victimFar = std::make_shared<Bandit>(21, 10); 
    EXPECT_FALSE(attacker->is_close(victimFar)) << "Should NOT be close (distance 11 > kill 10)";
}

TEST(DistanceTest, DifferentKillRanges) {
    auto werewolf = std::make_shared<Werewolf>(0, 0);
    auto targetClose = std::make_shared<Bear>(4, 0); 
    auto targetFar = std::make_shared<Bear>(6, 0);   
    EXPECT_TRUE(werewolf->is_close(targetClose)) << "Werewolf should see target at distance 4";
    EXPECT_FALSE(werewolf->is_close(targetFar)) << "Werewolf should NOT see target at distance 6";
    auto bandit = std::make_shared<Bandit>(0, 0);
    auto targetMedium = std::make_shared<Werewolf>(7, 0); 
    EXPECT_TRUE(bandit->is_close(targetMedium)) << "Bandit should see target at distance 7";
}

TEST(MovementTest, BoundaryCheck) {
    auto npc = std::make_shared<Bear>(50, 50);

    for (int i = 0; i < 50; ++i) {
        int old_x = npc->x;
        int old_y = npc->y;
        npc->move(100, 100);
        EXPECT_GE(npc->x, 0) << "x should be >= 0 after move " << i;
        EXPECT_GE(npc->y, 0) << "y should be >= 0 after move " << i;
        EXPECT_LE(npc->x, 100) << "x should be <= 100 after move " << i;
        EXPECT_LE(npc->y, 100) << "y should be <= 100 after move " << i;
        int dx = std::abs(npc->x - old_x);
        int dy = std::abs(npc->y - old_y);
        EXPECT_LE(dx, npc->move_distance) << "Movement in x should be within move_distance";
        EXPECT_LE(dy, npc->move_distance) << "Movement in y should be within move_distance";
    }
}

TEST(MovementTest, DifferentMoveRanges) {
    auto bear = std::make_shared<Bear>(50, 50);
    bear->move(100, 100);
    EXPECT_GE(bear->x, 45) << "Bear shouldn't move too far left";
    EXPECT_LE(bear->x, 55) << "Bear shouldn't move too far right";
    
    auto werewolf = std::make_shared<Werewolf>(50, 50);
    werewolf->move(100, 100);
    EXPECT_GE(werewolf->x, 10) << "Werewolf can move far left";
    EXPECT_LE(werewolf->x, 90) << "Werewolf can move far right";
    
    auto bandit = std::make_shared<Bandit>(50, 50);
    bandit->move(100, 100);
    EXPECT_GE(bandit->x, 40) << "Bandit move range check left";
    EXPECT_LE(bandit->x, 60) << "Bandit move range check right";
}

TEST(LifeDeathTest, AliveState) {
    auto npc = std::make_shared<Bear>(0, 0);
    EXPECT_TRUE(npc->is_alive()) << "New NPC should be alive";
    npc->alive = false;
    EXPECT_FALSE(npc->is_alive()) << "NPC should be dead after setting alive to false";
    EXPECT_EQ(npc->type, BearType) << "Type should remain Bear";
}

TEST(PrintTest, PrintOutput) {
    auto bear = std::make_shared<Bear>(0, 0);
    auto werewolf = std::make_shared<Werewolf>(0, 0);
    auto bandit = std::make_shared<Bandit>(0, 0);
    
    std::stringstream ss1;
    auto old_buf = std::cout.rdbuf(ss1.rdbuf());
    bear->print();
    std::cout.rdbuf(old_buf);
    EXPECT_EQ(ss1.str(), "Bear") << "Bear should print 'Bear'";
    
    std::stringstream ss2;
    old_buf = std::cout.rdbuf(ss2.rdbuf());
    werewolf->print();
    std::cout.rdbuf(old_buf);
    EXPECT_EQ(ss2.str(), "Werewolf") << "Werewolf should print 'Werewolf'";
    
    std::stringstream ss3;
    old_buf = std::cout.rdbuf(ss3.rdbuf());
    bandit->print();
    std::cout.rdbuf(old_buf);
    EXPECT_EQ(ss3.str(), "Bandit") << "Bandit should print 'Bandit'";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}