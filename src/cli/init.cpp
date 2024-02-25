#include "cli/init.hpp"
#include "storage/file_manager.hpp"
#include "utils/config_parser.hpp"
#include <iostream>
#include <filesystem>
#include <cstdlib>

namespace mygit {

bool Init::initRepository(const std::string& path) {
    std::filesystem::path repoPath = std::filesystem::absolute(path);
    std::string gitDir = (repoPath / ".mygit").string();
    
    // 检查是否已经是仓库
    if (FileManager::exists(gitDir)) {
        std::cerr << "错误：该目录已经是一个 MyGit 仓库。\n";
        return false;
    }
    
    // 创建目录结构
    if (!createDirectoryStructure(gitDir)) {
        std::cerr << "错误：无法创建仓库目录结构。\n";
        return false;
    }
    
    // 创建配置文件
    if (!createConfigFile(gitDir)) {
        std::cerr << "警告：无法创建配置文件。\n";
    }
    
    // 创建 HEAD 文件
    if (!createHeadFile(gitDir)) {
        std::cerr << "错误：无法创建 HEAD 文件。\n";
        return false;
    }
    
    std::cout << "已在 " << repoPath.string() << " 初始化空的 MyGit 仓库。\n";
    return true;
}

bool Init::createDirectoryStructure(const std::string& gitDir) {
    // 创建主目录
    if (!FileManager::createDirectories(gitDir)) {
        return false;
    }
    
    // 创建子目录
    std::vector<std::string> dirs = {
        gitDir + "/objects",
        gitDir + "/refs/heads",
        gitDir + "/refs/tags"
    };
    
    for (const auto& dir : dirs) {
        if (!FileManager::createDirectories(dir)) {
            return false;
        }
    }
    
    return true;
}

bool Init::createConfigFile(const std::string& gitDir) {
    ConfigParser config;
    
    // 设置默认配置
    config.set("core", "repositoryformatversion", "0");
    config.set("core", "filemode", "false");
    config.set("core", "bare", "false");
    
    // 尝试从系统获取用户信息
    const char* userName = std::getenv("USERNAME");
    const char* userEmail = std::getenv("USEREMAIL");
    
    if (userName) {
        config.set("user", "name", userName);
    } else {
        config.set("user", "name", "Unknown");
    }
    
    if (userEmail) {
        config.set("user", "email", userEmail);
    } else {
        config.set("user", "email", "unknown@example.com");
    }
    
    std::string configPath = gitDir + "/config";
    return config.save(configPath);
}

bool Init::createHeadFile(const std::string& gitDir) {
    std::string headPath = gitDir + "/HEAD";
    std::string content = "ref: refs/heads/master\n";
    return FileManager::writeFile(headPath, content);
}

} // namespace mygit

