#pragma once
#include <fstream>
#include <mutex>
#include <string>
#include <iostream>
#include <iomanip>
#include <chrono>
#include <sstream>

class Logger {
private:
    std::ofstream logfile;
    std::mutex log_mutex;
    std::string filename;
    
    static Logger* instance;
    Logger(const std::string& logname = "game_log.txt") : filename(logname) {
        logfile.open(filename, std::ios::app);
        if (!logfile.is_open()) {
            std::cerr << "Failed to open log file: " << filename << std::endl;
        }
    }
    
public:
    ~Logger() {
        if (logfile.is_open()) {
            logfile.close();
        }
    }
    
    static Logger& getInstance() {
        static Logger instance;
        return instance;
    }
    
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    std::string getCurrentTime() {
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;
        
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
        ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
        return ss.str();
    }
    
    void log(const std::string& message, bool toConsole = true) {
        std::lock_guard<std::mutex> lock(log_mutex);
        std::string timestamp = getCurrentTime();
        std::string fullMessage = "[" + timestamp + "] " + message;
        
        if (logfile.is_open()) {
            logfile << fullMessage << std::endl;
            logfile.flush();
        }
        
        if (toConsole) {
            std::lock_guard<std::mutex> cout_lock(getCoutMutex());
            std::cout << fullMessage << std::endl;
        }
    }
    
    void logFight(const std::string& attacker, const std::string& defender, 
                  int attackRoll, int defenseRoll, bool killed) {
        std::stringstream ss;
        ss << "FIGHT: " << attacker << " [" << attackRoll 
           << "] vs " << defender << " [" << defenseRoll << "] -> ";
        ss << (killed ? "KILLED" : "SURVIVED");
        log(ss.str());
    }
    
    void logMovement(const std::string& npcName, int oldX, int oldY, int newX, int newY) {
        std::stringstream ss;
        ss << "MOVE: " << npcName << " from (" << oldX << "," << oldY 
           << ") to (" << newX << "," << newY << ")";
        log(ss.str(), false);  
    }
    
    void logSpawn(const std::string& npcType, int x, int y) {
        std::stringstream ss;
        ss << "SPAWN: " << npcType << " at (" << x << "," << y << ")";
        log(ss.str(), false);
    }
    
    void logDeath(const std::string& npcName) {
        std::stringstream ss;
        ss << "DEATH: " << npcName << " was killed";
        log(ss.str());
    }
    
    void logGameStart() {
        log("=== GAME START ===");
    }
    
    void logGameEnd(int survivors, int total) {
        std::stringstream ss;
        ss << "=== GAME END === Survivors: " << survivors << "/" << total;
        log(ss.str());
    }
    
    static std::mutex& getCoutMutex() {
        static std::mutex mtx;
        return mtx;
    }
};