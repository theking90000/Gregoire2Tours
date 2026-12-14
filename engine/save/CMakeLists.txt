# The save (C30): versioned JSON documents kept in a platform::Storage.
# yyjson is public: a migration (json_document.hpp) edits yyjson's tree.
g2t_add_module(save DEPS g2t::core g2t::platform yyjson)
