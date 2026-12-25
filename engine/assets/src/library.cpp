#include <g2t/assets/library.hpp>
#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>

#include <algorithm>
#include <cstring>
#include <format>
#include <utility>

namespace g2t::assets {

namespace {

// Share of the startup progress bar taken by the catalog: it is tiny, but
// its size is unknown until it arrives and the other files wait for it.
constexpr f32 kCatalogShare = 0.05f;

[[nodiscard]] f64 kilobytes(u64 bytes) noexcept {
    return static_cast<f64>(bytes) / 1024.0;
}

[[nodiscard]] std::string_view name(LoadState state) noexcept {
    switch (state) {
    case LoadState::Absent: return "absent";
    case LoadState::Loading: return "loading";
    case LoadState::Ready: return "ready";
    case LoadState::Failed: return "failed";
    }
    return "?";
}

} // namespace

Library::Library(platform::FileLoader& files, std::string catalog_path, usize max_downloads)
    : files_(&files), catalog_path_(std::move(catalog_path)),
      max_downloads_(max_downloads > 0 ? max_downloads : 1) {
    request_file(FileKind::Catalog, catalog_path_);
}

void Library::request_file(FileKind kind, std::string_view path, u32 entry, u32 variant) {
    const std::optional<platform::FileRequest> request = files_->request(path);
    if (!request) {
        fail(std::format("{}: too many files requested at once", path));
        return;
    }
    startup_files_.push_back({
        .kind     = kind,
        .request  = *request,
        .entry    = entry,
        .variant  = variant,
        .progress = {},
        .done     = false,
    });
}

void Library::fail(std::string message) {
    if (startup_ == LoadState::Failed) {
        return;
    }
    startup_ = LoadState::Failed;
    error_   = {std::move(message)};
    log::error("assets: {}", error_.message);
}

void Library::update(Seconds now) {
    if (!started_at_) {
        started_at_ = now;
    }
    if (startup_ == LoadState::Ready) {
        update_streaming(now);
        return;
    }
    if (startup_ != LoadState::Loading) {
        return;
    }

    // By index: receiving the catalog adds the next files to the list.
    for (usize i = 0; i < startup_files_.size() && startup_ == LoadState::Loading; ++i) {
        if (startup_files_[i].done) {
            continue;
        }
        const platform::FileRequest request = startup_files_[i].request;
        startup_files_[i].progress          = files_->progress(request);
        if (files_->status(request) == platform::FileStatus::Pending) {
            continue;
        }
        const std::string path(files_->path(request));
        auto              bytes = files_->take(request);
        startup_files_[i].done  = true;
        if (!bytes) {
            fail(std::format("cannot read an essential file: {}", bytes.error().message()));
            break;
        }
        startup_files_[i].progress = {.loaded = bytes->size(), .total = bytes->size()};
        const u32  entry           = startup_files_[i].entry;
        const u32  variant         = startup_files_[i].variant;
        const auto kind            = startup_files_[i].kind;
        log::info("assets: {} read ({:.1f} KB), startup at {:.0f}%", path, kilobytes(bytes->size()),
                  startup_progress() * 100.0f);
        switch (kind) {
        case FileKind::Catalog: receive_catalog(*bytes); break;
        case FileKind::Silhouettes: receive_silhouettes(*bytes); break;
        case FileKind::Model: {
            auto mesh = load_glb(*bytes, path);
            if (!mesh) {
                slots_[entry][variant].state = LoadState::Failed;
                fail(std::move(mesh.error().message));
                break;
            }
            slots_[entry][variant].model = std::move(*mesh);
            slots_[entry][variant].state = LoadState::Ready;
            break;
        }
        }
    }

    const bool all_done = std::ranges::all_of(startup_files_, &StartupFile::done);
    if (startup_ == LoadState::Loading && catalog_ && all_done) {
        startup_  = LoadState::Ready;
        ready_at_ = now;
        log::info("assets: startup ready in {:.2f} s: {} files, {:.1f} KB",
                  now - started_at_.value_or(now), startup_files_.size(),
                  kilobytes(startup_bytes()));
        start_streaming();
        update_streaming(now);
    }
}

bool Library::request(AssetId id, Priority priority, std::optional<usize> variant) {
    if (!catalog_ || !queue_) {
        return false;
    }
    const Entry* entry = catalog_->find(id);
    if (entry == nullptr || (variant && *variant >= entry->variants.size())) {
        return false;
    }
    const auto  index = static_cast<usize>(entry - catalog_->entries().data());
    const usize first = variant.value_or(0);
    const usize last  = variant ? *variant + 1 : entry->variants.size();
    for (usize v = first; v < last; ++v) {
        Slot& slot = slots_[index][v];
        if (slot.state != LoadState::Absent && !queue_->is_queued(model_index_[index][v])) {
            continue; // downloading, ready or failed
        }
        queue_->push(model_index_[index][v], priority);
        slot.state = LoadState::Loading;
    }
    return true;
}

bool Library::wanted(const Entry& entry) const noexcept {
    return !current_.is_valid() || entry.biomes.empty() ||
           std::ranges::any_of(entry.biomes, [this](const std::string& tag) {
               return tag == "*" || asset_id(tag) == current_ || asset_id(tag) == next_;
           });
}

void Library::keep_biomes(std::string_view current, std::string_view next) {
    const auto active = asset_id(current);
    const auto ahead  = next.empty() ? AssetId{} : asset_id(next);
    if (active == current_ && ahead == next_) {
        return;
    }
    ++revision_;
    current_ = active;
    next_    = ahead;
    if (!streaming_ || !catalog_ || !queue_) {
        return;
    }
    auto&      queue   = *queue_;
    const auto entries = catalog_->entries();
    for (usize e = 0; e < entries.size(); ++e) {
        const auto& entry = entries[e];
        if (entry.on_demand) {
            continue;
        }
        if (wanted(entry)) {
            request(entry.id, entry.essential ? 2 : 1);
            continue;
        }
        for (usize v = 0; v < entry.variants.size(); ++v) {
            const u32 index = model_index_[e][v];
            queue.forget(index);
            auto& slot = slots_[e][v];
            slot.state = LoadState::Absent;
            slot.model = Mesh{};
        }
    }
}

void Library::start_streaming() {
    if (!catalog_ || !queue_) {
        return; // the startup is Ready only with a catalog
    }
    const Catalog&     catalog = *catalog_;
    const StreamQueue& queue   = *queue_;
    streaming_                 = true;
    for (const Entry& entry : catalog.entries()) {
        if (!entry.essential && !entry.on_demand && wanted(entry)) {
            request(entry.id, kBackgroundPriority);
        }
    }
    log::info("assets: streaming {} models in the background, {} at a time", queue.queued_count(),
              max_downloads_);
}

void Library::update_streaming(Seconds now) {
    if (!streaming_ || !catalog_ || !queue_) {
        return;
    }
    const Catalog& catalog = *catalog_;
    StreamQueue&   queue   = *queue_;
    // Arrivals first: each frees a download slot.
    for (usize i = downloads_.size(); i-- > 0;) {
        if (files_->status(downloads_[i].request) == platform::FileStatus::Pending) {
            continue;
        }
        const Download download = downloads_[i];
        downloads_[i]           = downloads_.back();
        downloads_.pop_back();
        queue.finish(download.model);
        receive_streamed(download, now);
    }
    while (downloads_.size() < max_downloads_) {
        const std::optional<u32> model = queue.next();
        if (!model) {
            break;
        }
        const ModelRef ref     = models_[*model];
        const Model&   file    = catalog.entries()[ref.entry].variants[ref.variant];
        const auto     request = files_->request(file.file);
        if (!request) {
            queue.finish(*model);
            slots_[ref.entry][ref.variant].state = LoadState::Failed;
            log::warning("assets: {}: too many files requested at once, silhouette kept",
                         file.file);
            continue;
        }
        downloads_.push_back({.model = *model, .request = *request});
    }
}

void Library::receive_streamed(const Download& download, Seconds now) {
    if (!catalog_) {
        return; // streaming needs the catalog
    }
    ++revision_;
    const ModelRef ref   = models_[download.model];
    const Entry&   entry = catalog_->entries()[ref.entry];
    const Model&   file  = entry.variants[ref.variant];
    Slot&          slot  = slots_[ref.entry][ref.variant];
    auto           bytes = files_->take(download.request);
    if (slot.state == LoadState::Absent && queue_) {
        // The plane has already left. Consume the file without decoding.
        queue_->forget(download.model);
        return;
    }
    if (!bytes) {
        slot.state = LoadState::Failed;
        log::warning("assets: {} failed, silhouette kept: {}", entry.name, bytes.error().message());
        return;
    }
    auto mesh = load_glb(*bytes, file.file);
    if (!mesh) {
        slot.state = LoadState::Failed;
        log::warning("assets: {} failed, silhouette kept: {}", entry.name, mesh.error().message);
        return;
    }
    log::info("assets: {} streamed: {} ({:.1f} KB, {} triangles), {:.2f} s after startup",
              entry.name, file.file, kilobytes(bytes->size()), mesh->triangle_count(),
              now - ready_at_);
    slot.model = std::move(*mesh);
    slot.state = LoadState::Ready;
}

void Library::receive_catalog(const platform::FileData& bytes) {
    std::string text(bytes.size(), '\0');
    std::memcpy(text.data(), bytes.data(), bytes.size());
    auto parsed = Catalog::parse(text, catalog_path_);
    if (!parsed) {
        fail(std::move(parsed.error().message));
        return;
    }
    const Catalog& catalog = catalog_.emplace(std::move(*parsed));

    slots_.clear();
    models_.clear();
    model_index_.clear();
    const auto all = catalog.entries();
    for (u32 e = 0; e < all.size(); ++e) {
        slots_.emplace_back(all[e].variants.size());
        model_index_.emplace_back();
        for (u32 v = 0; v < all[e].variants.size(); ++v) {
            model_index_.back().push_back(static_cast<u32>(models_.size()));
            models_.push_back({.entry = e, .variant = v});
        }
    }
    queue_.emplace(models_.size(), max_downloads_);
    downloads_.reserve(max_downloads_);
    request_file(FileKind::Silhouettes, catalog.silhouettes());
    const auto entries = catalog.entries();
    for (u32 e = 0; e < entries.size(); ++e) {
        if (!entries[e].essential || !wanted(entries[e])) {
            continue;
        }
        for (u32 v = 0; v < entries[e].variants.size(); ++v) {
            slots_[e][v].state = LoadState::Loading;
            request_file(FileKind::Model, entries[e].variants[v].file, e, v);
        }
    }
}

void Library::receive_silhouettes(const platform::FileData& bytes) {
    if (!catalog_) {
        return; // requested only once the catalog is read
    }
    auto parts = load_glb_parts(bytes, catalog_->silhouettes());
    if (!parts) {
        fail(std::move(parts.error().message));
        return;
    }
    const auto entries = catalog_->entries();
    for (usize e = 0; e < entries.size(); ++e) {
        for (usize v = 0; v < entries[e].variants.size(); ++v) {
            const std::string& name = entries[e].variants[v].silhouette;
            const auto         part = std::ranges::find(*parts, name, &NamedMesh::name);
            if (part == parts->end()) {
                fail(std::format("{}: no silhouette \"{}\" for {}", catalog_->silhouettes(), name,
                                 entries[e].name));
                return;
            }
            slots_[e][v].silhouette = part->mesh;
        }
    }
}

f32 Library::startup_progress() const noexcept {
    if (startup_ == LoadState::Ready) {
        return 1.0f;
    }
    G2T_ASSERT(!startup_files_.empty() && startup_files_.front().kind == FileKind::Catalog);
    const StartupFile& catalog = startup_files_.front();
    if (!catalog.done) {
        return kCatalogShare * catalog.progress.fraction();
    }

    // The files after the catalog: by bytes once every size is known, by
    // count before that.
    const auto rest = std::span(startup_files_).subspan(1);
    if (rest.empty()) {
        return kCatalogShare;
    }
    u64   loaded = 0;
    u64   total  = 0;
    usize done   = 0;
    bool  sized  = true;
    for (const StartupFile& file : rest) {
        loaded += file.progress.loaded;
        total += file.progress.total;
        done += file.done ? 1 : 0;
        sized = sized && file.progress.total > 0;
    }
    const f32 share = sized ? static_cast<f32>(static_cast<f64>(loaded) / static_cast<f64>(total))
                            : static_cast<f32>(done) / static_cast<f32>(rest.size());
    return kCatalogShare + ((1.0f - kCatalogShare) * share);
}

u64 Library::startup_bytes() const noexcept {
    u64 bytes = 0;
    for (const StartupFile& file : startup_files_) {
        bytes += file.done ? file.progress.loaded : 0;
    }
    return bytes;
}

const Catalog* Library::catalog() const noexcept {
    return catalog_ ? &*catalog_ : nullptr;
}

const Library::Slot* Library::slot(AssetId id, usize variant) const noexcept {
    if (!catalog_) {
        return nullptr;
    }
    const Entry* entry = catalog_->find(id);
    if (entry == nullptr || variant >= entry->variants.size()) {
        return nullptr;
    }
    const auto index = static_cast<usize>(entry - catalog_->entries().data());
    return &slots_[index][variant];
}

LoadState Library::state(AssetId id, usize variant) const noexcept {
    const Slot* found = slot(id, variant);
    return found != nullptr ? found->state : LoadState::Absent;
}

const Mesh* Library::model(AssetId id, usize variant) const noexcept {
    const Slot* found = slot(id, variant);
    return found != nullptr && found->state == LoadState::Ready ? &found->model : nullptr;
}

const Mesh* Library::silhouette(AssetId id, usize variant) const noexcept {
    const Slot* found = slot(id, variant);
    return found != nullptr && !found->silhouette.indices.empty() ? &found->silhouette : nullptr;
}

void Library::log_catalog() const {
    if (!catalog_) {
        return;
    }
    const auto entries = catalog_->entries();
    log::info("assets: catalog {}, {} entries", catalog_path_, entries.size());
    for (usize e = 0; e < entries.size(); ++e) {
        const Entry& entry = entries[e];
        for (usize v = 0; v < entry.variants.size(); ++v) {
            const Model& model = entry.variants[v];
            const Vec3   size  = model.bounds.size();
            log::info("assets:   {}{} ({}{}): {} triangles, {:.1f} x {:.1f} x {:.1f} m, {}",
                      entry.name, entry.variants.size() > 1 ? std::format("[{}]", v) : "",
                      assets::name(entry.category), entry.essential ? ", essential" : "",
                      model.triangles, size.x, size.y, size.z, name(slots_[e][v].state));
        }
    }
}

} // namespace g2t::assets
