# Sound (C17): decoding at load (stb_vorbis), the mixer (real time, on the
# main thread), the output (sokol_audio, pushed from the main loop).
g2t_add_module(audio
    DEPS g2t::core g2t::platform
    PRIVATE_DEPS sokol stb_vorbis yyjson)
