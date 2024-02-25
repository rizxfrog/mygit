#include "cli/log.hpp"
#include "storage/file_manager.hpp"
#include <iostream>
#include <iomanip>
#include <ctime>
#include <algorithm>

namespace mygit {

Log::Log(const std::string& gitDir) : gitDir_(gitDir), objectManager_(gitDir) {
}

std::vector<LogEntry> Log::getLog(int maxCount) const {
    std::vector<LogEntry> entries;
    std::string headHash = getHeadCommit();
    
    if (!headHash.empty()) {
        getCommitHistory(headHash, entries, maxCount);
    }
    
    return entries;
}

void Log::printLog(int maxCount) const {
    auto entries = getLog(maxCount);
    
    if (entries.empty()) {
        std::cout << "没有提交记录。\n";
        return;
    }
    
    for (const auto& entry : entries) {
        std::cout << "commit " << entry.hash << "\n";
        std::cout << "Author: " << entry.author << "\n";
        
        // 格式化时间戳
        try {
            std::time_t time = std::stoll(entry.timestamp);
            std::tm* timeinfo = std::localtime(&time);
            char buffer[80];
            std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", timeinfo);
            std::cout << "Date:   " << buffer << "\n";
        } catch (...) {
            std::cout << "Date:   " << entry.timestamp << "\n";
        }
        
        std::cout << "\n    " << entry.message << "\n\n";
    }
}

std::string Log::getHeadCommit() const {
    std::string headPath = gitDir_ + "/HEAD";
    std::string content;
    
    if (!FileManager::readFile(headPath, content)) {
        return "";
    }
    
    // 移除换行符
    content.erase(std::remove(content.begin(), content.end(), '\n'), content.end());
    content.erase(std::remove(content.begin(), content.end(), '\r'), content.end());
    
    // 检查是否是引用
    if (content.find("ref: ") == 0) {
        std::string refPath = content.substr(5);
        std::string fullPath = gitDir_ + "/" + refPath;
        
        std::string refContent;
        if (FileManager::readFile(fullPath, refContent)) {
            refContent.erase(std::remove(refContent.begin(), refContent.end(), '\n'), refContent.end());
            refContent.erase(std::remove(refContent.begin(), refContent.end(), '\r'), refContent.end());
            return refContent;
        }
    } else {
        // 直接是提交哈希
        return content;
    }
    
    return "";
}

void Log::getCommitHistory(const std::string& commitHash, 
                          std::vector<LogEntry>& entries,
                          int maxCount) const {
    if (maxCount > 0 && static_cast<int>(entries.size()) >= maxCount) {
        return;
    }
    
    mygit::CommitObject commit;
    if (!objectManager_.loadCommit(commitHash, commit)) {
        return;
    }
    
    LogEntry entry;
    entry.hash = commitHash;
    entry.author = commit.author;
    entry.timestamp = commit.timestamp;
    entry.message = commit.message;
    
    entries.push_back(entry);
    
    // 递归处理父提交
    for (const auto& parentHash : commit.parentHashes) {
        getCommitHistory(parentHash, entries, maxCount);
    }
}

} // namespace mygit

