#include "utils/config_parser.hpp"
#include <regex>
#include <algorithm>

namespace mygit {

bool ConfigParser::load(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    
    std::string line;
    std::string currentSection;
    
    while (std::getline(file, line)) {
        // 移除前后空白
        line.erase(0, line.find_first_not_of(" \t"));
        line.erase(line.find_last_not_of(" \t") + 1);
        
        // 跳过空行和注释
        if (line.empty() || line[0] == '#' || line[0] == ';') {
            continue;
        }
        
        // 检查是否是节
        if (line[0] == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.length() - 2);
            continue;
        }
        
        // 解析键值对
        size_t pos = line.find('=');
        if (pos != std::string::npos) {
            std::string key = line.substr(0, pos);
            std::string value = line.substr(pos + 1);
            
            // 移除键值对的空白
            key.erase(0, key.find_first_not_of(" \t"));
            key.erase(key.find_last_not_of(" \t") + 1);
            value.erase(0, value.find_first_not_of(" \t"));
            value.erase(value.find_last_not_of(" \t") + 1);
            
            if (!key.empty()) {
                set(currentSection, key, value);
            }
        }
    }
    
    return true;
}

bool ConfigParser::save(const std::string& filepath) const {
    std::ofstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    
    std::unordered_map<std::string, std::vector<std::pair<std::string, std::string>>> sections;
    
    // 组织配置到节中
    for (const auto& [fullKey, value] : config_) {
        size_t pos = fullKey.find('.');
        if (pos != std::string::npos) {
            std::string section = fullKey.substr(0, pos);
            std::string key = fullKey.substr(pos + 1);
            sections[section].emplace_back(key, value);
        }
    }
    
    // 写入文件
    for (const auto& [section, keys] : sections) {
        file << "[" << section << "]" << std::endl;
        for (const auto& [key, value] : keys) {
            file << key << " = " << value << std::endl;
        }
        file << std::endl;
    }
    
    return true;
}

std::string ConfigParser::get(const std::string& section, const std::string& key, const std::string& defaultValue) const {
    std::string fullKey = makeKey(section, key);
    auto it = config_.find(fullKey);
    if (it != config_.end()) {
        return it->second;
    }
    return defaultValue;
}

void ConfigParser::set(const std::string& section, const std::string& key, const std::string& value) {
    std::string fullKey = makeKey(section, key);
    config_[fullKey] = value;
}

bool ConfigParser::hasSection(const std::string& section) const {
    std::string prefix = section + ".";
    for (const auto& [key, _] : config_) {
        if (key.find(prefix) == 0) {
            return true;
        }
    }
    return false;
}

bool ConfigParser::hasKey(const std::string& section, const std::string& key) const {
    std::string fullKey = makeKey(section, key);
    return config_.find(fullKey) != config_.end();
}

std::string ConfigParser::makeKey(const std::string& section, const std::string& key) const {
    if (section.empty()) {
        return key;
    }
    return section + "." + key;
}

} // namespace mygit

