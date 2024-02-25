#pragma once

#include <string>
#include <vector>

namespace mygit {

class Branch {
public:
    explicit Branch(const std::string& gitDir);
    
    // 创建新分支
    bool createBranch(const std::string& branchName);
    
    // 切换分支
    bool checkoutBranch(const std::string& branchName);
    
    // 列出所有分支
    std::vector<std::string> listBranches() const;
    
    // 获取当前分支名
    std::string getCurrentBranch() const;
    
    // 删除分支
    bool deleteBranch(const std::string& branchName);
    
private:
    std::string gitDir_;
    
    // 获取分支引用路径
    std::string getBranchRefPath(const std::string& branchName) const;
    
    // 获取当前 HEAD 提交哈希
    std::string getHeadCommit() const;
};

} // namespace mygit

