#pragma once
#include "thprac_games.h"
#include "thprac_utils.h"
#include <d3d11.h>

namespace TH06NC {
    enum VERSION {
        VER_1_07A,
        VER_1_07B,
        VER_1_08,
        __VER_CNT,
    };
    VERSION gameVersion;


//-------------------------------------------------------------------------
// Hook RVAs --------------------------------------------------------------

#define HOOK_LIST(X)                                             \
    /*                           V1_07A     V1_07B     V1_08*/   \
    X(PAUSE_MENU_LOAD_OPTS,      0x9f59,    0xa689,    0x0)      \
    X(PAUSE_MENU_RETURN_TITLE,   0xa753,    0xae83,    0x0)      \
    X(PAUSE_MENU_TICK_END,       0xae9d,    0xb5cd,    0x0)      \
    X(PRAC_GAME_OVER_SET_STATE,  0xb57e,    0xbcae,    0x0)      \
    X(SPELL_PRAC_END_LOAD_OPTS,  0xc1d0,    0xc900,    0x0)      \
    X(SPELL_PRAC_EXIT_RPY_SAVE,  0xc737,    0xce67,    0x0)      \
    X(SPELL_PRAC_KEEP_BGM_FLAG,  0xc882,    0xcfb2,    0x0)      \
    X(ECL_RETRIEVE_SHOT_ID,      0x23a1d,   0x238cd,   0x897ca)  \
    X(SPELL_ATTEMPT_CNT_INCR,    0x27b7a,   0x27a2a,   0x8d93a)  \
    X(SPELL_CAPTURE_CNT_INCR,    0x27cdd,   0x27b8d,   0x8daad)  \
    X(ECL_SET_IC0,               0x2e968,   0x30288,   0x92e88)  \
    X(ECL_SET_IC1,               0x2e976,   0x30296,   0x92e96)  \
    X(ECL_MODULO_GET_BOSS_TIME,  0x31ed7,   0x337f7,   0x963f7)  \
    X(FUNCSET_PATCHY_GET_LAST3,  0x333d0,   0x34cf0,   0x978f0)  \
    X(FUNCSET_QED_GET_HEALTH,    0x35864,   0x37184,   0x99cf4)  \
    X(FUNCSET_DH_GET_HEALTH,     0x35a4a,   0x3736a,   0x99eda)  \
    X(BOSS_INTERRUPT_SET,        0x36e5a,   0x3877a,   0x80aca)  \
    X(ECL_TIMELINE_RET,          0x36f12,   0x38832,   0x80b82)  \
    X(ENEMY_MGR_TICK_BOSS_TIME,  0x3816f,   0x39a8f,   0x81dbf)  \
    X(ENEMY_MGR_TICK_TIMELINE,   0x381f9,   0x39b19,   0x81e81)  \
    X(PAUSE_MENU_BGM_PAUSE,      0x3a313,   0x3bba3,   0x75e14)  \
    X(GAME_MANAGER_TICK_TIMER,   0x3a7bd,   0x3c04d,   0x0)      \
    X(RUN_START_SET_POWER,       0x3aaa4,   0x3c334,   0x76871)  \
    X(PRAC_HIGH_SCORE_READ,      0x3ae6f,   0x3c6e9,   0x76996)  \
    X(GAME_MGR_REG_BG_FF_CHECK,  0x3b4b5,   0x3cd35,   0x76fc3)  \
    X(GAME_MGR_REG_BGM_PICK,     0x3b611,   0x3ce91,   0x77210)  \
    X(GAME_MGR_REG_PLAY_BGM,     0x3b61b,   0x3ce9b,   0x7721a)  \
    X(NO_STAGE_SET_RETURN_STATE, 0x3b66a,   0x3ceea,   0x0)      \
    X(GAME_MANAGER_REGISTERED,   0x3b69d,   0x3cf1d,   0x7729d)  \
    X(GAME_MGR_END_PAUSE_BGM,    0x3b6cb,   0x3cf4b,   0x5a874)  \
    X(POST_ON_TICK,              0x3bf59,   0x3d7d9,   0x268f4)  \
    X(BGM_NAME_GET_TRANSLATIONS, 0x3e655,   0x3ff35,   0x78d56)  \
    X(BGM_NAME_LOAD,             0x3e74a,   0x4002a,   0x78e43)  \
    X(TLB_CHALLENGE_MODE_CHECK,  0x3fa3c,   0x4131c,   0x79eeb)  \
    X(SET_RETURN_TO_MENU_STATE,  0x3fb9e,   0x4147e,   0x0)      \
    X(SET_STG_TRANSITION_STATE,  0x3fbcb,   0x414ab,   0x0)      \
    X(POST_DRAW_POWER_TEXT,      0x413c0,   0x42ca0,   0xa70c3)  \
    X(ON_TICK_CALL,              0x45d82,   0x3d8ef,   0x2a042)  \
    X(MENU_POST_SET_TITLE_STATE, 0x48035,   0x49795,   0x2c5f0)  \
    X(REPLAY_SELECT_PATH_FETCH,  0x48e1b,   0x4a579,   0x0)      \
    X(MENU_SET_PRAC_STATE,       0x4bbd5,   0x4d335,   0x305df)  \
    X(MENU_SET_PRAC_STATE_2,     0x4bc46,   0x4d3a6,   0x30646)  \
    X(MENU_CANCEL_CONFIRM_STATE, 0x4c2c0,   0x4da20,   0x30d92)  \
    X(MENU_SET_CONFIRMED_STATE,  0x4c474,   0x4dbd4,   0x30f13)  \
    X(MENU_LOAD_DIFF_CHECK,      0x4b062,   0x4c7c2,   0x2f7a1)  \
    X(GUI_INIT_MAIN,             0x4d0e5,   0x4e845,   0x31bc6)  \
    X(REPLAY_SEL_FETCH_MODE_STR, 0x553fd,   0x56b5d,   0x0)      \
    X(STEAM_INIT_FAILED,         0x678cb,   0x68fdb,   0x4c7cb)  \
    X(GET_CONTROLLERTYPE_STEAM,  0x67bc0,   0x692d0,   0x4cac0)  \
    X(BOMB_INPUT_CHECK,          0x689fa,   0x6a10a,   0x848a8)  \
    X(PLAYER_DECREMENT_BOMBS,    0x68a70,   0x6a180,   0x8490c)  \
    X(BOMB_CNT_DECREASE,         0x68a7b,   0x6a18b,   0x84917)  \
    X(LAST_LIFE_HIT_DROP_FS,     0x68b3b,   0x6a24b,   0x849d2)  \
    X(POWER_DECREASE,            0x68baf,   0x6a2bf,   0x84a46)  \
    X(POWER_MIN_CHALLENGE_MODE,  0x68bbe,   0x6a2ce,   0x84a55)  \
    X(PLAYER_SET_RESPAWN_STATE,  0x68dbe,   0x6a4ce,   0x84b7e)  \
    X(LIFE_CNT_FETCH,            0x68e66,   0x6a576,   0x84bd6)  \
    X(LIFE_CNT_DECREASE,         0x68e88,   0x6a59f,   0x84c02)  \
    X(BULLET_HIT_BIG_PARTICLE,   0x6aacf,   0x6c1df,   0x8685e)  \
    X(BULLET_HIT_SET_PLY_STATE,  0x6aaf1,   0x6c201,   0x86884)  \
    X(LASER_HIT_BIG_PARTICLE,    0x6ad18,   0x6c428,   0)        \
    X(LASER_HIT_SET_PLY_STATE,   0x6ad3e,   0x6c44e,   0)        \
    X(POST_LOAD_REPLAY_META,     0x6b0f2,   0x6c7f3,   0x0)      \
    X(POST_REPLAY_SAVE,          0x71954,   0x73024,   0x0)      \
    X(PRAC_RPY_SAVE_GET_MODE_ST, 0x735e8,   0x74cb8,   0x0)      \
    X(PRAC_RPY_SEL_GET_MODE_STR, 0x7376b,   0x74e3b,   0x0)      \
    X(PRAC_HIGH_SCORE_WRITE,     0x74440,   0x75b0f,   0x57096)  \
    X(BG_FASTFORWARD_FRAME_TEST, 0x7769a,   0x78e2a,   0x6f19c)  \
    X(GUI_INIT_LAUNCH,           0x7a6cf,   0x7c22f,   0x5ba0f)  \
    X(POST_DIMENSION_CHANGE,     0x7c848,   0x7e498,   0x5e695)  \
    X(VSYNC_FLAG_SET,            0x982a7,   0x9a017,   0xe3037)  \
    X(POST_RENDER_FINISH,        0x259b9a,  0x25baaa,  0x2ac07a) \
    X(STEAM_CONTEXTINIT_IAT,     0x2c0630,  0x2f5428,  0x340440) \

#define HK_ENUM(name, ...) name,
    enum HOOKS { HOOK_LIST(HK_ENUM) };
#undef HK_ENUM
#define HK_DATA(name, ...) { __VA_ARGS__ },
    static const uintptr_t hook_data[][__VER_CNT] = { HOOK_LIST(HK_DATA) };
#undef HK_DATA

    uintptr_t GetHookAddr(uintptr_t key) {
        return hook_data[key][gameVersion];
    }

    void SetupHook(HookCtx& hook) {
        hook.addr = GetHookAddr(hook.addr);
        hook.Setup();
    }

    void EnableAllHooksVersion(HookCtx* hooks, size_t num) {
        for (size_t i = 0; i < num; i++) {
            HookCtx& hook = hooks[i];
            SetupHook(hook);
            hook.Enable();
        }
    }

#define EnableAllHooksVersion(hooks) \
    EnableAllHooksVersion(TH06NC::hooks, elementsof(TH06NC::hooks))
#undef HOOK_LIST

//-------------------------------------------------------------------------
// Instruction Offsets (used by hooks) ------------------------------------

#define INST_LIST(X)                                              \
    /*                               V1_07A    V1_07B    V1_08*/  \
    X(PAUSE_MENU_POST_RETURN_TITLE,  0xa7cc,   0xaefc,   0x0)     \
    X(GAME_MGR_REG_BG_FF_CHECK_PASS, 0x3b4b7,  0x3cd37,  0x76fc9) \
    X(GAME_MGR_REG_BG_FF_CHECK_FAIL, 0x3b4bc,  0x3cd3c,  0x77080) \
    X(TLB_CHALLENGE_MODE_CHECK_PASS, 0x3fa4b,  0x4132b,  0x79efa) \
    X(REPLAY_FASTFORWARD_LOOP_CNT,   0x45de1,  0x3d95e,  0x2a104) \
    X(MENU_SET_SUBSHOT_SEL_STATE,    0x4be03,  0x4d563,  0x3002a) \
    X(STEAM_INIT_FAILED_RET,         0x678ec,  0x68ffb,  0x4c7eb) \
    X(BOMB_INPUT_CHECK_PASS,         0x68a11,  0x6a121,  0x848be) \
    X(BOMB_INPUT_CHECK_FAIL,         0x68ad2,  0x6a1e2,  0x84967) \

#define IS_VAR(name, ...) uintptr_t name;
    INST_LIST(IS_VAR)
#undef IS_VAR
#define IS_ENUM(name, ...) name##_ID,
        enum INSTS { INST_LIST(IS_ENUM) };
#undef IS_ENUM
#define IS_DATA(name, ...) { __VA_ARGS__ },
        static const uintptr_t inst_data[][__VER_CNT] = { INST_LIST(IS_DATA) };
#undef IS_DATA

    void InitInstructions(VERSION ver) {
    #define IS_INIT(name, ...) name = RVA(inst_data[name##_ID][ver]);
        INST_LIST(IS_INIT)
    #undef IS_INIT
    }
#undef INST_LIST

//-------------------------------------------------------------------------
// Other Offsets (used by hooks, no RVA) ----------------------------------

#define OFFS_LIST(X)                                    \
    /*                            V1_03A      V1_03B */ \
    X(MODE_STRINGS,               0x3086f8,   0x34e2f0) \

#define OF_VAR(name, ...) uintptr_t name;
    OFFS_LIST(OF_VAR)
#undef OF_VAR
#define OF_ENUM(name, ...) name##_ID,
        enum OFFS { OFFS_LIST(OF_ENUM) };
#undef OF_ENUM
#define OF_DATA(name, ...) { __VA_ARGS__ },
        static const uintptr_t offset_data[][__VER_CNT] = { OFFS_LIST(OF_DATA) };
#undef OF_DATA

    void InitOffsets(VERSION ver) {
    #define OF_INIT(name, ...) name = offset_data[name##_ID][ver];
        OFFS_LIST(OF_INIT)
    #undef OF_INIT
    }
#undef OFFS_LIST

//-------------------------------------------------------------------------
// Misc Values ------------------------------------------------------------

#define VALS_LIST(X)                                            \
    /*                            V1_07A     V1_07B     V1_08*/ \
    X(MENU_STATE_START_GAME,      0x18,      0x18,      0x19)   \
    X(MENU_STATE_POST_START,      0x19,      0x19,      0x1a)   \
    X(MENU_LOAD_DIFF_CHECK_ECX,   0xad,      0xad,      0xaf)   \

#define VL_VAR(name, ...) uint32_t name;
    VALS_LIST(VL_VAR)
#undef VL_VAR
#define VL_ENUM(name, ...) name##_ID,
        enum VALS { VALS_LIST(VL_ENUM) };
#undef VL_ENUM
#define VL_DATA(name, ...) { __VA_ARGS__ },
        static const uint32_t vals_data[][__VER_CNT] = { VALS_LIST(VL_DATA) };
#undef VL_DATA

    void InitMiscValues(VERSION ver) {
    #define VL_INIT(name, ...) name = vals_data[name##_ID][ver];
        VALS_LIST(VL_INIT)
    #undef VL_INIT
    }
#undef VALS_LIST


//-------------------------------------------------------------------------
// Global RVAs ------------------------------------------------------------

#define ADDR_LIST(X)                                               \
    /*                             V1_07A     V1_07B     V1_08*/   \
    X(RETURN_TO_STAGE_SELECT_STR,  0x307f20,  0x34db20,  0x0)      \
    X(SPELL_PRAC_SAVE_REPLAY_STR,  0x307fa0,  0x34dba0,  0x0)      \
    X(REPLAY_MULT_STR,             0x30c228,  0x351ef8,  0x3a21c0) \
    X(PATCHY_LAST_SPELLS_TABLE,    0x3de300,  0x428f50,  0x47d2e0) \
    X(ASCII_MANAGER_ADDR,          0x3de620,  0x429270,  0x47f5a0) \
    X(BULLET_ARRAY,                0x3ec2a8,  0x436ef8,  0x48f66c) \
    X(GAME_MANAGER_ADDR,           0x4f1e60,  0x53cab0,  0x48f2f0) \
    X(RPY_GAME_MANAGER_ADDR,       0,         0,         0x59ee60) \
    X(PLAYER_ADDR,                 0x4ff3a0,  0x549ff0,  0x594840) \
    X(LANG_CODE_ADDR,              0x4ff380,  0x549fd0,  0x48db60) \
    X(STAGE_BACKGROUND_ADDR,       0x509b60,  0x5547b0,  0x48f050) \
    X(BGM_ADDR,                    0x50966c,  0x5542bc,  0x48db8c) \
    X(VSYNC_FLAG,                  0x50a204,  0x5551a4,  0x6aede4) \
    X(IS_EITHER_FAR_TRIGGER_HELD,  0x54601c,  0x590fbc,  0x6c904c) \
    X(HWND_PTR,                    0x55e5a8,  0x5a9548,  0x7031c8) \
    X(D3D_DEVICE_PTR,              0x9b1cf8,  0x9fcc98,  0xb57468) \
    X(D3D_DEVICE_CONTEXT,          0x9b1d00,  0x9fcca0,  0xb57470) \
    X(ANM_MANAGER_PTR_ADDR,        0xa6e9b0,  0xabac30,  0xc15b48) \
    X(ECL_MANAGER_ADDR,            0xa6eb78,  0xabad98,  0xc15d00) \
    X(ECL_PLAYER_SHOT,             0xa6ebbc,  0xabadc0,  0xc15d28) \
    X(ZUN_GUI_ADDR,                0xa6ebd0,  0xabadf0,  0xc15ca0) \
    X(LOCLIZATION_RELATED_PTR,     0xa6ec28,  0xabae48,  0xc15b10) \
    X(EIGTH_FRAME_INPUT_HELD_ADDR, 0xa6ec48,  0xabae68,  0xc15b28) \
    X(INPUT_ADDR,                  0xa6ec60,  0xabae80,  0xc15b40) \
    X(INPUT_PREV_ADDR,             0xa6ec64,  0xabae84,  0xc15b44) \
    X(VANILLA_ELBGM_FLAG,          0xaa1e8c,  0xaee0ac,  0x0)      \
    X(ENEMY_MANAGER_ADDR,          0xaa1e90,  0xaee0b0,  0xc475a0) \
    X(SPELLCARD_IS_ACTIVE,         0xbadf60,  0xbfa180,  0xd53670) \
    X(SPELLCARD_ID,                0xbadf68,  0xbfa188,  0xd53678) \
    X(SPELLCARD_CAPTURE_FLAG,      0xbadf6c,  0xbfa18c,  0xd5367c) \
    X(BASE_SPELL_CARD_BONUS,       0xbadf70,  0xbfa190,  0xd53680) \
    X(BOSS_PTR_ADDR,               0xbadf78,  0xbfa198,  0xd53688) \
    X(MAIN_MENU_ADDR,              0xc07240,  0xc53460,  0xc2a270) \
    X(SUPERVISOR_ADDR,             0xc21970,  0xc6db90,  0x48dfc0) \
    X(WINDOW_WIDTH,                0xc21e44,  0xc6e064,  0x48e248) \
    X(WINDOW_HEIGHT,               0xc21e48,  0xc6e068,  0x48e24c) \
    X(IS_SHIFT_HELD,               0xc21f9a,  0xc6e1ba,  0xf7816a) \
    X(FPS_LIMITER_CONSTANT,        0xc22100,  0xc6e320,  0xf78310) \
    X(STEAM_CALLBACK_ADDR,         0xc22140,  0xc6e360,  0xf785e0) \
    X(SAVE_REPLAY_MENU_PTR_ADDR,   0xc22158,  0xc6e378,  0x0)      \

#define AD_VAR(name, ...) uintptr_t name;
    ADDR_LIST(AD_VAR)
#undef AD_VAR
#define AD_ENUM(name, ...) name##_ID,
        enum ADDRS { ADDR_LIST(AD_ENUM) };
#undef AD_ENUM
#define AD_DATA(name, ...) { __VA_ARGS__ },
    static const uintptr_t addr_data[][__VER_CNT] = { ADDR_LIST(AD_DATA) };
#undef AD_DATA

    void InitGlobals(VERSION ver) {
    #define AD_INIT(name, ...) name = RVA(addr_data[name##_ID][ver]);
        ADDR_LIST(AD_INIT)
    #undef AD_INIT
    }
#undef ADDR_LIST


//-------------------------------------------------------------------------
// Game Functions ---------------------------------------------------------

#define FUNC_LIST(X)                                                        \
    /*                                      V1_07A     V1_07B     V1_08*/   \
    X(void,      LOAD_ANM_FILE,             0x20b0,    0x2440,    0x70a40)  \
    X(void,      ANM_VM_SET_SPRITE,         0x2980,    0x2d60,    0x212c0)  \
    X(void,      DRAW_ASCII_TEXT,           0x9aa0,    0xa1d0,    0x5780)   \
    X(void,      FETCH_PAUSE_MENU_OPT_STRS, 0x9e80,    0xa5b0,    0x0)      \
    X(void,      BGM_PLAY,                  0x7bc80,   0x7d8d0,   0x5dad0)  \
    X(void,      BGM_STOP,                  0x7f9c0,   0x81740,   0xc4f90)  \
    X(void,      BGM_RESUME,                0xc8110,   0xc9df0,   0x114e80) \
    X(void,      BGM_PAUSE,                 0xcce50,   0xceb30,   0x119bc0) \
    X(bool,      RUN_ALL_ON_TICK,           0x3be80,   0x3d700,   0x026730) \
    X(uintptr_t, OPERATOR_NEW,              0x2bcf40,  0x2c01c0,  0x30a800) \

    template <typename R = void>
    struct Function {
        uintptr_t addr;

        template <typename... Args>
        R operator()(Args... args) const {
            auto* func = (R(*)(Args...))addr;
            return func(args...);
        }
    };

#define FN_VAR(ret, name, ...) Function<ret> name;
    FUNC_LIST(FN_VAR)
#undef FN_VAR
#define FN_ENUM(ret, name, ...) name##_ID,
        enum FUNCS { FUNC_LIST(FN_ENUM) };
#undef FN_ENUM
#define FN_DATA(ret, name, ...) { __VA_ARGS__ },
    static const uintptr_t func_data[][__VER_CNT] = { FUNC_LIST(FN_DATA) };
#undef FN_DATA

    void InitFuncs(VERSION ver) {
    #define FN_INIT(ret, name, ...) name.addr = RVA(func_data[name##_ID][ver]);
        FUNC_LIST(FN_INIT)
    #undef FN_INIT
    }
#undef FUNC_LIST


//-------------------------------------------------------------------------
// Initialization ---------------------------------------------------------

    void SetupGameVersion(VERSION ver) {
        gameVersion = ver;
        InitInstructions(ver);
        InitOffsets(ver);
        InitMiscValues(ver);
        InitGlobals(ver);
        InitFuncs(ver);
    }


//-------------------------------------------------------------------------
// Utils ------------------------------------------------------------------

    const char* PRAC_STR = "Practice ";

    struct ECL_OP {
        int16_t code;
        int16_t size;
    };

    constexpr ECL_OP NOP = { 0, 0xc };
    constexpr ECL_OP CALL = { 35, 0x18 };
    constexpr ECL_OP BULLET_SOUND = { 84, 0x10 };
    constexpr ECL_OP TIMER_THRESHOLD = { 115, 0x10 };
    constexpr ECL_OP TIMER_CALLBACK = { 116, 0x10 };

    enum ANM_IDS {
        BACKGROUND = 11,
        STAGE_ILLUST_MAIN = 62,
        STAGE_ILLUST_TLB = 63,
    };

    enum RANK_VALS {
        EASY_RANK = 20,
        NHL_RANK = 32,
        EX_RANK = 18,
    };

    enum DIFFICULTY {
        EASY, NORMAL,
        HARD, LUNATIC,
        EXTRA
    };

    enum WARP_TYPE {
        NONE, CHAPTER,
        MIDBOSS, ENDBOSS, TLB,
        NONSPELL, SPELL,
        FRAME
    };

    // Copied from thprac_th06.h
    // TODO: Find an elegant way to reduce the code repetition.
    enum SoundIdx : int32_t {
        NO_SOUND = -1,
        SOUND_SHOOT = 0,
        SOUND_PICHUN = 4,
        SOUND_BOMB_REIMARI = 6,
        SOUND_SHOOT_BOSS = 9,
        SOUND_SELECT = 10,
        SOUND_BACK = 11,
        SOUND_MOVE_MENU = 12,
        SOUND_BOMB_REIMU_A = 13,
        SOUND_BOMB = 14,
        SOUND_BOSS_LASER = 16,
        SOUND_BOSS_LASER_2 = 17,
        SOUND_BOMB_MARISA_B = 19,
        SOUND_TOTAL_BOSS_DEATH = 20,
        SOUND_1UP = 28,
        SOUND_GRAZE = 30,
        SOUND_POWERUP = 31,
    };

    enum INPUTS {
        FOCUS = 0x4,
        CTRL = 0x8,
        RPY_SHOOT = 0x8000,
    };

    constexpr WARP_TYPE fixType(int warpType) {
        return (WARP_TYPE)(warpType >= TLB ? warpType + 1 : warpType);
    }

    // used for ECL patching, midboss timelock & frame warping
    constexpr int32_t d = 45;
    constexpr int32_t stageWarps[7][9] = {
        { 0, 594 - d, 1174 - d, 1554 - d, 2282 - d, 4372 - d }, // st1
        { 0, 894 - d, 3498 - d, 4533 - d }, // st2
        { 0, 910 - d, 1530 - d, 2622 - d, 3476 + 1, 3898 - d, 5054 - d }, // st3
        { 0, 1430 - d, 2304 - d, 3378 - d, 4858 - d, 5698 - d, 7380 - d, 8300 - d, 9730 - d }, // st4
        { 0, 1342 - d, 2252 - d, 3774 - d, 6734 - d }, // st5
        { 0, 1459 - d }, // st6
        { 0, 1260 - d, 2560 - d, 3640 - d, 4763 - d, 5893 - d, 7693 - d }, // ex
    };

    constexpr uint32_t frameMax[] =    { 5096, 5897, 6317, 10514, 7607, 3103, 8502 };
    constexpr uint32_t midbossTime[] = { 1882, 2498, 3474, 4058,  3272, 2493, 4640 };
    constexpr uint32_t bossDlgTime[] = { 5092, 5893, 6254, 10510, 7604, 3096, 8493 };
    constexpr uint32_t st4BooksTime = 3378;

    unsigned int mChapterSetup[7][2]{
        { 4, 2 },
        { 2, 2 },
        { 4, 3 },
        { 4, 5 },
        { 3, 2 },
        { 2, 0 },
        { 4, 3 }
    };


//-------------------------------------------------------------------------
// Structs ----------------------------------------------------------------

    struct std_string {
        union _String_val {
            char _Buf[0x10];
            char* _Ptr;
        } _Bx;
        size_t _Mylen;
        size_t _Myres;
    };


//-------------------------------------------------------------------------
// Game Structs -----------------------------------------------------------

    constexpr uint8_t DIFFS = 0x5;
    constexpr uint8_t SHOTS = 0x4;
    struct SavefileSpellData {
        char __unknown_0[0x12];                     // 0x0
        uint8_t subNameChecksum;                    // 0x12
        char __unknown_13[0x5];                     // 0x13
        char subName[0x24];                         // 0x18
        uint16_t attemptCount;                      // 0x3c
        uint16_t captureCount;                      // 0x3e
        uint64_t spellPracHighScores[DIFFS][SHOTS]; // 0x40
        uint32_t spellPracAttempts[DIFFS][SHOTS];   // 0xe0
        uint32_t spellPracCaptures[DIFFS][SHOTS];   // 0x130
        // exact size known (0x180)
    };

    struct GameManager {
        int32_t deaths;             // 0x0
        int32_t bombsUsed;          // 0x4
        int32_t spellCaps;          // 0x8
        int32_t spellCapsForTLB;    // 0xc
        float __holds_236;          // 0x10
        float __holds_16;           // 0x14
        float playfieldWidth;       // 0x18
        float playfieldHeight;      // 0x1c
        uint8_t character;          // 0x20
        uint8_t subShot;            // 0x21
        uint32_t stage;             // 0x24

        uint8_t GetShotID() const {
            return character * 2 + subShot;
        }
    };

    struct GameManager_v107 : GameManager {
        uint16_t curPower;                 // 0x28
        char __unknown_2a[0x902];          // 0x2a
        int8_t inReplay;                   // 0x92c
        int64_t visualScore;               // 0x930
        int64_t actualScore;               // 0x938
        int64_t __unkScore;                // 0x940
        int64_t highScore;                 // 0x948
        uint8_t pauseState;                // 0x950
        char __unknown_951[0x3];           // 0x951
        int8_t inPracticeMode;             // 0x954
        int8_t inSpellPrac;                // 0x955
        int8_t spellPracEndFlag;           // 0x956
        char __unknown_957[0x1];           // 0x957
        uint8_t spellPracSpellNum;         // 0x958
        uint16_t stagePointItems;          // 0x95a
        uint16_t totalPointItems;          // 0x95c
        uint32_t difficulty;               // 0x960
        uint8_t mode;                      // 0x964
        SavefileSpellData spellData[0x86]; // 0x968
        char __unknown_d268[0x4];          // 0xd268
        int32_t stageGraze;                // 0xd26c
        int32_t totalGraze;                // 0xd270
        char __unknown_d274[0x1c];         // 0xd274
        int8_t livesRemaining;             // 0xd290
        int8_t bombsRemaining;             // 0xd291
        int8_t scoreExtends;               // 0xd292
        char __unknown_d294[0x184];        // 0xd294
        int32_t stageTime;                 // 0xd418
        int32_t rank;                      // 0xd41c
    };

    struct GameManager_v108 : GameManager {
        uint16_t curPower;                 // 0x28
        int8_t inReplay;                   // 0x2a
        int64_t visualScore;               // 0x30
        int64_t actualScore;               // 0x38
        int64_t __unkScore;                // 0x40
        int64_t highScore;                 // 0x48
        uint8_t pauseState;                // 0x50
        char __unknown_51[0x3];            // 0x51
        int8_t inPracticeMode;             // 0x54
        int8_t inSpellPrac;                // 0x55
        int8_t spellPracEndFlag;           // 0x56
        char __unknown_57[0x1];            // 0x57
        uint8_t spellPracSpellNum;         // 0x58
        uint16_t stagePointItems;          // 0x5a
        uint16_t totalPointItems;          // 0x5c
        uint32_t difficulty;               // 0x60
        uint8_t mode;                      // 0x64
        char __unknown_68[0x4];            // 0x68
        int32_t stageGraze;                // 0x6c
        int32_t totalGraze;                // 0x70
        char __unknown_74[0x18];           // 0x74
        int8_t livesRemaining;             // 0x8c
        int8_t bombsRemaining;             // 0x8d
        int8_t scoreExtends;               // 0x8e
        char __unknown_90[0x114];          // 0x90
        int32_t stageTime;                 // 0x1a4
        int32_t rank;                      // 0x1a8
    };

    GameManager* GAME_MANAGER;
    GameManager_v108* RPY_GAME_MANAGER;

#define GAME_MANAGER(member)                                            \
    ([&]() -> decltype(auto) {                                          \
        switch (gameVersion) {                                          \
            case VER_1_07A:                                             \
            case VER_1_07B:                                             \
                return (((GameManager_v107*)GAME_MANAGER)->member);     \
                                                                        \
            case VER_1_08:                                              \
                if (RPY_GAME_MANAGER->inReplay)                         \
                    return (RPY_GAME_MANAGER->member);                  \
                else                                                    \
                    return (((GameManager_v108*)GAME_MANAGER)->member); \
        }                                                               \
        std::abort();                                                   \
    }())

#define STAGE_NUM()                                                            \
    ([&]() -> uint32_t& {                                                      \
        if (gameVersion == VER_1_08 && SUPERVISOR(curState) == MAIN_MENU_EXIT) \
            return *(uint32_t*)RVA(0xc159e0);                                  \
        return GAME_MANAGER(stage);                                            \
    }())

#define DIFFICULTY()                                                           \
    ([&]() -> uint32_t& {                                                      \
        if (gameVersion == VER_1_08 && SUPERVISOR(curState) == MAIN_MENU_EXIT) \
            return *(uint32_t*)RVA(0xc159d4);                                  \
        return GAME_MANAGER(difficulty);                                       \
    }())

#define SPELL_DATA(id)                                           \
    ([&]() -> SavefileSpellData& {                               \
        if (gameVersion == VER_1_08)                             \
            return ((SavefileSpellData*)RVA(0xc16890))[id];      \
        return ((GameManager_v107*)GAME_MANAGER)->spellData[id]; \
    }())

    static_assert(sizeof(SavefileSpellData) == 0x180);
    static_assert(offsetof(GameManager, spellCaps) == 0x8);
    static_assert(offsetof(GameManager, spellCapsForTLB) == 0xc);
    static_assert(offsetof(GameManager, character) == 0x20);
    static_assert(offsetof(GameManager, subShot) == 0x21);
    static_assert(offsetof(GameManager, stage) == 0x24);

    static_assert(offsetof(GameManager_v107, curPower) == 0x28);
    static_assert(offsetof(GameManager_v107, inReplay) == 0x92c);
    static_assert(offsetof(GameManager_v107, visualScore) == 0x930);
    static_assert(offsetof(GameManager_v107, actualScore) == 0x938);
    static_assert(offsetof(GameManager_v107, highScore) == 0x948);
    static_assert(offsetof(GameManager_v107, pauseState) == 0x950);
    static_assert(offsetof(GameManager_v107, inPracticeMode) == 0x954);
    static_assert(offsetof(GameManager_v107, inSpellPrac) == 0x955);
    static_assert(offsetof(GameManager_v107, spellPracEndFlag) == 0x956);
    static_assert(offsetof(GameManager_v107, spellPracSpellNum) == 0x958);
    static_assert(offsetof(GameManager_v107, stagePointItems) == 0x95a);
    static_assert(offsetof(GameManager_v107, totalPointItems) == 0x95c);
    static_assert(offsetof(GameManager_v107, difficulty) == 0x960);
    static_assert(offsetof(GameManager_v107, mode) == 0x964);
    static_assert(offsetof(GameManager_v107, spellData) == 0x968);
    static_assert(offsetof(GameManager_v107, stageGraze) == 0xd26c);
    static_assert(offsetof(GameManager_v107, totalGraze) == 0xd270);
    static_assert(offsetof(GameManager_v107, livesRemaining) == 0xd290);
    static_assert(offsetof(GameManager_v107, bombsRemaining) == 0xd291);
    static_assert(offsetof(GameManager_v107, scoreExtends) == 0xd292);
    static_assert(offsetof(GameManager_v107, stageTime) == 0xd418);
    static_assert(offsetof(GameManager_v107, rank) == 0xd41c);

    static_assert(offsetof(GameManager_v108, curPower) == 0x28);
    static_assert(offsetof(GameManager_v108, inReplay) == 0x2a);
    static_assert(offsetof(GameManager_v108, visualScore) == 0x30);
    static_assert(offsetof(GameManager_v108, actualScore) == 0x38);
    static_assert(offsetof(GameManager_v108, highScore) == 0x48);
    static_assert(offsetof(GameManager_v108, pauseState) == 0x50);
    static_assert(offsetof(GameManager_v108, inPracticeMode) == 0x54);
    static_assert(offsetof(GameManager_v108, inSpellPrac) == 0x55);
    static_assert(offsetof(GameManager_v108, spellPracEndFlag) == 0x56);
    static_assert(offsetof(GameManager_v108, spellPracSpellNum) == 0x58);
    static_assert(offsetof(GameManager_v108, stagePointItems) == 0x5a);
    static_assert(offsetof(GameManager_v108, totalPointItems) == 0x5c);
    static_assert(offsetof(GameManager_v108, difficulty) == 0x60);
    static_assert(offsetof(GameManager_v108, mode) == 0x64);
    static_assert(offsetof(GameManager_v108, stageGraze) == 0x6c);
    static_assert(offsetof(GameManager_v108, totalGraze) == 0x70);
    static_assert(offsetof(GameManager_v108, livesRemaining) == 0x8c);
    static_assert(offsetof(GameManager_v108, bombsRemaining) == 0x8d);
    static_assert(offsetof(GameManager_v108, scoreExtends) == 0x8e);
    static_assert(offsetof(GameManager_v108, stageTime) == 0x1a4);
    static_assert(offsetof(GameManager_v108, rank) == 0x1a8);

    struct Timer {
        int32_t prev;    // 0x0
        int32_t current; // 0x4
        // size unknown
    };

    struct Float2 {
        float x; // 0x0
        float y; // 0x4
    };

    struct ARGB {
        uint8_t b;
        uint8_t g;
        uint8_t r;
        uint8_t a;
    };

    struct EnemyManager {
        char __unknown1[0x2b0];    // 0x0
        SoundIdx bulletSFX;        // 0x2b0
        char __unknown2[0x10be04]; // 0x2b4
        Timer timelineTime;        // 0x10c0b8
        // size unknown
    };

    struct Enemy {
        Timer bossTimer;        // 0x0
        char __unknown1[0x38];  // 0x8
        Timer eclTimer;         // 0x40
        char __unknown2[0x1ec]; // 0x48
        int32_t curHealth;      // 0x234
        int32_t maxHealth;      // 0x238
        // size unknown
    };

    struct StageBackground {
        char __unknown0[0x68];  // 0x0
        uint8_t is_frozen;      // 0x68
        char __unknown69[0x47]; // 0x69
        Timer timelineTime;     // 0xb0
        // size unknown
    };

    struct AnmVM {
        char __unknown0[0xec];  // 0x0
        ARGB colorFilter;       // 0xec
        char __unknownf0[0x30]; // 0xf0
        // size known (0x120)
    };

    struct ZUNGuiImpl {
        char __unknown_0[0x480];    // 0x0
        AnmVM stageIllustration;    // 0x480
        char __unknown_5a0[0x138];  // 0x5a0
        uint32_t storedYellowBonus; // 0x6d8
        char __unknown_6dc[0x34];   // 0x6dc
        uint32_t storedSCB;         // 0x710
        char __unknown_714[0x310];  // 0x714
        uint8_t mapleStatus;        // 0xa24 (likely part of nested ANM struct, interrupt value)
        char __unknown_a25[0x1ebb]; // 0xa25
        AnmVM difficultyVM;         // 0x28e0
        // size unknown
    };

    struct ZUNGui {
        char __unknown_0[0x38]; // 0x0
        ZUNGuiImpl* impl;       // 0x38
        char __unknown_40[0x4]; // 0x40
        uint8_t isBossPresent;  // 0x44
        char __unknown_45[0x4]; // 0x48
        uint32_t bossTimerSec;  // 0x4c
        // size unknown
    };

    struct AsciiManager {
        char __unknown_0[0x52cc];    // 0x0
        ARGB curColor;               // 0x52cc
        uintptr_t pauseMenu;         // 0x52d0
        char __unknown_28cc[0x28cc]; // 0x52d8
        uint32_t spellPracEndState;  // 0x7ba4
        uint8_t spellPracEndWin;     // 0x7ba8
    };

    struct SaveReplayMenu {
        char __unknown1[0x34]; // 0x0
        uint32_t curState;     // 0x34
    };

    struct Bullet {
        char __unknown1[0x44];  // 0x0
        uint16_t state;         // 0x44
        char __unknown2[0x5da]; // 0x46
        // exact size known (0x620)
    };

    static_assert(offsetof(EnemyManager, bulletSFX) == 0x2b0);
    static_assert(offsetof(EnemyManager, timelineTime) == 0x10c0b8);
    static_assert(offsetof(Enemy, bossTimer) == 0x0);
    static_assert(offsetof(Enemy, eclTimer) == 0x40);
    static_assert(offsetof(Enemy, curHealth) == 0x234);
    static_assert(offsetof(Enemy, maxHealth) == 0x238);
    static_assert(offsetof(StageBackground, is_frozen) == 0x68);
    static_assert(offsetof(StageBackground, timelineTime) == 0xb0);
    static_assert(offsetof(AnmVM, colorFilter) == 0xec);
    static_assert(sizeof(AnmVM) == 0x120);
    static_assert(offsetof(ZUNGuiImpl, stageIllustration) == 0x480);
    static_assert(offsetof(ZUNGuiImpl, storedYellowBonus) == 0x6d8);
    static_assert(offsetof(ZUNGuiImpl, storedSCB) == 0x710);
    static_assert(offsetof(ZUNGuiImpl, mapleStatus) == 0xa24);
    static_assert(offsetof(ZUNGuiImpl, difficultyVM) == 0x28e0);
    static_assert(offsetof(ZUNGui, impl) == 0x38);
    static_assert(offsetof(ZUNGui, isBossPresent) == 0x44);
    static_assert(offsetof(ZUNGui, bossTimerSec) == 0x4c);
    static_assert(offsetof(AsciiManager, curColor) == 0x52cc);
    static_assert(offsetof(AsciiManager, pauseMenu) == 0x52d0);
    static_assert(offsetof(AsciiManager, spellPracEndState) == 0x7ba4);
    static_assert(offsetof(AsciiManager, spellPracEndWin) == 0x7ba8);
    static_assert(offsetof(SaveReplayMenu, curState) == 0x34);
    static_assert(offsetof(Bullet, state) == 0x44);
    static_assert(sizeof(Bullet) == 0x620);

    enum SupervisorState : uint32_t {
        RESTART_START = 0x0,
        MAIN_MENU_EXIT = 0x1,
        IN_RUN = 0x2,
        STAGE_TRANSITION = 0x3,
        RUN_END_NO_ENDING = 0x7,
        REPLAY_MENU_EXIT = 0x8,
        RUN_END_ENDING = 0xa,
        RESTART_END = 0xc,
    };

    struct Supervisor {
        char __unknown0[0x1e0];   // 0x0
    };

    struct Supervisor_v107 : Supervisor {
        char __unknown0[0x24c];   // 0x1e0
        SupervisorState curState; // 0x42c
        char __unknown430[0x1b];  // 0x430
        uint8_t curMode;          // 0x44b
        char __unknown44c[0x48];  // 0x44c
        uint8_t vSyncSetting;     // 0x494
    };

    struct Supervisor_v108 : Supervisor {
        SupervisorState curState; // 0x1e0
        char __unknown1e4[0x1b];  // 0x1e4
        uint8_t curMode;          // 0x1ff
        char __unknown200[0x48];  // 0x200
        uint8_t vSyncSetting;     // 0x248
    };

    Supervisor* SUPERVISOR;

#define SUPERVISOR(member)                                       \
    ([&]() -> decltype(auto) {                                   \
        switch (gameVersion) {                                   \
            case VER_1_07A:                                      \
            case VER_1_07B:                                      \
                return (((Supervisor_v107*)SUPERVISOR)->member); \
            case VER_1_08:                                       \
                return (((Supervisor_v108*)SUPERVISOR)->member); \
        }                                                        \
        std::abort();                                            \
    }())

    static_assert(offsetof(Supervisor_v107, curState) == 0x42c);
    static_assert(offsetof(Supervisor_v107, curMode) == 0x44b);
    static_assert(offsetof(Supervisor_v107, vSyncSetting) == 0x494);
    static_assert(offsetof(Supervisor_v108, curState) == 0x1e0);
    static_assert(offsetof(Supervisor_v108, curMode) == 0x1ff);
    static_assert(offsetof(Supervisor_v108, vSyncSetting) == 0x248);

    struct MainMenu {
        char __unknown0[0x168b0];  // 0x0
    };

    struct MainMenu_v107 : MainMenu {
        uint32_t curState;          // 0x168b0
        char __unknown168b4[0x1d];  // 0x168b4
        uint8_t inPractice;         // 0x168d1
        // size unknown
    };

    struct MainMenu_v108 : MainMenu {
        char __unknown168b0[0xc14]; // 0x168b0
        uint32_t curState;          // 0x174c4
        char __unknown174c8[0x29];  // 0x174c8
        uint8_t inPractice;         // 0x174f1
        // size unknown
    };

    MainMenu* MAIN_MENU;

#define MAIN_MENU(member)                                     \
    ([&]() -> decltype(auto) {                                \
        switch (gameVersion) {                                \
            case VER_1_07A:                                   \
            case VER_1_07B:                                   \
                return (((MainMenu_v107*)MAIN_MENU)->member); \
            case VER_1_08:                                    \
                return (((MainMenu_v108*)MAIN_MENU)->member); \
        }                                                     \
        std::abort();                                         \
    }())

    static_assert(offsetof(MainMenu_v107, curState)   == 0x168b0);
    static_assert(offsetof(MainMenu_v107, inPractice) == 0x168d1);
    static_assert(offsetof(MainMenu_v108, curState)   == 0x174c4);
    static_assert(offsetof(MainMenu_v108, inPractice) == 0x174f1);

    struct Player {
        char __unknown1[0x7858]; // 0x0
        int32_t state_timer; // 0x7858
        char __unknown2[0x3c]; // 0x785c
        int8_t player_state; // 0x7898
        // size unknown
    };

    static_assert(offsetof(Player, state_timer) == 0x7858);
    static_assert(offsetof(Player, player_state) == 0x7898);


//-------------------------------------------------------------------------
// THPracParam ------------------------------------------------------------
    //extern HookCtx th06nc_end_rpy_on_last_frame;

    struct THPracParam {
        int32_t mode;
        int32_t gameMode;

        int32_t stage;
        int32_t section;
        int32_t phase;
        int32_t frame;

        int16_t power;
        int64_t score;
        int32_t graze;
        uint16_t point;
        int8_t life;
        int8_t bomb;

        int32_t rank;
        int32_t fakeType;
        int32_t lastFrame;
        bool guaranteeTLB;
        bool dlg;

        bool bossMoveFree;
        bool bossSpawnAdjust;
        int32_t bossSpawnX;
        int32_t bossSpawnY;

        void Reset() {
            mode = 0;
            stage = 0;
            section = 0;
            phase = 0;
            frame = 0;
            score = 0;
            life = 0;
            bomb = 0;
            power = 0;
            graze = 0;
            point = 0;
            rank = 0;
            fakeType = 0;
            lastFrame = 0;
            //th06nc_end_rpy_on_last_frame.Disable();
            guaranteeTLB = false;
            dlg = false;
            bossMoveFree = false;
            bossSpawnAdjust = false;
            bossSpawnX = 0;
            bossSpawnY = 0;
        }

        bool ReadJson(std::string& json) {
            ParseJson();

            ForceJsonValue(game, "th06nc");
            GetJsonValue(mode);
            GetJsonValue(stage);
            GetJsonValue(section);
            GetJsonValue(phase);
            GetJsonValue(frame);
            GetJsonValue(power);
            GetJsonValue(score);
            GetJsonValue(graze);
            GetJsonValue(point);
            GetJsonValue(life);
            GetJsonValue(bomb);
            GetJsonValue(rank);
            GetJsonValue(fakeType);
            GetJsonValue(lastFrame);
            GetJsonValue(guaranteeTLB);
            GetJsonValue(dlg);
            GetJsonValue(bossMoveFree);
            GetJsonValue(bossSpawnAdjust);
            GetJsonValue(bossSpawnX);
            GetJsonValue(bossSpawnY);

            return true;
        }

        std::string GetJson() {
            CreateJson();

            AddJsonVersion();
            AddJsonValueEx(game, "th06nc");
            AddJsonValue(mode);
            if (lastFrame) AddJsonValue(lastFrame);

            if (mode) {
                AddJsonValue(stage);
                if (section) AddJsonValue(section);
                if (phase) AddJsonValue(phase);
                if (frame) AddJsonValue(frame);

                AddJsonValue(power);
                AddJsonValue(score);
                AddJsonValue(graze);
                AddJsonValue(point);
                AddJsonValue(life);
                AddJsonValue(bomb);
                AddJsonValue(rank);
                AddJsonValue(fakeType);

                if (bossMoveFree) AddJsonValue(bossMoveFree);
                if (bossSpawnAdjust) {
                    AddJsonValue(bossSpawnAdjust);
                    AddJsonValue(bossSpawnX);
                    AddJsonValue(bossSpawnY);
                }
                if (guaranteeTLB) AddJsonValue(guaranteeTLB);
                if (dlg) AddJsonValue(dlg);
            }
            ReturnJson();
        }
    };
}


//-------------------------------------------------------------------------
// Boss Control Data ------------------------------------------------------

struct BossSpawnPos {
    int32_t x; int32_t y;
};

struct BossMoveBounds {
    int32_t left; int32_t top;
    int32_t right; int32_t bottom;
};

struct BossSectionData {
    TH06::th_sections_t sectionID;
    BossSpawnPos spawnPos;
    BossMoveBounds moveBounds;
};

const BossSpawnPos defaultPos1 = { 192, 96 };
const BossSpawnPos defaultPos2 = { 192, 144 };
const BossSpawnPos defaultPos3 = { 192, 128 };
const BossSpawnPos defaultSpellPos1 = { 192, 80 };
const BossSpawnPos defaultSpellPos2 = { 192, 112 };
const BossSpawnPos defaultSpellPos3 = { 192, 120 };

const BossMoveBounds unsetBounds = { 0, 0, 384, 448 };
const BossMoveBounds defaultBounds1 = { 32, 48, 352, 144 };
const BossMoveBounds defaultBounds2 = { 32, 48, 352, 120 };
const BossMoveBounds defaultMidBounds = { 32, 48, 352, 176 };

const BossSpawnPos st3MainSpellPos = { 192, 64 };
const BossMoveBounds st2BossBounds = { 32, 48, 352, 134 };
const BossMoveBounds st5BossBounds = { 32, 48, 352, 132 };
const BossMoveBounds st6MidbossBounds = { 32, 48, 352, 128 };

const BossSectionData bossSections[] = {
    { TH06::TH06_ST1_MID1,     { 320, 128 },      unsetBounds          },
    { TH06::TH06_ST1_MID2,     defaultPos1,       defaultBounds1       },
    { TH06::TH06_ST1_BOSS1,    defaultPos1,       defaultBounds1       },
    { TH06::TH06_ST1_BOSS2,    defaultPos1,       defaultBounds1       },
    { TH06::TH06_ST1_BOSS3,    defaultPos1,       defaultBounds1       },
    { TH06::TH06_ST1_BOSS4,    defaultPos1,       defaultBounds1       },

    { TH06::TH06_ST2_MID1,     defaultPos1,       unsetBounds          },
    { TH06::TH06_ST2_BOSS1,    defaultPos1,       st2BossBounds        },
    { TH06::TH06_ST2_BOSS2,    defaultPos1,       st2BossBounds        },
    { TH06::TH06_ST2_BOSS3,    defaultPos1,       st2BossBounds        },
    { TH06::TH06_ST2_BOSS4,    defaultPos1,       st2BossBounds        },
    { TH06::TH06_ST2_BOSS5,    defaultPos1,       st2BossBounds        },

    { TH06::TH06_ST3_MID1,     defaultPos2,       defaultBounds1       },
    { TH06::TH06_ST3_MID2,     defaultPos2,       defaultBounds1       },
    { TH06::TH06_ST3_BOSS1,    defaultPos2,       defaultBounds1       },
    { TH06::TH06_ST3_BOSS2,    st3MainSpellPos,   defaultBounds1       },
    { TH06::TH06_ST3_BOSS3,    defaultPos2,       defaultBounds1       },
    { TH06::TH06_ST3_BOSS4,    st3MainSpellPos,   defaultBounds1       },
    { TH06::TH06_ST3_BOSS5,    defaultPos2,       defaultBounds1       },
    { TH06::TH06_ST3_BOSS6,    st3MainSpellPos,   defaultBounds1       },
    { TH06::TH06_ST3_BOSS7,    defaultPos3,       defaultBounds1       },

    { TH06::TH06_ST4_MID1,     defaultPos3,       defaultMidBounds     },
    { TH06::TH06_ST4_BOSS1,    defaultPos3,       defaultBounds1       },
    { TH06::TH06_ST4_BOSS2,    defaultSpellPos1,  defaultBounds1       },
    { TH06::TH06_ST4_BOSS3,    defaultPos3,       defaultBounds1       },
    { TH06::TH06_ST4_BOSS4,    defaultSpellPos1,  defaultBounds1       },
    { TH06::TH06_ST4_BOSS5,    defaultSpellPos1,  defaultBounds1       },
    { TH06::TH06_ST4_BOSS6,    defaultSpellPos1,  defaultBounds1       },
    { TH06::TH06_ST4_BOSS7,    defaultSpellPos1,  defaultBounds1       },

    { TH06::TH06_ST5_MID1,     defaultPos3,       defaultMidBounds     },
    { TH06::TH06_ST5_MID2,     defaultPos2,       defaultMidBounds     },
    { TH06::TH06_ST5_BOSS1,    defaultPos3,       st5BossBounds        },
    { TH06::TH06_ST5_BOSS2,    defaultSpellPos2,  st5BossBounds        },
    { TH06::TH06_ST5_BOSS3,    defaultPos3,       st5BossBounds        },
    { TH06::TH06_ST5_BOSS4,    defaultSpellPos2,  st5BossBounds        },
    { TH06::TH06_ST5_BOSS5,    defaultPos3,       st5BossBounds        },
    { TH06::TH06_ST5_BOSS6,    { 192, 132 },      st5BossBounds        },

    { TH06::TH06_ST6_MID1,     defaultPos3,       st6MidbossBounds     },
    { TH06::TH06_ST6_MID2,     defaultPos3,       st6MidbossBounds     },
    { TH06::TH06_ST6_BOSS1,    defaultPos1,       defaultBounds2       },
    { TH06::TH06_ST6_BOSS2,    defaultSpellPos2,  defaultBounds2       },
    { TH06::TH06_ST6_BOSS3,    defaultPos1,       defaultBounds2       },
    { TH06::TH06_ST6_BOSS4,    defaultSpellPos3,  defaultBounds2       },
    { TH06::TH06_ST6_BOSS5,    defaultPos1,       defaultBounds2       },
    { TH06::TH06_ST6_BOSS6,    { 192, 108 },      defaultBounds2       },
    { TH06::TH06_ST6_BOSS7,    defaultPos1,       defaultBounds2       },
    { TH06::TH06_ST6_BOSS8,    defaultSpellPos2,  defaultBounds2       },
    { TH06::TH06_ST6_BOSS9,    defaultSpellPos3,  defaultBounds2       },

    { TH06::TH06_ST7_MID1,     defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06_ST7_MID2,     defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06_ST7_MID3,     defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06_ST7_END_NS1,  defaultPos1,       defaultBounds2       },
    { TH06::TH06_ST7_END_S1,   defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06_ST7_END_NS2,  defaultPos1,       defaultBounds2       },
    { TH06::TH06_ST7_END_S2,   defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06_ST7_END_NS3,  defaultPos1,       defaultBounds2       },
    { TH06::TH06_ST7_END_S3,   defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06_ST7_END_NS4,  defaultPos1,       defaultBounds2       },
    { TH06::TH06_ST7_END_S4,   defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06_ST7_END_NS5,  defaultPos1,       defaultBounds2       },
    { TH06::TH06_ST7_END_S5,   defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06_ST7_END_NS6,  defaultPos1,       defaultBounds2       },
    { TH06::TH06_ST7_END_S6,   defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06_ST7_END_NS7,  defaultPos1,       defaultBounds2       },
    { TH06::TH06_ST7_END_S7,   defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06_ST7_END_NS8,  defaultPos1,       defaultBounds2       },
    { TH06::TH06_ST7_END_S8,   defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06_ST7_END_S9,   defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06_ST7_END_S10,  defaultSpellPos1,  defaultBounds2       },
    { TH06::TH06NC_TLB1,       defaultSpellPos3, { 128, 80, 256, 144 } },
    { TH06::TH06NC_TLB2,       { 192, 192 }, { 32, 48, 352, 192 }      },
    { TH06::TH06NC_TLB3,       { 192, 170 }, { 32, 48, 352, 224 }      },
};
