#pragma once

#include <string>
#include <vector>
#include <openssl/sha.h>

namespace mygit {

class HashManager {
public:
    // 计算字符串的 SHA-256 哈希值
    static std::string hashString(const std::string& data);
    
    // 计算文件的 SHA-256 哈希值
    static std::string hashFile(const std::string& filepath);
    
    // 计算字节数据的 SHA-256 哈希值
    static std::string hashBytes(const std::vector<unsigned char>& data);
    
private:
    static std::string bytesToHex(const unsigned char* bytes, size_t length);
};

} // namespace mygit

