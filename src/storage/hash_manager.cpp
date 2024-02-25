#include "storage/hash_manager.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>

namespace mygit {

std::string HashManager::hashString(const std::string& data) {
    std::vector<unsigned char> bytes(data.begin(), data.end());
    return hashBytes(bytes);
}

std::string HashManager::hashFile(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return "";
    }
    
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    
    char buffer[4096];
    while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {
        SHA256_Update(&sha256, buffer, file.gcount());
    }
    
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_Final(hash, &sha256);
    
    return bytesToHex(hash, SHA256_DIGEST_LENGTH);
}

std::string HashManager::hashBytes(const std::vector<unsigned char>& data) {
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    SHA256_Update(&sha256, data.data(), data.size());
    
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_Final(hash, &sha256);
    
    return bytesToHex(hash, SHA256_DIGEST_LENGTH);
}

std::string HashManager::bytesToHex(const unsigned char* bytes, size_t length) {
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (size_t i = 0; i < length; ++i) {
        ss << std::setw(2) << static_cast<unsigned>(bytes[i]);
    }
    return ss.str();
}

} // namespace mygit

