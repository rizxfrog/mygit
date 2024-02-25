#pragma once

#include <string>
#include <vector>
#include "storage/object_manager.hpp"
#include "storage/file_manager.hpp"
#include "core/add.hpp"

namespace mygit {

struct FileStatus {
    std::string path;
    enum Status {
        UNTRACKED,    // 未跟踪
        MODIFIED,     // 已修改
        STAGED,       // 已暂存
        DELETED       // 已删除
    } status;
};

class Status {
public:
    explicit Status(const std::string& gitDir);
    
    // 获取仓库状态
    std::vector<FileStatus> getStatus() const;
    
    // 打印状态信息
    void printStatus() const;
    
private:
    std::string gitDir_;
    ObjectManager objectManager_;
    Add add_;
    
    // 获取工作区文件列表
    std::map<std::string, std::string> getWorkingTreeFiles() const;
    
    // 获取暂存区文件列表
    std::map<std::string, std::string> getStagedFiles() const;
    
    // 获取 HEAD 提交的文件列表
    std::map<std::string, std::string> getHeadFiles() const;
    
    // 从 Tree 对象获取文件列表
    void getFilesFromTree(const std::string& treeHash, 
                         const std::string& prefix,
                         std::map<std::string, std::string>& files) const;
};

} // namespace mygit

