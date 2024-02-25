#include "cli/branch.hpp"
#include "storage/file_manager.hpp"
#include <filesystem>
#include <iostream>
#include <algorithm>

namespace mygit {

Branch::Branch(const std::string& gitDir) : gitDir_(gitDir) {
}

bool Branch::createBranch(const std::string& branchName) {
    std::string refPath = getBranchRefPath(branchName);
    
    // 检查分支是否已存在
    if (FileManager::exists(refPath)) {
        std::cerr << "错误：分支 '" << branchName << "' 已存在。\n";
        return false;
    }
    
    // 获取当前 HEAD 提交
    std::string commitHash = getHeadCommit();
    if (commitHash.empty()) {
        std::cerr << "错误：无法创建分支，没有提交记录。\n";
        return false;
    }
    
    // 创建分支引用
    return FileManager::writeFile(refPath, commitHash + "\n");
}

bool Branch::checkoutBranch(const std::string& branchName) {
    std::string refPath = getBranchRefPath(branchName);
    
    // 检查分支是否存在
    if (!FileManager::exists(refPath)) {
        std::cerr << "错误：分支 '" << branchName << "' 不存在。\n";
        return false;
    }
    
    // 更新 HEAD
    std::string headPath = gitDir_ + "/HEAD";
    std::string content = "ref: refs/heads/" + branchName + "\n";
    
    if (!FileManager::writeFile(headPath, content)) {
        std::cerr << "错误：无法切换分支。\n";
        return false;
    }
    
    std::cout << "已切换到分支 '" << branchName << "'\n";
    return true;
}

std::vector<std::string> Branch::listBranches() const {
    std::vector<std::string> branches;
    
    std::string headsDir = gitDir_ + "/refs/heads";
    if (!FileManager::exists(headsDir)) {
        return branches;
    }
    
    try {
        for (const auto& entry : std::filesystem::directory_iterator(headsDir)) {
            if (entry.is_regular_file()) {
                branches.push_back(entry.path().filename().string());
            }
        }
    } catch (const std::filesystem::filesystem_error&) {
        // 忽略错误
    }
    
    std::sort(branches.begin(), branches.end());
    return branches;
}

std::string Branch::getCurrentBranch() const {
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

bool Branch::deleteBranch(const std::string& branchName) {
    std::string currentBranch = getCurrentBranch();
    
    if (branchName == currentBranch) {
        std::cerr << "错误：无法删除当前分支 '" << branchName << "'。\n";
        return false;
    }
    
    std::string refPath = getBranchRefPath(branchName);
    
    if (!FileManager::exists(refPath)) {
        std::cerr << "错误：分支 '" << branchName << "' 不存在。\n";
        return false;
    }
    
    return FileManager::remove(refPath);
}

std::string Branch::getBranchRefPath(const std::string& branchName) const {
    return gitDir_ + "/refs/heads/" + branchName;
}

std::string Branch::getHeadCommit() const {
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

} // namespace mygit

