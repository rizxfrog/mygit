#include "storage/file_manager.hpp"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace mygit {

bool FileManager::readFile(const std::string& filepath, std::string& content) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    std::ostringstream ss;
    ss << file.rdbuf();
    content = ss.str();
    return true;
}

bool FileManager::writeFile(const std::string& filepath, const std::string& content) {
    // 确保目录存在
    fs::path path(filepath);
    if (path.has_parent_path()) {
        createDirectories(path.parent_path().string());
    }
    
    std::ofstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    file << content;
    return file.good();
}

bool FileManager::readBinaryFile(const std::string& filepath, std::vector<unsigned char>& data) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    file.seekg(0, std::ios::end);
    size_t size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    data.resize(size);
    file.read(reinterpret_cast<char*>(data.data()), size);
    return file.good();
}

bool FileManager::writeBinaryFile(const std::string& filepath, const std::vector<unsigned char>& data) {
    // 确保目录存在
    fs::path path(filepath);
    if (path.has_parent_path()) {
        createDirectories(path.parent_path().string());
    }
    
    std::ofstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    return file.good();
}

std::vector<FileInfo> FileManager::listFiles(const std::string& rootPath, const std::string& basePath) {
    std::vector<FileInfo> files;
    
    if (!fs::exists(rootPath)) {
        return files;
    }
    
    try {
        for (const auto& entry : fs::recursive_directory_iterator(rootPath)) {
            // 跳过 .mygit 目录
            if (entry.path().string().find(".mygit") != std::string::npos) {
                continue;
            }
            
            FileInfo info;
            info.path = entry.path().string();
            
            // 计算相对路径
            if (basePath.empty()) {
                fs::path root(rootPath);
                if (fs::is_directory(root)) {
                    info.relativePath = fs::relative(entry.path(), root).string();
                } else {
                    info.relativePath = entry.path().filename().string();
                }
            } else {
                fs::path base(basePath);
                info.relativePath = fs::relative(entry.path(), base).string();
            }
            
            // Windows 路径分隔符转换
            std::replace(info.relativePath.begin(), info.relativePath.end(), '\\', '/');
            
            info.isDirectory = entry.is_directory();
            
            if (!info.isDirectory) {
                readFile(info.path, info.content);
            }
            
            info.permissions = entry.status().permissions();
            files.push_back(info);
        }
    } catch (const fs::filesystem_error& e) {
        // 忽略文件系统错误
    }
    
    return files;
}

bool FileManager::exists(const std::string& filepath) {
    return fs::exists(filepath);
}

bool FileManager::isDirectory(const std::string& filepath) {
    return fs::is_directory(filepath);
}

bool FileManager::createDirectories(const std::string& dirpath) {
    try {
        return fs::create_directories(dirpath);
    } catch (const fs::filesystem_error&) {
        return false;
    }
}

bool FileManager::remove(const std::string& path) {
    try {
        if (fs::is_directory(path)) {
            return fs::remove_all(path) > 0;
        } else {
            return fs::remove(path);
        }
    } catch (const fs::filesystem_error&) {
        return false;
    }
}

std::filesystem::perms FileManager::getPermissions(const std::string& filepath) {
    try {
        return fs::status(filepath).permissions();
    } catch (const fs::filesystem_error&) {
        return fs::perms::none;
    }
}

bool FileManager::setPermissions(const std::string& filepath, std::filesystem::perms perms) {
    try {
        fs::permissions(filepath, perms);
        return true;
    } catch (const fs::filesystem_error&) {
        return false;
    }
}

} // namespace mygit

