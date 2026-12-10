#pragma once
#include "../pch.h"

namespace auth
{
    std::string hwid();
    bool        verify(const std::string& key);
    void        load_key();
    void        save_key(const std::string& key);
    const char* status_text();
}