#include "core/status.hpp"
#include "core/commit.hpp"
#include "storage/hash_manager.hpp"
#include <iostream>
#include <algorithm>
#include <set>
#include <map>

namespace mygit {

Status::Status(const std::string& gitDir) 
    : gitDir_(gitDir), objectManager_(gitDir), add_(gitDir) {
}

std::vector<FileStatus> Status::getStatus() const {
    std::vector<FileStatus> result;
    
    auto workingFiles = getWorkingTreeFiles();
    auto stagedFiles = getStagedFiles();
    auto headFiles = getHeadFiles();
    
    // 检查所有文件
    std::set<std::string> allPaths;
    for (const auto& [path, _] : workingFiles) allPaths.insert(path);
    for (const auto& [path, _] : stagedFiles) allPaths.insert(path);
    for (const auto& [path, _] : headFiles) allPaths.insert(path);
    
    for (const auto& path : allPaths) {
        FileStatus fileStatus;
        fileStatus.path = path;
        
        bool inWorking = workingFiles.find(path) != workingFiles.end();
        bool inStaged = stagedFiles.find(path) != stagedFiles.end();
        bool inHead = headFiles.find(path) != headFiles.end();
        
        std::string workingHash = inWorking ? workingFiles.at(path) : "";
        std::string stagedHash = inStaged ? stagedFiles.at(path) : "";
        std::string headHash = inHead ? headFiles.at(path) : "";
        
        if (!inHead && !inStaged && inWorking) {
            // 未跟踪
            fileStatus.status = FileStatus::UNTRACKED;
        } else if (inHead && !inWorking) {
            // 已删除
            fileStatus.status = FileStatus::DELETED;
        } else if (inStaged && stagedHash != headHash) {
            // 已暂存
            fileStatus.status = FileStatus::STAGED;
        } else if (inWorking && workingHash != (inStaged ? stagedHash : headHash)) {
            // 已修改
            fileStatus.status = FileStatus::MODIFIED;
        }
        
        result.push_back(fileStatus);
    }
    
    return result;
}

void Status::printStatus() const {
    auto statuses = getStatus();
    
    std::vector<FileStatus> staged;
    std::vector<FileStatus> modified;
    std::vector<FileStatus> untracked;
    std::vector<FileStatus> deleted;
    
    for (const auto& status : statuses) {
        switch (status.status) {
            case FileStatus::STAGED:
                staged.push_back(status);
                break;
            case FileStatus::MODIFIED:
                modified.push_back(status);
                break;
            case FileStatus::UNTRACKED:
                untracked.push_back(status);
                break;
            case FileStatus::DELETED:
                deleted.push_back(status);
                break;
        }
    }
    
    if (staged.empty() && modified.empty() && untracked.empty() && deleted.empty()) {
        std::cout << "工作区干净，没有需要提交的更改。\n";
        return;
    }
    
    if (!staged.empty()) {
        std::cout << "已暂存的文件（使用 mygit commit 提交）：\n";
        for (const auto& s : staged) {
            std::cout << "  " << s.path << "\n";
        }
        std::cout << "\n";
    }
    
    if (!modified.empty()) {
        std::cout << "已修改但未暂存的文件（使用 mygit add 暂存）：\n";
        for (const auto& s : modified) {
            std::cout << "  " << s.path << "\n";
        }
        std::cout << "\n";
    }
    
    if (!deleted.empty()) {
        std::cout << "已删除的文件：\n";
        for (const auto& s : deleted) {
            std::cout << "  " << s.path << "\n";
        }
        std::cout << "\n";
    }
    
    if (!untracked.empty()) {
        std::cout << "未跟踪的文件（使用 mygit add 添加）：\n";
        for (const auto& s : untracked) {
            std::cout << "  " << s.path << "\n";
        }
        std::cout << "\n";
    }
}

std::map<std::string, std::string> Status::getWorkingTreeFiles() const {
    std::map<std::string, std::string> files;
    
    std::filesystem::path gitPath = std::filesystem::absolute(gitDir_).parent_path();
    auto fileInfos = FileManager::listFiles(gitPath.string());
    
    for (const auto& fileInfo : fileInfos) {
        if (!fileInfo.isDirectory) {
            std::vector<unsigned char> data(fileInfo.content.begin(), fileInfo.content.end());
            std::string hash = HashManager::hashBytes(data);
            files[fileInfo.relativePath] = hash;
        }
    }
    
    return files;
}

std::map<std::string, std::string> Status::getStagedFiles() const {
    std::map<std::string, std::string> files;
    
    auto staged = add_.getStagedFiles();
    for (const auto& [path, hash] : staged) {
        files[path] = hash;
    }
    
    return files;
}

std::map<std::string, std::string> Status::getHeadFiles() const {
    std::map<std::string, std::string> files;
    
    Commit commit(gitDir_);
    std::string headHash = commit.getHeadCommit();
    
    if (headHash.empty()) {
        return files;
    }
    
    mygit::CommitObject commitObj;
    if (!objectManager_.loadCommit(headHash, commitObj)) {
        return files;
    }
    
    getFilesFromTree(commitObj.treeHash, "", files);
    return files;
}

void Status::getFilesFromTree(const std::string& treeHash, 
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

} // namespace mygit

