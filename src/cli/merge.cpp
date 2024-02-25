#include "cli/merge.hpp"
#include "core/commit.hpp"
#include "storage/hash_manager.hpp"
#include "storage/file_manager.hpp"
#include <iostream>
#include <algorithm>
#include <set>
#include <map>
#include <sstream>
#include <filesystem>

namespace mygit {

Merge::Merge(const std::string& gitDir) : gitDir_(gitDir), objectManager_(gitDir) {
}

MergeResult Merge::mergeBranch(const std::string& branchName) {
    MergeResult result;
    result.success = false;
    result.hasConflicts = false;
    
    // 获取两个分支的提交
    std::string ourCommit = getHeadCommit();
    std::string theirCommit = getBranchCommit(branchName);
    
    if (ourCommit.empty()) {
        std::cerr << "错误：当前分支没有提交记录。\n";
        return result;
    }
    
    if (theirCommit.empty()) {
        std::cerr << "错误：分支 '" << branchName << "' 不存在或没有提交记录。\n";
        return result;
    }
    
    // 如果两个提交相同，无需合并
    if (ourCommit == theirCommit) {
        std::cout << "已经是最新的，无需合并。\n";
        result.success = true;
        return result;
    }
    
    // 查找共同祖先
    std::string baseCommit = findCommonAncestor(ourCommit, theirCommit);
    if (baseCommit.empty()) {
        baseCommit = ourCommit; // 如果没有共同祖先，使用当前提交作为基础
    }
    
    // 加载三个提交的 Tree
    mygit::CommitObject ourCommitObj, theirCommitObj, baseCommitObj;
    if (!objectManager_.loadCommit(ourCommit, ourCommitObj) ||
        !objectManager_.loadCommit(theirCommit, theirCommitObj) ||
        !objectManager_.loadCommit(baseCommit, baseCommitObj)) {
        std::cerr << "错误：无法加载提交对象。\n";
        return result;
    }
    
    // 获取文件列表
    std::map<std::string, std::string> baseFiles, ourFiles, theirFiles;
    getFilesFromTree(baseCommitObj.treeHash, "", baseFiles);
    getFilesFromTree(ourCommitObj.treeHash, "", ourFiles);
    getFilesFromTree(theirCommitObj.treeHash, "", theirFiles);
    
    // 收集所有文件路径
    std::set<std::string> allPaths;
    for (const auto& [path, _] : baseFiles) allPaths.insert(path);
    for (const auto& [path, _] : ourFiles) allPaths.insert(path);
    for (const auto& [path, _] : theirFiles) allPaths.insert(path);
    
    // 执行三路合并
    std::map<std::string, std::string> mergedFiles;
    std::vector<std::string> conflictFiles;
    
    for (const auto& path : allPaths) {
        // 获取文件内容
        std::string baseContent, ourContent, theirContent;
        
        if (baseFiles.find(path) != baseFiles.end()) {
            Blob blob;
            if (objectManager_.loadBlob(baseFiles[path], blob)) {
                baseContent = std::string(blob.data.begin(), blob.data.end());
            }
        }
        
        if (ourFiles.find(path) != ourFiles.end()) {
            Blob blob;
            if (objectManager_.loadBlob(ourFiles[path], blob)) {
                ourContent = std::string(blob.data.begin(), blob.data.end());
            }
        }
        
        if (theirFiles.find(path) != theirFiles.end()) {
            Blob blob;
            if (objectManager_.loadBlob(theirFiles[path], blob)) {
                theirContent = std::string(blob.data.begin(), blob.data.end());
            }
        }
        
        // 合并文件
        std::string mergedContent = mergeFileContent(baseContent, ourContent, theirContent, path);
        
        if (hasConflict(mergedContent)) {
            conflictFiles.push_back(path);
            result.hasConflicts = true;
        }
        
        mergedFiles[path] = mergedContent;
    }
    
    // 应用合并结果
    if (!applyMerge(mergedFiles, conflictFiles)) {
        std::cerr << "错误：无法应用合并结果。\n";
        return result;
    }
    
    result.conflictFiles = conflictFiles;
    result.success = true;
    
    if (result.hasConflicts) {
        std::cout << "合并冲突！以下文件需要手动解决冲突：\n";
        for (const auto& file : conflictFiles) {
            std::cout << "  " << file << "\n";
        }
    } else {
        std::cout << "合并成功。\n";
    }
    
    return result;
}

std::string Merge::getBranchCommit(const std::string& branchName) const {
    std::string refPath = gitDir_ + "/refs/heads/" + branchName;
    std::string content;
    
    if (!FileManager::readFile(refPath, content)) {
        return "";
    }
    
    content.erase(std::remove(content.begin(), content.end(), '\n'), content.end());
    content.erase(std::remove(content.begin(), content.end(), '\r'), content.end());
    return content;
}

std::string Merge::getHeadCommit() const {
    std::string headPath = gitDir_ + "/HEAD";
    std::string content;
    
    if (!FileManager::readFile(headPath, content)) {
        return "";
    }
    
    content.erase(std::remove(content.begin(), content.end(), '\n'), content.end());
    content.erase(std::remove(content.begin(), content.end(), '\r'), content.end());
    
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
        return content;
    }
    
    return "";
}

std::string Merge::findCommonAncestor(const std::string& commit1, const std::string& commit2) const {
    std::vector<std::string> ancestors1, ancestors2;
    getAncestors(commit1, ancestors1);
    getAncestors(commit2, ancestors2);
    
    // 查找第一个共同祖先
    for (const auto& ancestor : ancestors1) {
        if (std::find(ancestors2.begin(), ancestors2.end(), ancestor) != ancestors2.end()) {
            return ancestor;
        }
    }
    
    return "";
}

void Merge::getAncestors(const std::string& commitHash, std::vector<std::string>& ancestors) const {
    mygit::CommitObject commit;
    if (!objectManager_.loadCommit(commitHash, commit)) {
        return;
    }
    
    ancestors.push_back(commitHash);
    
    for (const auto& parentHash : commit.parentHashes) {
        getAncestors(parentHash, ancestors);
    }
}

void Merge::getFilesFromTree(const std::string& treeHash, 
                            const std::string& prefix,
                            std::map<std::string, std::string>& files) const {
    Tree tree;
    if (!objectManager_.loadTree(treeHash, tree)) {
        return;
    }
    
    for (const auto& entry : tree.entries) {
        std::string fullPath = prefix.empty() ? entry.name : prefix + "/" + entry.name;
        
        if (entry.mode == "40000") {
            // 目录，递归处理
            getFilesFromTree(entry.hash, fullPath, files);
        } else {
            // 文件
            files[fullPath] = entry.hash;
        }
    }
}

std::string Merge::mergeFileContent(const std::string& baseContent,
                                   const std::string& oursContent,
                                   const std::string& theirsContent,
                                   const std::string& filepath) const {
    // 如果基础、我们的和他们的都相同，返回任意一个
    if (baseContent == oursContent && baseContent == theirsContent) {
        return oursContent;
    }
    
    // 如果基础等于我们的，使用他们的
    if (baseContent == oursContent) {
        return theirsContent;
    }
    
    // 如果基础等于他们的，使用我们的
    if (baseContent == theirsContent) {
        return oursContent;
    }
    
    // 如果我们的等于他们的，使用我们的
    if (oursContent == theirsContent) {
        return oursContent;
    }
    
    // 冲突：生成冲突标记
    std::ostringstream ss;
    ss << "<<<<<<< HEAD\n";
    ss << oursContent;
    ss << "=======\n";
    ss << theirsContent;
    ss << ">>>>>>> " << filepath << "\n";
    
    return ss.str();
}

bool Merge::hasConflict(const std::string& mergedContent) const {
    return mergedContent.find("<<<<<<<") != std::string::npos;
}

bool Merge::applyMerge(const std::map<std::string, std::string>& mergedFiles,
                      const std::vector<std::string>& conflictFiles) const {
    std::filesystem::path gitPath = std::filesystem::absolute(gitDir_).parent_path();
    
    for (const auto& [path, content] : mergedFiles) {
        std::filesystem::path filePath = gitPath / path;
        
        // 确保目录存在
        if (filePath.has_parent_path()) {
            FileManager::createDirectories(filePath.parent_path().string());
        }
        
        // 写入文件
        if (!FileManager::writeFile(filePath.string(), content)) {
            return false;
        }
    }
    
    return true;
}

} // namespace mygit

