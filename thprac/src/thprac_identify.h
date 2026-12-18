#pragma once

#include <stdint.h>
#include "utils.h"

struct THInitFunc {
    void (*func)();

    void operator()() const {
        func();
    }

    __forceinline explicit operator bool() const;
};

extern void DummyInit32();
extern void DummyInit64();

#ifdef THPRAC_DLL
__forceinline THInitFunc::operator bool() const {
    return this->func && this->func != DummyInit32 && this->func != DummyInit64;
}

#if defined(TH_X64)

#define TH_INIT_FUNC_32(func) THInitFunc(DummyInit32)
#define TH_INIT_FUNC_64(func) THInitFunc(func##Real)

#define TH_INIT_FUNC_32_DECL(func) 
#define TH_INIT_FUNC_64_DECL(func) void func##Real();

#elif defined(TH_X86)

#define TH_INIT_FUNC_32(func) THInitFunc(func##Real)
#define TH_INIT_FUNC_64(func) THInitFunc(DummyInit64)

#define TH_INIT_FUNC_32_DECL(func) void func##Real();
#define TH_INIT_FUNC_64_DECL(func) 

#endif
#else
__forceinline THInitFunc::operator bool() const {
    return this->func;
}

#define TH_INIT_FUNC_32_DECL(func)
#define TH_INIT_FUNC_64_DECL(func)

#define TH_INIT_FUNC_32(func) THInitFunc(DummyInit32)
#define TH_INIT_FUNC_64(func) THInitFunc(DummyInit64)

#endif // THPRAC_DLL
#define TH_INIT_FUNC_NULL THInitFunc{}

enum THGameType {
    TYPE_ERROR = 0,
    TYPE_ORIGINAL = 1,
    TYPE_MODDED = 2,
    TYPE_THCRAP = 3,
    TYPE_CHINESE = 4,
    TYPE_SCHINESE = 5,
    TYPE_TCHINESE = 6,
    TYPE_NYASAMA = 7,
    TYPE_STEAM = 8,
    TYPE_UNCERTAIN = 9,
    TYPE_MALICIOUS = 10,
    TYPE_UNKNOWN = 11,
};

enum THGameID : uint8_t {
    ID_UNKNOWN = 0,
    ID_ALCOSTG,
    ID_TH01,
    ID_TH02,
    ID_TH03,
    ID_TH04,
    ID_TH05,
    ID_TH06,
    ID_TH06NC,
    ID_TH07,
    ID_TH075,
    ID_TH08,
    ID_TH09,
    ID_TH095,
    ID_TH10,
    ID_TH105,
    ID_TH11,
    ID_TH12,
    ID_TH123,
    ID_TH125,
    ID_TH128,
    ID_TH13,
    ID_TH135,
    ID_TH14,
    ID_TH143,
    ID_TH145,
    ID_TH15,
    ID_TH155,
    ID_TH16,
    ID_TH165,
    ID_TH17,
    ID_TH175,
    ID_TH18,
    ID_TH185,
    ID_TH19,
    ID_TH20,
    ID_TH_MAX,
};

struct alignas(8) ExeInfo {
    uint32_t timeStamp;
    uint32_t textSize;

    operator bool() {
        return timeStamp && textSize;
    }

    bool operator==(const ExeInfo& rhs) {
        return timeStamp == rhs.timeStamp && textSize == rhs.textSize;
    }
};

// TODO: rearrange struct for better packing on x64
#pragma warning(push)
#pragma warning(disable: 4324)
struct THGameVersion {
    THGameID gameId;
    // No need to have a "has_thprac" bool, initFunc already indicates this.
    THInitFunc initFunc;
    bool has_vpatch;
    bool has_oilp;
    ExeInfo exeInfo;
    uint16_t oepCode[10];

    inline uintptr_t get_bits() const {
        if (!initFunc.func) {
            return 0;
        }
#if THPRAC_DLL
#if TH_X86
        if (initFunc.func == DummyInit64) {
            return 64;
        }
        else {
            return 32;
        }
#endif
#if TH_X64
        if (initFunc.func == DummyInit32) {
            return 32;
        }
        else {
            return 64;
        }
#endif
#else
        if (initFunc.func == DummyInit32) {
            return 32;
        } else if (initFunc.func == DummyInit64) {
            return 64;
        } else {
            __debugbreak();
            __assume(false);
        }
#endif
    }
};
#pragma warning(pop)

struct THKnownGame {
    const THGameVersion* ver;
    THGameType type;
    uint32_t metroHash[4];
};

extern const THGameVersion gGameVersions[];
extern const THKnownGame gKnownGames[];
extern const char* gThGameStrs[];

extern const unsigned int gGameVersionsCount;
extern const unsigned int gKnownGamesCount;

enum ThVersionArrOffset {
    VER_ALCOSTG,
    VER_TH06,
    VER_TH06NC_V1_07A,
    VER_TH06NC_V1_07B,
    VER_TH06NC_V1_08,
    VER_TH06NC_V1_09,
    VER_TH07,
    VER_TH075,
    VER_TH08,
    VER_TH09,
    VER_TH09_V1_00A,
    VER_TH095,
    VER_TH10,
    VER_TH105,
    VER_TH11,
    VER_TH12,
    VER_TH123,
    VER_TH125,
    VER_TH128,
    VER_TH13,
    VER_TH135,
    VER_TH14,
    VER_TH143,
    VER_TH145,
    VER_TH15,
    VER_TH155,
    VER_TH16,
    VER_TH165,
    VER_TH17,
    VER_TH175,
    VER_TH175_V1_15,
    VER_TH18,
    VER_TH185,
    VER_TH19_V1_00A,
    VER_TH19_V1_10C,
    VER_TH20,
    VER_MAX,
};

ExeInfo GetExeInfo(const void* mod, size_t len);
ExeInfo GetRemoteExeInfo(void* hProc, uint64_t mod);

const THGameVersion* IdentifyExe(const void* buf, size_t len, ExeInfo* outInfo);
const THGameVersion* IdentifyExe(const wchar_t* path, ExeInfo* outInfo);
const THGameVersion* IdentifyRemoteExe(void* hProc, uintptr_t mod, ExeInfo* outInfo);

bool IdentifyKnownGame(THKnownGame& out, uint16_t (&outOepCode)[10], const uint8_t* buf, size_t size, ExeInfo* outInfo);
bool IdentifyKnownGame(THKnownGame& out, uint16_t (&outOepCode)[10], const wchar_t* fn, ExeInfo* outInfo);

THGameID ParseExeName(const wchar_t* name, size_t name_len);

#define METRO_HASH_FORMAT "{ 0x%04x, 0x%04x, 0x%04x, 0x%04x }"
#define METRO_HASH_ARGS(h) (h)[0], (h)[1], (h)[2], (h)[3]

#define OEP_CODE_FORMAT "{ 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x }"
#define OEP_CODE_ARGS(o) (o)[0], (o)[1], (o)[2], (o)[3], (o)[4], (o)[5], (o)[6], (o)[7], (o)[8], (o)[9]
