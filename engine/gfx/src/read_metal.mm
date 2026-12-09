// Reading a rendered image back with Metal (C19's screenshots): sokol_gfx
// has no read-back, so this goes under it, with its device and queue.

#include "read_back.hpp"

#import <Metal/Metal.h>

#include <format>

namespace g2t::gfx {

std::expected<Screenshot, std::string> read_metal(sg_image image, sg_pixel_format format,
                                                  i32 width, i32 height) {
    const bool bgra = format == SG_PIXELFORMAT_BGRA8;
    if (!bgra && format != SG_PIXELFORMAT_RGBA8) {
        return std::unexpected(std::format("cannot read pixel format {}", static_cast<int>(format)));
    }
    const sg_mtl_image_info   info    = sg_mtl_query_image_info(image);
    const id<MTLTexture>      texture = (__bridge id<MTLTexture>)info.tex[info.active_slot];
    const id<MTLCommandQueue> queue   = (__bridge id<MTLCommandQueue>)sg_mtl_command_queue();
    if (texture == nil || queue == nil) {
        return std::unexpected(std::string("no Metal texture or queue to read from"));
    }

    // The texture is private to the GPU: copy it into a buffer the CPU
    // sees. The queue runs in order, so this comes after the frame that
    // drew it (already committed by sg_commit).
    const auto           columns = static_cast<NSUInteger>(width);
    const auto           rows    = static_cast<NSUInteger>(height);
    const NSUInteger     stride  = columns * 4;
    const id<MTLBuffer>  buffer  = [queue.device newBufferWithLength:stride * rows
                                                           options:MTLResourceStorageModeShared];
    const id<MTLCommandBuffer>      commands = [queue commandBuffer];
    const id<MTLBlitCommandEncoder> blit     = [commands blitCommandEncoder];
    [blit copyFromTexture:texture
                 sourceSlice:0
                 sourceLevel:0
                sourceOrigin:MTLOriginMake(0, 0, 0)
                  sourceSize:MTLSizeMake(columns, rows, 1)
                    toBuffer:buffer
           destinationOffset:0
      destinationBytesPerRow:stride
    destinationBytesPerImage:stride * rows];
    [blit endEncoding];
    [commands commit];
    [commands waitUntilCompleted];
    if (commands.status != MTLCommandBufferStatusCompleted) {
        return std::unexpected(std::string("the GPU failed to copy the frame"));
    }

    // Metal's rows are top first, like a PNG's; alpha is dropped.
    Screenshot shot{.width = width, .height = height, .rgb = {}};
    shot.rgb.resize(columns * rows * 3);
    const auto* const pixels = static_cast<const u8*>(buffer.contents);
    for (NSUInteger i = 0; i < columns * rows; ++i) {
        const u8* const pixel = pixels + (i * 4);
        u8* const       out   = shot.rgb.data() + (i * 3);
        out[0]                = bgra ? pixel[2] : pixel[0];
        out[1]                = pixel[1];
        out[2]                = bgra ? pixel[0] : pixel[2];
    }
    return shot;
}

} // namespace g2t::gfx
