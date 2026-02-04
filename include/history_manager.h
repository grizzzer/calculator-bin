#pragma once

#include "types.h"
#include <vector>
#include <string>
#include <optional>

namespace calc {

class HistoryManager {
public:
    static constexpr size_t DEFAULT_MAX_ENTRIES = 100;
    
    explicit HistoryManager(size_t max_entries = DEFAULT_MAX_ENTRIES);
    ~HistoryManager() = default;
    
    void add_entry(const std::string& expression, 
                   const std::string& result,
                   CalculatorMode mode,
                   NumberBase base);
    
    const std::vector<HistoryEntry>& entries() const noexcept { return entries_; }
    std::optional<HistoryEntry> get_entry(size_t index) const;
    std::optional<HistoryEntry> last_entry() const;
    std::vector<HistoryEntry> search(const std::string& pattern) const;
    std::vector<HistoryEntry> filter_by_mode(CalculatorMode mode) const;
    
    void clear();
    bool remove_entry(size_t index);
    size_t size() const noexcept { return entries_.size(); }
    bool empty() const noexcept { return entries_.empty(); }
    void set_max_entries(size_t max);
    
    bool save_to_file(const std::string& filepath) const;
    bool load_from_file(const std::string& filepath);

private:
    void trim_to_max();
    int64_t current_timestamp() const;
    
    std::vector<HistoryEntry> entries_;
    size_t max_entries_;
};

} // namespace calc
