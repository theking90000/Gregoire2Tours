# Sound (C17): decoding at load (stb_vorbis), the mixer (real time, on the
# device's thread, C20 T6), the output (sokol_audio in callback mode).
g2t_add_module(audio
    DEPS g2t::core g2t::platform
    PRIVATE_DEPS sokol stb_vorbis yyjson)
