#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include "storage/hash_manager.hpp"
#include "storage/file_manager.hpp"

namespace mygit {

enum class ObjectType {
    BLOB,
    TREE,
    COMMIT
};

// Blob 对象：存储文件内容
struct Blob {
    std::vector<unsigned char> data;
};

// Tree 条目：目录中的文件或子目录
struct TreeEntry {
    std::string mode;      // 文件模式（如 "100644"）
    std::string name;      // 文件名
    std::string hash;      // 对象哈希
};

// Tree 对象：存储目录结构
struct Tree {
    std::vector<TreeEntry> entries;
};

// Commit 对象：存储提交信息（数据结构）
struct CommitObject {
    std::string treeHash;      // 根树对象哈希
    std::vector<std::string> parentHashes;  // 父提交哈希
    std::string author;        // 作者信息
    std::string committer;     // 提交者信息
    std::string timestamp;     // 时间戳
    std::string message;       // 提交消息
};

class ObjectManager {
public:
    explicit ObjectManager(const std::string& gitDir);
    
    // 存储对象
    std::string storeBlob(const std::vector<unsigned char>& data);
    std::string storeTree(const Tree& tree);
    std::string storeCommit(const CommitObject& commit);
    
    // 读取对象（const 方法，因为不修改对象状态）
    bool loadBlob(const std::string& hash, Blob& blob) const;
    bool loadTree(const std::string& hash, Tree& tree) const;
    bool loadCommit(const std::string& hash, CommitObject& commit) const;
    
    // 检查对象是否存在
    bool objectExists(const std::string& hash) const;
    
    // 获取对象类型
    ObjectType getObjectType(const std::string& hash) const;
    
private:
    std::string gitDir_;
    
    // 对象存储路径
    std::string getObjectPath(const std::string& hash) const;
    
    // 压缩数据
    std::vector<unsigned char> compress(const std::vector<unsigned char>& data) const;
    
    // 解压数据
    std::vector<unsigned char> decompress(const std::vector<unsigned char>& compressedData) const;
    
    // 序列化对象
    std::vector<unsigned char> serializeBlob(const Blob& blob) const;
    std::vector<unsigned char> serializeTree(const Tree& tree) const;
    std::vector<unsigned char> serializeCommit(const CommitObject& commit) const;
    
    // 反序列化对象
    bool deserializeBlob(const std::vector<unsigned char>& data, Blob& blob) const;
    bool deserializeTree(const std::vector<unsigned char>& data, Tree& tree) const;
    bool deserializeCommit(const std::vector<unsigned char>& data, CommitObject& commit) const;
    
    // 写入对象到文件
    bool writeObject(const std::string& hash, ObjectType type, const std::vector<unsigned char>& data);
    
    // 从文件读取对象（const 方法）
    bool readObject(const std::string& hash, ObjectType& type, std::vector<unsigned char>& data) const;
};

} // namespace mygit

