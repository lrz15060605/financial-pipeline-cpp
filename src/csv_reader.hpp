#pragma once
#include <string>
#include <string_view>
#include <unordered_set>
#include <fstream>
#include <vector>
#include <charconv>
#include <optional>
#include <sstream>

#include "timer.hpp"

// Small string interner to keep symbol storage stable and avoid per-record allocations.
class SymbolInterner {
public:
    std::string_view intern(const std::string& s) {
        auto it = pool.find(s);
        if (it != pool.end()) {
            return *it;
        }
        auto [new_it, ok] = pool.emplace(s);
        (void)ok;
        return *new_it;
    }
    std::size_t size() const { return pool.size(); }
private:
    struct SVHash {
        using is_transparent = void;
        std::size_t operator()(std::string_view sv) const noexcept {
            return std::hash<std::string_view>{}(sv);
        }
    };
    std::unordered_set<std::string, std::hash<std::string>> pool;
};

struct CsvOptions {
    char delimiter = ',';
    bool has_header = true;
};

// Expected columns (any order but must be named if header is present):
// ts,symbol,price,qty,side
// If no header: assumes fixed order: ts,symbol,price,qty,side
template <class Record>
class CsvReader {
public:
    CsvReader(const std::string& path, CsvOptions opt = {}) : ifs(path), options(opt) {
        if (!ifs) throw std::runtime_error("Could not open CSV: " + path);
        if (options.has_header) {
            std::string header;
            std::getline(ifs, header);
            parse_header(header);
        }
    }

    // Fill 'out' with up to 'max_rows' records. Returns #rows read; 0 on EOF.
    template <class Interner>
    std::size_t read_chunk(std::vector<Record>& out, std::size_t max_rows, Interner& interner) {
        out.clear();
        out.reserve(max_rows);
        std::string line;
        std::size_t n = 0;
        while (n < max_rows && std::getline(ifs, line)) {
            if (line.empty()) continue;
            Record r{};
            if (!parse_line(line, r, interner)) continue;
            out.emplace_back(r);
            ++n;
        }
        return n;
    }

private:
    std::ifstream ifs;
    CsvOptions options;
    int idx_ts=-1, idx_sym=-1, idx_price=-1, idx_qty=-1, idx_side=-1;

    void parse_header(const std::string& header) {
        std::vector<std::string> cols;
        split(header, cols);
        for (int i = 0; i < (int)cols.size(); ++i) {
            auto c = cols[i];
            for (auto& ch : c) ch = (char)std::tolower((unsigned char)ch);
            if (c == "ts" || c == "timestamp") idx_ts = i;
            else if (c == "symbol" || c == "sym") idx_sym = i;
            else if (c == "price") idx_price = i;
            else if (c == "qty" || c == "quantity" || c == "volume") idx_qty = i;
            else if (c == "side") idx_side = i;
        }
        if (idx_ts<0 || idx_sym<0 || idx_price<0 || idx_qty<0 || idx_side<0) {
            throw std::runtime_error("CSV header must include ts,symbol,price,qty,side (or recognized aliases).");
        }
    }

    template <class Interner>
    bool parse_line(const std::string& line, Record& r, Interner& interner) {
        std::vector<std::string_view> cols;
        split_sv(line, cols);
        if (cols.empty()) return false;

        auto get = [&](int idx)->std::string_view {
            if (options.has_header) {
                if (idx < 0 || idx >= (int)cols.size()) return {};
                return cols[idx];
            } else {
                // fixed order: ts,symbol,price,qty,side
                return (idx>=0 && idx<(int)cols.size()) ? cols[idx] : std::string_view{};
            }
        };

        std::string_view ts_sv, sym_sv, price_sv, qty_sv, side_sv;
        if (options.has_header) {
            ts_sv    = get(idx_ts);
            sym_sv   = get(idx_sym);
            price_sv = get(idx_price);
            qty_sv   = get(idx_qty);
            side_sv  = get(idx_side);
        } else {
            if (cols.size() < 5) return false;
            ts_sv    = cols[0];
            sym_sv   = cols[1];
            price_sv = cols[2];
            qty_sv   = cols[3];
            side_sv  = cols[4];
        }

        // parse
        r.ts = 0;
        std::from_chars(ts_sv.data(), ts_sv.data()+ts_sv.size(), r.ts);

        std::string sym(sym_sv);
        r.sym = interner.intern(sym);

        r.price = std::strtod(std::string(price_sv).c_str(), nullptr);
        r.qty   = std::atoi(std::string(qty_sv).c_str());
        r.side  = side_sv.empty() ? 'B' : (char)std::toupper((unsigned char)side_sv[0]);
        if (r.side!='B' && r.side!='S') r.side='B';
        return true;
    }

    static void split(const std::string& s, std::vector<std::string>& out) {
        out.clear();
        std::stringstream ss(s);
        std::string item;
        while (std::getline(ss, item, ',')) out.push_back(item);
    }
    static void split_sv(const std::string& s, std::vector<std::string_view>& out) {
        out.clear();
        size_t start = 0;
        while (true) {
            size_t pos = s.find(',', start);
            if (pos == std::string::npos) {
                out.emplace_back(s.data()+start, s.size()-start);
                break;
            } else {
                out.emplace_back(s.data()+start, pos-start);
                start = pos+1;
            }
        }
    }
};
