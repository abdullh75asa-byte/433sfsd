#pragma once
#include "../pch.h"

struct Vec3 { float x, y, z; };

class NativeContext
{
public:
    void* m_return = nullptr;
    uint32_t m_argCount = 0;
    void* m_args = nullptr;
    uint32_t m_dataCount = 0;
    alignas(16) uint8_t m_vectorData[0xB0]{};

    uint64_t m_argBuf[40]{};
    uint64_t m_retBuf[16]{};

    NativeContext() { m_return = m_retBuf; m_args = m_argBuf; }

    template <typename T> void push(T value) { m_argBuf[m_argCount++] = *reinterpret_cast<uint64_t*>(&value); }

    template <typename T> T result(size_t idx = 0) const { return *reinterpret_cast<const T*>(&m_retBuf[idx]); }
};

namespace invoker
{
    bool init();

    inline void (*g_invoke)(NativeContext*) = nullptr;
    inline void (*g_setVectorResults)(NativeContext*) = nullptr;

    template <typename R = void, typename... A>
    R call(uint64_t hash, A... args)
    {
        if (!g_invoke || !hash) return R{};
        NativeContext ctx;
        (ctx.push(args), ...);
        std::reverse(ctx.m_argBuf, ctx.m_argBuf + ctx.m_argCount);
        reinterpret_cast<void (*)(uint64_t, NativeContext*)>(g_invoke)(hash, &ctx);
        if (ctx.m_dataCount && g_setVectorResults) g_setVectorResults(&ctx);
        if constexpr (!std::is_void_v<R>) return ctx.result<R>();
    }

    template <typename... A>
    Vec3 call_vec3(uint64_t hash, A... args)
    {
        if (!g_invoke || !hash) return {};
        NativeContext ctx;
        ctx.m_return = ctx.m_vectorData;
        (ctx.push(args), ...);
        std::reverse(ctx.m_argBuf, ctx.m_argBuf + ctx.m_argCount);
        reinterpret_cast<void (*)(uint64_t, NativeContext*)>(g_invoke)(hash, &ctx);
        if (ctx.m_dataCount && g_setVectorResults) g_setVectorResults(&ctx);
        return *reinterpret_cast<Vec3*>(ctx.m_vectorData);
    }

    bool     screen_from_world(const Vec3& world, ImVec2& out);
    uint64_t hash(const char* name);
    void     load_database(const std::filesystem::path& dir);

    inline std::unordered_map<std::string, uint64_t> g_db;
    inline std::mutex g_dbMutex;
}

#define NAT(name, ...)  invoker::call<uint64_t>(invoker::hash(name), __VA_ARGS__)
#define NATV(name, ...) invoker::call<void>(invoker::hash(name), __VA_ARGS__)
#define NATF(name, ...) invoker::call<float>(invoker::hash(name), __VA_ARGS__)
#define NATI(name, ...) invoker::call<int>(invoker::hash(name), __VA_ARGS__)
#define NATB(name, ...) invoker::call<bool>(invoker::hash(name), __VA_ARGS__)
#define NATV3(name, ...) invoker::call_vec3(invoker::hash(name), __VA_ARGS__)