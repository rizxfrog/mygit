#pragma once

#include <string>
#include "storage/object_manager.hpp"
#include "core/add.hpp"

namespace mygit {

class Commit {
public:
    explicit Commit(const std::string& gitDir);
    
    // 创建提交
    std::string createCommit(const std::string& message, const std::string& author);
    
    // 获取当前 HEAD 提交哈希
    std::string getHeadCommit() const;
    
    // 获取当前分支名
    std::string getCurrentBranch() const;
    
private:
    std::string gitDir_;
    ObjectManager objectManager_;
    Add add_;
    
    // 从暂存区构建 Tree 对象
    std::string buildTreeFromIndex();
    
    // 递归构建 Tree（处理子目录）
    std::string buildTreeRecursive(const std::map<std::string, std::string>& files, 
                                    const std::string& prefix);
    
    // 更新 HEAD 引用
    bool updateHead(const std::string& commitHash);
    
    // 更新分支引用
    bool updateBranchRef(const std::string& branchName, const std::string& commitHash);
    
    // 获取当前时间戳
    std::string getCurrentTimestamp() const;
};

} // namespace mygit

