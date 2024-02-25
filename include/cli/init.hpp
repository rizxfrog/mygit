#pragma once

#include <string>

namespace mygit {

class Init {
public:
    // 初始化仓库
    static bool initRepository(const std::string& path = ".");
    
private:
    // 创建目录结构
    static bool createDirectoryStructure(const std::string& gitDir);
    
    // 创建初始配置文件
    static bool createConfigFile(const std::string& gitDir);
    
    // 创建初始 HEAD 文件
    static bool createHeadFile(const std::string& gitDir);
};

} // namespace mygit

