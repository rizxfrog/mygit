#include "core/add.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <map>

namespace mygit {

Add::Add(const std::string& gitDir) 
    : gitDir_(gitDir), objectManager_(gitDir) {
}

bool Add::addFile(const std::string& filepath) {
    if (!FileManager::exists(filepath)) {
        return false;
    }
    
    if (FileManager::isDirectory(filepath)) {
        // 递归添加目录中的所有文件
        auto files = FileManager::listFiles(filepath);
        bool success = true;
        for (const auto& file : files) {
            if (!file.isDirectory) {
                if (!addFile(file.path)) {
                    success = false;
                }
            }
        }
        return success;
    }
    
    // 读取文件内容
    std::vector<unsigned char> data;
    if (!FileManager::readBinaryFile(filepath, data)) {
        return false;
    }
    
    // 创建 Blob 对象
    std::string hash = objectManager_.storeBlob(data);
    
    // 更新暂存区索引
    std::map<std::string, std::string> index;
    loadIndex(index);
    
    // 计算相对路径
    std::filesystem::path absPath = std::filesystem::absolute(filepath);
    std::filesystem::path gitPath = std::filesystem::absolute(gitDir_).parent_path();
    std::string relativePath = std::filesystem::relative(absPath, gitPath).string();
    std::replace(relativePath.begin(), relativePath.end(), '\\', '/');
    
    index[relativePath] = hash;
    return saveIndex(index);
}

bool Add::addAll() {
    std::filesystem::path gitPath = std::filesystem::absolute(gitDir_).parent_path();
    auto files = FileManager::listFiles(gitPath.string());
    
    std::map<std::string, std::string> index;
    loadIndex(index);
    
    bool success = true;
    for (const auto& file : files) {
        if (!file.isDirectory) {
            std::string hash = objectManager_.storeBlob(
                std::vector<unsigned char>(file.content.begin(), file.content.end())
            );
            index[file.relativePath] = hash;
        }
    }
    
    return saveIndex(index);
}

std::vector<std::pair<std::string, std::string>> Add::getStagedFiles() const {
    std::map<std::string, std::string> index;
    loadIndex(index);
    
    std::vector<std::pair<std::string, std::string>> result;
    for (const auto& [path, hash] : index) {
        result.emplace_back(path, hash);
    }
    return result;
}

bool Add::loadIndex(std::map<std::string, std::string>& index) const {
    std::string indexPath = gitDir_ + "/index";
    
    if (!FileManager::exists(indexPath)) {
        return true; // 索引文件不存在是正常的
    }
    
    std::string content;
    if (!FileManager::readFile(indexPath, content)) {
        return false;
    }
    
    std::istringstream ss(content);
    std::string line;
    
    while (std::getline(ss, line)) {
        size_t pos = line.find(' ');
        if (pos != std::string::npos) {
            std::string path = line.substr(0, pos);
            std::string hash = line.substr(pos + 1);
            index[path] = hash;
        }
    }
    
    return true;
}

bool Add::saveIndex(const std::map<std::string, std::string>& index) const {
    std::string indexPath = gitDir_ + "/index";
    
    std::ostringstream ss;
    for (const auto& [path, hash] : index) {
        ss << path << " " << hash << "\n";
    }
    
    return FileManager::writeFile(indexPath, ss.str());
}

} // namespace mygit

