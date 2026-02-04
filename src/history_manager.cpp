#include "history_manager.h"
#include <algorithm>
#include <chrono>
#include <fstream>

namespace calc {

HistoryManager::HistoryManager(size_t max_entries)
    : max_entries_(max_entries) {
    entries_.reserve(max_entries);
}

int64_t HistoryManager::current_timestamp() const {
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    return std::chrono::duration_cast<std::chrono::seconds>(duration).count();
}

void HistoryManager::add_entry(const std::string& expression, 
                               const std::string& result,
                               CalculatorMode mode,
                               NumberBase base) {
    HistoryEntry entry{
        expression,
        result,
        mode,
        base,
        current_timestamp()
    };
    
    entries_.insert(entries_.begin(), std::move(entry));
    trim_to_max();
}

std::optional<HistoryEntry> HistoryManager::get_entry(size_t index) const {
    if (index >= entries_.size()) {
        return std::nullopt;
    }
    return entries_[index];
}

std::optional<HistoryEntry> HistoryManager::last_entry() const {
    if (entries_.empty()) {
        return std::nullopt;
    }
    return entries_.front();
}

std::vector<HistoryEntry> HistoryManager::search(const std::string& pattern) const {
    std::vector<HistoryEntry> results;
    
    std::string lower_pattern = pattern;
    std::transform(lower_pattern.begin(), lower_pattern.end(), 
                   lower_pattern.begin(), ::tolower);
    
    for (const auto& entry : entries_) {
        std::string lower_expr = entry.expression;
        std::transform(lower_expr.begin(), lower_expr.end(), 
                       lower_expr.begin(), ::tolower);
        
        std::string lower_result = entry.result;
        std::transform(lower_result.begin(), lower_result.end(), 
                       lower_result.begin(), ::tolower);
        
        if (lower_expr.find(lower_pattern) != std::string::npos ||
            lower_result.find(lower_pattern) != std::string::npos) {
            results.push_back(entry);
        }
    }
    
    return results;
}

std::vector<HistoryEntry> HistoryManager::filter_by_mode(CalculatorMode mode) const {
    std::vector<HistoryEntry> results;
    
    for (const auto& entry : entries_) {
        if (entry.mode == mode) {
            results.push_back(entry);
        }
    }
    
    return results;
}

void HistoryManager::clear() {
    entries_.clear();
}

bool HistoryManager::remove_entry(size_t index) {
    if (index >= entries_.size()) {
        return false;
    }
    
    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

void HistoryManager::set_max_entries(size_t max) {
    max_entries_ = max;
    trim_to_max();
}

void HistoryManager::trim_to_max() {
    if (entries_.size() > max_entries_) {
        entries_.resize(max_entries_);
    }
}

bool HistoryManager::save_to_file(const std::string& filepath) const {
    std::ofstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    
    file << "[\n";
    
    for (size_t i = 0; i < entries_.size(); ++i) {
        const auto& entry = entries_[i];
        
        file << "  {\n";
        file << "    \"expression\": \"" << entry.expression << "\",\n";
        file << "    \"result\": \"" << entry.result << "\",\n";
        file << "    \"mode\": " << static_cast<int>(entry.mode) << ",\n";
        file << "    \"base\": " << static_cast<int>(entry.base) << ",\n";
        file << "    \"timestamp\": " << entry.timestamp << "\n";
        file << "  }";
        
        if (i < entries_.size() - 1) {
            file << ",";
        }
        file << "\n";
    }
    
    file << "]\n";
    
    return file.good();
}

bool HistoryManager::load_from_file(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    
    entries_.clear();
    
    std::string line;
    HistoryEntry current_entry{};
    bool in_entry = false;
    
    auto extract_string_value = [](const std::string& line, const std::string& key) -> std::string {
        size_t key_pos = line.find("\"" + key + "\"");
        if (key_pos == std::string::npos) return "";
        
        size_t colon = line.find(':', key_pos);
        if (colon == std::string::npos) return "";
        
        size_t first_quote = line.find('"', colon);
        if (first_quote == std::string::npos) return "";
        
        size_t last_quote = line.find('"', first_quote + 1);
        if (last_quote == std::string::npos) return "";
        
        return line.substr(first_quote + 1, last_quote - first_quote - 1);
    };
    
    auto extract_int_value = [](const std::string& line, const std::string& key) -> int64_t {
        size_t key_pos = line.find("\"" + key + "\"");
        if (key_pos == std::string::npos) return 0;
        
        size_t colon = line.find(':', key_pos);
        if (colon == std::string::npos) return 0;
        
        size_t start = colon + 1;
        while (start < line.size() && std::isspace(static_cast<unsigned char>(line[start]))) {
            ++start;
        }
        
        try {
            return std::stoll(line.substr(start));
        } catch (...) {
            return 0;
        }
    };
    
    while (std::getline(file, line)) {
        size_t start = line.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) continue;
        line = line.substr(start);
        
        if (line[0] == '{') {
            in_entry = true;
            current_entry = {};
        } else if (line[0] == '}') {
            if (in_entry && !current_entry.expression.empty()) {
                entries_.push_back(current_entry);
            }
            in_entry = false;
        } else if (in_entry) {
            if (line.find("\"expression\"") != std::string::npos) {
                current_entry.expression = extract_string_value(line, "expression");
            } else if (line.find("\"result\"") != std::string::npos) {
                current_entry.result = extract_string_value(line, "result");
            } else if (line.find("\"mode\"") != std::string::npos) {
                current_entry.mode = static_cast<CalculatorMode>(extract_int_value(line, "mode"));
            } else if (line.find("\"base\"") != std::string::npos) {
                current_entry.base = static_cast<NumberBase>(extract_int_value(line, "base"));
            } else if (line.find("\"timestamp\"") != std::string::npos) {
                current_entry.timestamp = extract_int_value(line, "timestamp");
            }
        }
    }
    
    trim_to_max();
    return true;
}

} // namespace calc
