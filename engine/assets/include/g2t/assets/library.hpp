#pragma once

#include <g2t/assets/catalog.hpp>
#include <g2t/assets/error.hpp>
#include <g2t/assets/gltf.hpp>
#include <g2t/assets/mesh.hpp>
#include <g2t/core/types.hpp>
#include <g2t/platform/file.hpp>

#include <optional>
#include <string>
#include <vector>

namespace g2t::assets {

enum class LoadState : u8 {
    Absent,  // not asked for yet
    Loading, // being downloaded or read
    Ready,
    Failed, // logged; the silhouette stands in
};

// The game's models, as the catalog lists them. At startup it reads the
// catalog, then the silhouettes file and the essential models: the first
// screen waits for them (startup_state() == Ready). The other models stay
// Absent for now (background streaming: C02 T6).
//
// Files go through the given FileLoader, which the game updates every frame
// before this library.
class Library {
public:
    // Starts reading the catalog, relative to the loader's root.
    explicit Library(platform::FileLoader& files, std::string catalog_path = "catalog.json");

    // Collects the files that arrived and asks for the next ones. `now` only
    // times the startup in the log.
    void update(Seconds now);

    // Ready once the catalog, the silhouettes and every essential model are
    // loaded; Failed as soon as one of them cannot be (see error()).
    [[nodiscard]] LoadState startup_state() const noexcept { return startup_; }

    // Startup progress in [0, 1], by bytes once their sizes are known.
    [[nodiscard]] f32 startup_progress() const noexcept;

    // Why the startup failed: names the file and what is wrong.
    [[nodiscard]] const Error& error() const noexcept { return error_; }

    // Bytes read for the startup so far.
    [[nodiscard]] u64 startup_bytes() const noexcept;

    // Null until the catalog is read.
    [[nodiscard]] const Catalog* catalog() const noexcept;

    [[nodiscard]] LoadState state(AssetId id, usize variant = 0) const noexcept;

    // The model once Ready, else null.
    [[nodiscard]] const Mesh* model(AssetId id, usize variant = 0) const noexcept;

    // The stand-in box, available once the startup is Ready.
    [[nodiscard]] const Mesh* silhouette(AssetId id, usize variant = 0) const noexcept;

    // Logs every catalog entry: id, category, triangles, size in metres,
    // state.
    void log_catalog() const;

private:
    enum class FileKind : u8 { Catalog, Silhouettes, Model };

    // A startup file: kept after it arrives, for the progress and the log.
    struct StartupFile {
        FileKind               kind = FileKind::Model;
        platform::FileRequest  request;
        u32                    entry   = 0; // models only
        u32                    variant = 0;
        platform::FileProgress progress;
        bool                   done = false;
    };

    struct Slot {
        LoadState state = LoadState::Absent;
        Mesh      model;
        Mesh      silhouette;
    };

    void request(FileKind kind, std::string_view path, u32 entry = 0, u32 variant = 0);
    void receive(StartupFile& file, platform::FileData bytes);
    void receive_catalog(const platform::FileData& bytes);
    void receive_silhouettes(const platform::FileData& bytes);
    void fail(std::string message);
    [[nodiscard]] const Slot* slot(AssetId id, usize variant) const noexcept;

    platform::FileLoader*          files_; // never null
    std::string                    catalog_path_;
    std::optional<Catalog>         catalog_;
    std::vector<std::vector<Slot>> slots_; // [entry][variant], as in the catalog
    std::vector<StartupFile>       startup_files_;
    LoadState                      startup_ = LoadState::Loading;
    Error                          error_;
    std::optional<Seconds>         started_at_;
};

} // namespace g2t::assets
