#pragma once

#include <string>
#include <vector>
#include "storage/object_manager.hpp"
#include "storage/file_manager.hpp"

namespace mygit {

class Add {
public:
    explicit Add(const std::string& gitDir);
    
    // 添加文件到暂存区
    bool addFile(const std::string& filepath);
    
    // 添加所有文件到暂存区
    bool addAll();
    
    // 获取暂存区索引
    std::vector<std::pair<std::string, std::string>> getStagedFiles() const;
    
private:
    std::string gitDir_;
    ObjectManager objectManager_;
    
    // 读取暂存区索引
    bool loadIndex(std::map<std::string, std::string>& index) const;
    
    // 保存暂存区索引
    bool saveIndex(const std::map<std::string, std::string>& index) const;
};

} // namespace mygit

