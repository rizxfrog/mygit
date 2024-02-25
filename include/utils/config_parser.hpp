#pragma once

#include <string>
#include <unordered_map>
#include <fstream>
#include <sstream>

namespace mygit {

class ConfigParser {
public:
    ConfigParser() = default;
    
    bool load(const std::string& filepath);
    bool save(const std::string& filepath) const;
    
    std::string get(const std::string& section, const std::string& key, const std::string& defaultValue = "") const;
    void set(const std::string& section, const std::string& key, const std::string& value);
    
    bool hasSection(const std::string& section) const;
    bool hasKey(const std::string& section, const std::string& key) const;
    
private:
    std::string makeKey(const std::string& section, const std::string& key) const;
    std::unordered_map<std::string, std::string> config_;
};

} // namespace mygit

