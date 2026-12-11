#pragma once

#include <sokol_gfx.h>

#include <utility>

namespace g2t::gfx {

// Unique owner of a sokol_gfx resource id: destroys it on scope exit.
// Move-only, like every type owning a GPU resource.
template <typename Id, void (*Destroy)(Id)>
class Resource {
public:
    Resource() noexcept = default;
    explicit Resource(Id id) noexcept : id_(id) {}
    ~Resource() { reset(); }

    Resource(const Resource&)            = delete;
    Resource& operator=(const Resource&) = delete;
    Resource(Resource&& other) noexcept : id_(std::exchange(other.id_, Id{})) {}
    Resource& operator=(Resource&& other) noexcept {
        if (this != &other) {
            reset();
            id_ = std::exchange(other.id_, Id{});
        }
        return *this;
    }

    [[nodiscard]] Id   get() const noexcept { return id_; }
    [[nodiscard]] bool valid() const noexcept { return id_.id != SG_INVALID_ID; }

    void reset() noexcept {
        if (valid()) {
            Destroy(id_);
            id_ = Id{};
        }
    }

private:
    Id id_{};
};

using Buffer   = Resource<sg_buffer, sg_destroy_buffer>;
using Shader   = Resource<sg_shader, sg_destroy_shader>;
using Pipeline = Resource<sg_pipeline, sg_destroy_pipeline>;
using Texture  = Resource<sg_image, sg_destroy_image>;
using View     = Resource<sg_view, sg_destroy_view>;
using Sampler  = Resource<sg_sampler, sg_destroy_sampler>;

} // namespace g2t::gfx
