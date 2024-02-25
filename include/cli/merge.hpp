#pragma once

#include <string>
#include <vector>
#include "storage/object_manager.hpp"
#include "storage/file_manager.hpp"

namespace mygit {

struct MergeResult {
    bool success;
    bool hasConflicts;
    std::vector<std::string> conflictFiles;
    std::string mergeCommitHash;
};

class Merge {
public:
    explicit Merge(const std::string& gitDir);
    
    // 合并分支
    MergeResult mergeBranch(const std::string& branchName);
    
private:
    std::string gitDir_;
    ObjectManager objectManager_;
    
    // 获取分支的提交哈希
    std::string getBranchCommit(const std::string& branchName) const;
    
    // 获取当前 HEAD 提交哈希
    std::string getHeadCommit() const;
    
    // 查找共同祖先
    std::string findCommonAncestor(const std::string& commit1, const std::string& commit2) const;
    
    // 获取提交的所有祖先
    void getAncestors(const std::string& commitHash, std::vector<std::string>& ancestors) const;
    
    // 从 Tree 获取文件内容
    void getFilesFromTree(const std::string& treeHash, 
                         const std::string& prefix,
                         std::map<std::string, std::string>& files) const;
    
    // 合并文件内容（三路合并）
    std::string mergeFileContent(const std::string& baseContent,
                                 const std::string& oursContent,
                                 const std::string& theirsContent,
                                 const std::string& filepath) const;
    
    // 检测是否有冲突
    bool hasConflict(const std::string& mergedContent) const;
    
    // 应用合并结果到工作区
    bool applyMerge(const std::map<std::string, std::string>& mergedFiles,
                   const std::vector<std::string>& conflictFiles) const;
};

} // namespace mygit

