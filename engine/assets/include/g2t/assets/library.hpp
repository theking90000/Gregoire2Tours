#pragma once

#include <g2t/assets/catalog.hpp>
#include <g2t/assets/error.hpp>
#include <g2t/assets/gltf.hpp>
#include <g2t/assets/mesh.hpp>
#include <g2t/assets/stream_queue.hpp>
#include <g2t/core/types.hpp>
#include <g2t/platform/file.hpp>

#include <optional>
#include <string>
#include <vector>

namespace g2t::assets {

enum class LoadState : u8 {
    Absent,  // not asked for yet
    Loading, // waiting in the download queue, or being downloaded
    Ready,
    Failed, // logged; the silhouette stands in, it is not retried
};

// The game's models, as the catalog lists them, loaded in two stages:
//
// - startup: the catalog, then the silhouettes file and the essential
//   models. The first screen waits for them (startup_state() == Ready);
// - streaming: then every other model, in the background, by priority, a few
//   downloads at a time. request() asks for a model sooner (or later); an
//   `on_demand` model (catalog) is downloaded only once requested. A
//   model that fails keeps its silhouette: logged, never retried, no crash.
//
// Files go through the given FileLoader, which the game updates every frame
// before this library. Nothing allocates in a frame where no file arrives;
// a model's memory is allocated when it arrives.
class Library {
public:
    static constexpr usize kDefaultMaxDownloads = 2;

    // Starts reading the catalog, relative to the loader's root. At most
    // `max_downloads` background downloads run at once.
    explicit Library(platform::FileLoader& files, std::string catalog_path = "catalog.json",
                     usize max_downloads = kDefaultMaxDownloads);

    // Collects the files that arrived and asks for the next ones. `now` only
    // times the loading in the log.
    void update(Seconds now);
    // Set before the first update and when the route changes. Unfiltered
    // libraries (tools) still stream the whole catalog.
    void keep_biomes(std::string_view current, std::string_view next = {});

    // Asks for every variant of `id` (or only `variant`) in the background at
    // `priority` (higher first, see StreamQueue), or changes its priority
    // while it still waits in the queue. Models being downloaded, ready or
    // failed are left alone. Possible as soon as the catalog is read;
    // downloads start once the startup is Ready. False for an id the catalog
    // does not have (yet), or a variant it does not have.
    bool request(AssetId id, Priority priority = kBackgroundPriority,
                 std::optional<usize> variant = std::nullopt);

    [[nodiscard]] u64 revision() const noexcept { return revision_; }
    // Background downloads running now.
    [[nodiscard]] usize downloads_in_flight() const noexcept { return downloads_.size(); }

    // Models waiting in the background queue.
    [[nodiscard]] usize queued_count() const noexcept {
        return queue_ ? queue_->queued_count() : 0;
    }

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

    // A background download.
    struct Download {
        u32                   model = 0; // index in models_
        platform::FileRequest request;
    };

    // Where a model (numbered for the queue) is in the catalog.
    struct ModelRef {
        u32 entry   = 0;
        u32 variant = 0;
    };

    void request_file(FileKind kind, std::string_view path, u32 entry = 0, u32 variant = 0);
    void start_streaming();
    void update_streaming(Seconds now);
    void receive_streamed(const Download& download, Seconds now);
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
    Seconds                        ready_at_ = 0.0;

    usize                         max_downloads_;
    std::vector<ModelRef>         models_;      // every variant of every entry
    std::vector<std::vector<u32>> model_index_; // [entry][variant] -> models_
    std::optional<StreamQueue>    queue_;
    std::vector<Download>         downloads_; // at most max_downloads_
    [[nodiscard]] bool            wanted(const Entry& entry) const noexcept;
    u64                           revision_ = 1;
    AssetId                       current_;
    AssetId                       next_;
    bool                          streaming_ = false;
};

} // namespace g2t::assets
