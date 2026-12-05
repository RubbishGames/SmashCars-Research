#pragma once
#include <filesystem>
#include <iosfwd>
#include <string_view>

namespace research {

class Evidence {
public:
    static void build(const std::filesystem::path& database, const std::filesystem::path& export_dir,
                      const std::filesystem::path& instructions = {}, const std::filesystem::path& rtti = {});

    explicit Evidence(const std::filesystem::path& database);
    ~Evidence();
    Evidence(const Evidence&) = delete;
    Evidence& operator=(const Evidence&) = delete;

    void stats(std::ostream& out) const;
    void find(std::string_view query, std::ostream& out) const;
    void catalog(std::string_view query, std::ostream& out) const;
    void strings(std::string_view query, std::ostream& out) const;
    void rtti(std::string_view query, std::ostream& out) const;
    void show(std::string_view address, std::ostream& out) const;
    void assembly(std::string_view address, std::ostream& out) const;
    void diagnose(std::string_view address, std::ostream& out) const;
private:
    struct Impl;
    Impl* impl_;
};

}
