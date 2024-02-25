#pragma once

#include <string>
#include <vector>
#include <filesystem>
#include <fstream>

namespace mygit {

struct FileInfo {
    std::string path;
    std::string relativePath;
    bool isDirectory;
    std::string content;
    std::filesystem::perms permissions;
};

class FileManager {
public:
    // 读取文件内容
    static bool readFile(const std::string& filepath, std::string& content);
    
    // 写入文件内容
    static bool writeFile(const std::string& filepath, const std::string& content);
    
    // 读取二进制文件
    static bool readBinaryFile(const std::string& filepath, std::vector<unsigned char>& data);
    
    // 写入二进制文件
    static bool writeBinaryFile(const std::string& filepath, const std::vector<unsigned char>& data);
    
    // 递归遍历目录，获取所有文件
    static std::vector<FileInfo> listFiles(const std::string& rootPath, const std::string& basePath = "");
    
    // 检查文件是否存在
    static bool exists(const std::string& filepath);
    
    // 检查是否是目录
    static bool isDirectory(const std::string& filepath);
    
    // 创建目录（包括父目录）
    static bool createDirectories(const std::string& dirpath);
    
    // 删除文件或目录
    static bool remove(const std::string& path);
    
    // 获取文件权限
    static std::filesystem::perms getPermissions(const std::string& filepath);
    
    // 设置文件权限
    static bool setPermissions(const std::string& filepath, std::filesystem::perms perms);
};

} // namespace mygit

