#include "core/commit.hpp"
#include "storage/file_manager.hpp"
#include <sstream>
#include <fstream>
#include <chrono>
#include <iomanip>
#include <map>
#include <algorithm>

namespace mygit {

Commit::Commit(const std::string& gitDir) 
    : gitDir_(gitDir), objectManager_(gitDir), add_(gitDir) {
}

std::string Commit::createCommit(const std::string& message, const std::string& author) {
    // 从暂存区构建 Tree
    std::string treeHash = buildTreeFromIndex();
    if (treeHash.empty()) {
        return "";
    }
    
    // 创建 Commit 对象
    mygit::CommitObject commit;
    commit.treeHash = treeHash;
    commit.message = message;
    commit.author = author;
    commit.committer = author;
    commit.timestamp = getCurrentTimestamp();
    
    // 获取父提交
    std::string parentHash = getHeadCommit();
    if (!parentHash.empty()) {
        commit.parentHashes.push_back(parentHash);
    }
    
    // 存储 Commit 对象
    std::string commitHash = objectManager_.storeCommit(commit);
    
    // 更新 HEAD 和分支引用
    std::string branch = getCurrentBranch();
    if (!branch.empty()) {
        updateBranchRef(branch, commitHash);
    }
    updateHead(commitHash);
    
    return commitHash;
}

std::string Commit::getHeadCommit() const {
    std::string headPath = gitDir_ + "/HEAD";
    std::string content;
    
    if (!FileManager::readFile(headPath, content)) {
        return "";
    }
    
    // 移除换行符
    content.erase(std::remove(content.begin(), content.end(), '\n'), content.end());
    content.erase(std::remove(content.begin(), content.end(), '\r'), content.end());
    
    // 检查是否是引用（ref: refs/heads/master）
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

std::string Commit::getCurrentBranch() const {
    std::string headPath = gitDir_ + "/HEAD";
    std::string content;
    
    if (!FileManager::readFile(headPath, content)) {
        return "";
    }
    
    // 移除换行符
    content.erase(std::remove(content.begin(), content.end(), '\n'), content.end());
    content.erase(std::remove(content.begin(), content.end(), '\r'), content.end());
    
    if (content.find("ref: refs/heads/") == 0) {
        return content.substr(16);
    }
    
    return "";
}

std::string Commit::buildTreeFromIndex() {
    // 获取暂存区文件列表
    auto stagedFiles = add_.getStagedFiles();
    
    if (stagedFiles.empty()) {
        return "";
    }
    
    // 转换为 map 以便处理
    std::map<std::string, std::string> files;
    for (const auto& [path, hash] : stagedFiles) {
        files[path] = hash;
    }
    
    return buildTreeRecursive(files, "");
}

std::string Commit::buildTreeRecursive(const std::map<std::string, std::string>& files, 
                                       const std::string& prefix) {
    Tree tree;
    
    // 按路径分组
    std::map<std::string, std::vector<std::pair<std::string, std::string>>> dirs;
    std::vector<std::pair<std::string, std::string>> currentFiles;
    
    for (const auto& [path, hash] : files) {
        if (prefix.empty() || path.find(prefix) == 0) {
            std::string relativePath = prefix.empty() ? path : path.substr(prefix.length() + 1);
            
            size_t slashPos = relativePath.find('/');
            if (slashPos == std::string::npos) {
                // 当前目录的文件
                currentFiles.emplace_back(relativePath, hash);
            } else {
                // 子目录
                std::string dirName = relativePath.substr(0, slashPos);
                std::string newPrefix = prefix.empty() ? dirName : prefix + "/" + dirName;
                dirs[dirName].emplace_back(path, hash);
            }
        }
    }
    
    // 添加当前目录的文件
    for (const auto& [name, hash] : currentFiles) {
        TreeEntry entry;
        entry.mode = "100644"; // 普通文件
        entry.name = name;
        entry.hash = hash;
        tree.entries.push_back(entry);
    }
    
    // 递归处理子目录
    for (const auto& [dirName, dirFiles] : dirs) {
        std::string newPrefix = prefix.empty() ? dirName : prefix + "/" + dirName;
        std::string subTreeHash = buildTreeRecursive(files, newPrefix);
        
        TreeEntry entry;
        entry.mode = "40000"; // 目录
        entry.name = dirName;
        entry.hash = subTreeHash;
        tree.entries.push_back(entry);
    }
    
    // 按名称排序（Git 要求）
    std::sort(tree.entries.begin(), tree.entries.end(), 
              [](const TreeEntry& a, const TreeEntry& b) {
                  return a.name < b.name;
              });
    
    // 存储 Tree 对象
    return objectManager_.storeTree(tree);
}

bool Commit::updateHead(const std::string& commitHash) {
    std::string headPath = gitDir_ + "/HEAD";
    std::string content;
    
    // 读取当前 HEAD
    if (FileManager::readFile(headPath, content)) {
        content.erase(std::remove(content.begin(), content.end(), '\n'), content.end());
        content.erase(std::remove(content.begin(), content.end(), '\r'), content.end());
        
        // 如果是引用，更新引用文件
        if (content.find("ref: ") == 0) {
            std::string refPath = content.substr(5);
            std::string fullPath = gitDir_ + "/" + refPath;
            return FileManager::writeFile(fullPath, commitHash + "\n");
        }
    }
    
    // 直接更新 HEAD
    return FileManager::writeFile(headPath, commitHash + "\n");
}

bool Commit::updateBranchRef(const std::string& branchName, const std::string& commitHash) {
    std::string refPath = gitDir_ + "/refs/heads/" + branchName;
    return FileManager::writeFile(refPath, commitHash + "\n");
}

std::string Commit::getCurrentTimestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    
    std::ostringstream ss;
    ss << time;
    return ss.str();
}

} // namespace mygit

