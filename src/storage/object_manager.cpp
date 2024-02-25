#include "storage/object_manager.hpp"
#include <zlib.h>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <iomanip>

namespace {
    // 辅助函数：十六进制字符串转字节
    std::vector<unsigned char> hexToBytes(const std::string& hex) {
        std::vector<unsigned char> bytes;
        for (size_t i = 0; i < hex.length(); i += 2) {
            std::string byteStr = hex.substr(i, 2);
            bytes.push_back(static_cast<unsigned char>(std::stoul(byteStr, nullptr, 16)));
        }
        return bytes;
    }
    
    // 辅助函数：字节转十六进制字符串
    std::string bytesToHex(const std::vector<unsigned char>& bytes) {
        std::ostringstream ss;
        ss << std::hex << std::setfill('0');
        for (unsigned char byte : bytes) {
            ss << std::setw(2) << static_cast<unsigned>(byte);
        }
        return ss.str();
    }
}

namespace mygit {

ObjectManager::ObjectManager(const std::string& gitDir) : gitDir_(gitDir) {
    // 确保 objects 目录存在
    std::string objectsDir = gitDir + "/objects";
    FileManager::createDirectories(objectsDir);
}

std::string ObjectManager::storeBlob(const std::vector<unsigned char>& data) {
    Blob blob;
    blob.data = data;
    
    std::vector<unsigned char> serialized = serializeBlob(blob);
    std::string hash = HashManager::hashBytes(serialized);
    
    writeObject(hash, ObjectType::BLOB, serialized);
    return hash;
}

std::string ObjectManager::storeTree(const Tree& tree) {
    std::vector<unsigned char> serialized = serializeTree(tree);
    std::string hash = HashManager::hashBytes(serialized);
    
    writeObject(hash, ObjectType::TREE, serialized);
    return hash;
}

std::string ObjectManager::storeCommit(const CommitObject& commit) {
    std::vector<unsigned char> serialized = serializeCommit(commit);
    std::string hash = HashManager::hashBytes(serialized);
    
    writeObject(hash, ObjectType::COMMIT, serialized);
    return hash;
}

bool ObjectManager::loadBlob(const std::string& hash, Blob& blob) const {
    ObjectType type;
    std::vector<unsigned char> data;
    
    if (!readObject(hash, type, data)) {
        return false;
    }
    
    if (type != ObjectType::BLOB) {
        return false;
    }
    
    return deserializeBlob(data, blob);
}

bool ObjectManager::loadTree(const std::string& hash, Tree& tree) const {
    ObjectType type;
    std::vector<unsigned char> data;
    
    if (!readObject(hash, type, data)) {
        return false;
    }
    
    if (type != ObjectType::TREE) {
        return false;
    }
    
    return deserializeTree(data, tree);
}

bool ObjectManager::loadCommit(const std::string& hash, CommitObject& commit) const {
    ObjectType type;
    std::vector<unsigned char> data;
    
    if (!readObject(hash, type, data)) {
        return false;
    }
    
    if (type != ObjectType::COMMIT) {
        return false;
    }
    
    return deserializeCommit(data, commit);
}

bool ObjectManager::objectExists(const std::string& hash) const {
    std::string path = getObjectPath(hash);
    return FileManager::exists(path);
}

ObjectType ObjectManager::getObjectType(const std::string& hash) const {
    ObjectType type;
    std::vector<unsigned char> data;
    
    if (!readObject(hash, type, data)) {
        return ObjectType::BLOB; // 默认值
    }
    
    return type;
}

std::string ObjectManager::getObjectPath(const std::string& hash) const {
    if (hash.length() < 2) {
        return "";
    }
    
    std::string dir = hash.substr(0, 2);
    std::string file = hash.substr(2);
    
    return gitDir_ + "/objects/" + dir + "/" + file;
}

std::vector<unsigned char> ObjectManager::compress(const std::vector<unsigned char>& data) const {
    uLongf compressedSize = compressBound(data.size());
    std::vector<unsigned char> compressed(compressedSize);
    
    if (compress2(compressed.data(), &compressedSize, data.data(), data.size(), Z_DEFAULT_COMPRESSION) != Z_OK) {
        return data; // 压缩失败，返回原始数据
    }
    
    compressed.resize(compressedSize);
    return compressed;
}

std::vector<unsigned char> ObjectManager::decompress(const std::vector<unsigned char>& compressedData) const {
    // 尝试解压，需要估计原始大小
    uLongf destLen = compressedData.size() * 4; // 初始估计
    std::vector<unsigned char> decompressed(destLen);
    
    int result = uncompress(decompressed.data(), &destLen, compressedData.data(), compressedData.size());
    
    if (result == Z_OK) {
        decompressed.resize(destLen);
        return decompressed;
    }
    
    // 解压失败，返回空
    return {};
}

std::vector<unsigned char> ObjectManager::serializeBlob(const Blob& blob) const {
    return blob.data;
}

std::vector<unsigned char> ObjectManager::serializeTree(const Tree& tree) const {
    std::vector<unsigned char> result;
    
    for (const auto& entry : tree.entries) {
        // 格式：mode name\0hash
        std::string line = entry.mode + " " + entry.name + "\0";
        result.insert(result.end(), line.begin(), line.end());
        
        // 添加哈希（20字节二进制）
        std::vector<unsigned char> hashBytes = hexToBytes(entry.hash);
        result.insert(result.end(), hashBytes.begin(), hashBytes.end());
    }
    
    return result;
}

std::vector<unsigned char> ObjectManager::serializeCommit(const CommitObject& commit) const {
    std::ostringstream ss;
    
    ss << "tree " << commit.treeHash << "\n";
    
    for (const auto& parent : commit.parentHashes) {
        ss << "parent " << parent << "\n";
    }
    
    ss << "author " << commit.author << " " << commit.timestamp << "\n";
    ss << "committer " << commit.committer << " " << commit.timestamp << "\n";
    ss << "\n" << commit.message << "\n";
    
    std::string str = ss.str();
    return std::vector<unsigned char>(str.begin(), str.end());
}

bool ObjectManager::deserializeBlob(const std::vector<unsigned char>& data, Blob& blob) const {
    blob.data = data;
    return true;
}

bool ObjectManager::deserializeTree(const std::vector<unsigned char>& data, Tree& tree) const {
    tree.entries.clear();
    
    size_t pos = 0;
    while (pos < data.size()) {
        // 查找模式结束位置
        size_t modeEnd = pos;
        while (modeEnd < data.size() && data[modeEnd] != ' ') {
            modeEnd++;
        }
        
        if (modeEnd >= data.size()) break;
        
        std::string mode(data.begin() + pos, data.begin() + modeEnd);
        pos = modeEnd + 1;
        
        // 查找文件名结束位置（\0）
        size_t nameEnd = pos;
        while (nameEnd < data.size() && data[nameEnd] != '\0') {
            nameEnd++;
        }
        
        if (nameEnd >= data.size()) break;
        
        std::string name(data.begin() + pos, data.begin() + nameEnd);
        pos = nameEnd + 1;
        
        // 读取哈希（SHA-256 是 64 个十六进制字符 = 32 字节）
        if (pos + 32 > data.size()) break;
        
        std::vector<unsigned char> hashBytes(data.begin() + pos, data.begin() + pos + 32);
        std::string hash = bytesToHex(hashBytes);
        pos += 32;
        
        TreeEntry entry;
        entry.mode = mode;
        entry.name = name;
        entry.hash = hash;
        tree.entries.push_back(entry);
    }
    
    return true;
}

bool ObjectManager::deserializeCommit(const std::vector<unsigned char>& data, CommitObject& commit) const {
    std::string content(data.begin(), data.end());
    std::istringstream ss(content);
    std::string line;
    
    commit.parentHashes.clear();
    
    while (std::getline(ss, line)) {
        if (line.empty()) {
            // 空行后是提交消息
            std::string message;
            while (std::getline(ss, line)) {
                if (!message.empty()) message += "\n";
                message += line;
            }
            commit.message = message;
            break;
        }
        
        if (line.find("tree ") == 0) {
            commit.treeHash = line.substr(5);
        } else if (line.find("parent ") == 0) {
            commit.parentHashes.push_back(line.substr(7));
        } else if (line.find("author ") == 0) {
            size_t lastSpace = line.find_last_of(' ');
            if (lastSpace != std::string::npos) {
                commit.author = line.substr(7, lastSpace - 7);
                commit.timestamp = line.substr(lastSpace + 1);
            }
        } else if (line.find("committer ") == 0) {
            size_t lastSpace = line.find_last_of(' ');
            if (lastSpace != std::string::npos) {
                commit.committer = line.substr(10, lastSpace - 10);
            }
        }
    }
    
    return true;
}

bool ObjectManager::writeObject(const std::string& hash, ObjectType type, const std::vector<unsigned char>& data) {
    // 压缩数据
    std::vector<unsigned char> compressed = compress(data);
    
    // 构建对象内容：类型 + 大小 + \0 + 压缩数据
    std::string typeStr;
    switch (type) {
        case ObjectType::BLOB:   typeStr = "blob"; break;
        case ObjectType::TREE:   typeStr = "tree"; break;
        case ObjectType::COMMIT: typeStr = "commit"; break;
    }
    
    std::ostringstream header;
    header << typeStr << " " << data.size() << "\0";
    std::string headerStr = header.str();
    
    std::vector<unsigned char> objectData;
    objectData.insert(objectData.end(), headerStr.begin(), headerStr.end());
    objectData.insert(objectData.end(), compressed.begin(), compressed.end());
    
    // 写入文件
    std::string path = getObjectPath(hash);
    FileManager::createDirectories(std::filesystem::path(path).parent_path().string());
    return FileManager::writeBinaryFile(path, objectData);
}

bool ObjectManager::readObject(const std::string& hash, ObjectType& type, std::vector<unsigned char>& data) const {
    std::string path = getObjectPath(hash);
    std::vector<unsigned char> objectData;
    
    if (!FileManager::readBinaryFile(path, objectData)) {
        return false;
    }
    
    // 解析头部
    size_t nullPos = 0;
    while (nullPos < objectData.size() && objectData[nullPos] != '\0') {
        nullPos++;
    }
    
    if (nullPos >= objectData.size()) {
        return false;
    }
    
    std::string header(objectData.begin(), objectData.begin() + nullPos);
    size_t spacePos = header.find(' ');
    
    if (spacePos == std::string::npos) {
        return false;
    }
    
    std::string typeStr = header.substr(0, spacePos);
    size_t originalSize = std::stoull(header.substr(spacePos + 1));
    
    // 确定类型
    if (typeStr == "blob") {
        type = ObjectType::BLOB;
    } else if (typeStr == "tree") {
        type = ObjectType::TREE;
    } else if (typeStr == "commit") {
        type = ObjectType::COMMIT;
    } else {
        return false;
    }
    
    // 解压数据
    std::vector<unsigned char> compressed(objectData.begin() + nullPos + 1, objectData.end());
    data = decompress(compressed);
    
    if (data.size() != originalSize) {
        return false;
    }
    
    return true;
}

} // namespace mygit

