#pragma once

#include <string>
#include <vector>
#include "storage/object_manager.hpp"

namespace mygit {

struct LogEntry {
    std::string hash;
    std::string author;
    std::string timestamp;
    std::string message;
};

class Log {
public:
    explicit Log(const std::string& gitDir);
    
    // 获取提交历史
    std::vector<LogEntry> getLog(int maxCount = -1) const;
    
    // 打印提交历史
    void printLog(int maxCount = -1) const;
    
private:
    std::string gitDir_;
    ObjectManager objectManager_;
    
    // 获取 HEAD 提交哈希
    std::string getHeadCommit() const;
    
    // 递归获取提交历史
    void getCommitHistory(const std::string& commitHash, 
                         std::vector<LogEntry>& entries,
                         int maxCount) const;
};

} // namespace mygit

