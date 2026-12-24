#include "thprac_th06nc.h"
#include <imgui_internal.h>
#include <imgui_impl_dx11.h>
#include "wininternal.h"

#include <inttypes.h>

using namespace TH06;
using std::pair;

namespace TH06NC {
    THPracParam thPracParam{};
    intptr_t startBGM;

    AsciiManager* ASCII_MANAGER;
    Player* PLAYER;
    StageBackground* STAGE_BACKGROUND;
    void* ANM_MANAGER;
    EnemyManager* ENEMY_MANAGER;
    void* ECL_MANAGER;
    ZUNGui* ZUN_GUI;
    Enemy** BOSS_PTR;
    SaveReplayMenu** SAVE_REPLAY_MENU_PTR;


    // Practice Menu
    class THGuiPrac : public Gui::GameGuiWnd {
        Gui::GuiCombo mMode{ TH_MODE, TH06NC_MODE_SELECT };
        Gui::GuiCombo mStage{ TH_STAGE, TH_STAGE_SELECT };
        Gui::GuiCombo mWarp{ TH_WARP };
        Gui::GuiCombo mSection{ TH_MODE };
        Gui::GuiCombo mPhase{ TH_PHASE };
        Gui::GuiCheckBox mDlg{ TH_DLG };

        Gui::GuiSlider<uint32_t, ImGuiDataType_U32> mChapter{ TH_CHAPTER, 0, 0 };
        Gui::GuiSlider<int32_t, ImGuiDataType_S32> mFrame{ TH_FRAME, 0, frameMax[0], 1, 1000 };
        Gui::GuiSlider<int8_t, ImGuiDataType_S8> mLife{ TH_LIFE, 0, 8 };
        Gui::GuiSlider<int8_t, ImGuiDataType_S8> mBomb{ TH_BOMB, 0, 8 };
        Gui::GuiDrag<int64_t, ImGuiDataType_S64> mScore{ TH_SCORE, 0, 9999999990, 10, 100000000 };
        Gui::GuiSlider<int16_t, ImGuiDataType_S16> mPower{ TH_POWER, 0, 128 };
        Gui::GuiDrag<int32_t, ImGuiDataType_S32> mGraze{ TH_GRAZE, 0, 99999, 1, 10000 };
        Gui::GuiDrag<uint16_t, ImGuiDataType_U16> mPoint{ TH_POINT, 0, 9999, 1, 1000 };

        Gui::GuiCheckBox mBossMoveFree{ TH_BOSS_MOVE_FREE };
        Gui::GuiSlider<int32_t, ImGuiDataType_S32> mBossSpawnX{ TH_BOSS_X, 0, 384, 1, 100 };
        Gui::GuiSlider<int32_t, ImGuiDataType_S32> mBossSpawnY{ TH_BOSS_Y, 0, 448, 1, 100 };
        Gui::GuiDrag<int32_t, ImGuiDataType_S32> mRank{ TH06_RANK, 0, 999, 1, 100 };
        Gui::GuiCombo mFakeShot{ TH06_FS, TH06_TYPE_SELECT };
        Gui::GuiCheckBox mGuaranteeTLB{ TH06NC_TLB_LOCK };

        Gui::GuiNavFocus mNavFocus{ TH_STAGE, TH_MODE, TH_WARP, TH_FRAME,
            TH_MID_STAGE, TH_END_STAGE, TH_NONSPELL, TH_SPELL, TH_PHASE, TH_CHAPTER,
            TH_LIFE, TH_BOMB, TH_SCORE, TH_POWER, TH_GRAZE, TH_POINT,
            TH06_RANK, TH06_FS };

        uint32_t mDifficulty = UINT32_MAX;
        uint8_t mShotType = 0;

        THGuiPrac() noexcept {
            *mLife = 8;
            *mBomb = 8;
            *mPower = 128;
            *mMode = 2;
            *mScore = 0;
            *mGraze = 0;
            *mRank = 32;

            SetFade(0.8f, 0.1f);
            SetStyle(ImGuiStyleVar_WindowRounding, 0.0f);
            SetStyle(ImGuiStyleVar_WindowBorderSize, 0.0f);
            OnLocaleChange();
        }
        SINGLETON(THGuiPrac);

        const th_glossary_t* SpellPhase() {
            int section = CalcSection();

            switch (section) {
            case TH06_ST7_END_S9:
                return TH06_SPELL_PHASE_TIMEOUT;

            case TH06_ST7_END_S10:
                return TH06_SPELL_PHASE_QED;

            case TH06NC_TLB1:
            case TH06NC_TLB2:
                return TH_SPELL_PHASE_FULL;

            case TH06NC_TLB3:
                return TH_SPELL_PHASE1;

            default: return nullptr;
            }
        }

        int SectionWidget(int warpType) {
            static char chapterStr[256]{};
            int stage = *mStage;
            auto& chapterCounts = mChapterSetup[stage];

            int stgOffset = 0;
            if (stage == 3) // Stage 4 Fake Shot
                stgOffset = (*mFakeShot ? *mFakeShot - 1 : mShotType) + 4;

            switch (warpType) {
            case CHAPTER:
                mChapter.SetBound(1, chapterCounts[0] + chapterCounts[1]);

                if (chapterCounts[1] == 0)
                    sprintf_s(chapterStr, S(TH_STAGE_PORTION_N), *mChapter);
                else if (*mChapter <= chapterCounts[0])
                    sprintf_s(chapterStr, S(TH_STAGE_PORTION_1), *mChapter);
                else
                    sprintf_s(chapterStr, S(TH_STAGE_PORTION_2), *mChapter - chapterCounts[0]);

                mChapter(chapterStr);
                break;

            case MIDBOSS:
            case ENDBOSS:
                if (mSection(TH_WARP_SELECT_FRAME[warpType],
                    th_sections_cba[stage + stgOffset][warpType - 2],
                    th_sections_str[::Gui::LocaleGet()][mDifficulty])) {
                    *mPhase = 0;
                    BossCtrlsUpdate();
                }

                return th_sections_cba[stage][warpType - 2][*mSection];

            case TLB:
                if (mSection(TH_SPELL, th_sections_cba[6][2], th_sections_str[Gui::LocaleGet()][0])) {
                    *mPhase = 0;
                    BossCtrlsUpdate();
                }

                return th_sections_cba[6][2][*mSection];

            case NONSPELL:
            case SPELL:
                if (mSection(TH_WARP_SELECT_FRAME[warpType - 1],
                    th_sections_cbt[stage + stgOffset][warpType - 5],
                    th_sections_str[::Gui::LocaleGet()][mDifficulty])) {
                    *mPhase = 0;
                    BossCtrlsUpdate();
                }

                return th_sections_cbt[stage][warpType - 5][*mSection];

            case FRAME:
                mFrame();
                break;
            }

            return A0000ERROR;
        }

        int prevStage = *mStage; //st1
        void StageUpdate() {
            int stage = *mStage;

            // Adjust warp selection
            int warpType = *mWarp;

            if (stage == 6) { // change to Ex (warp has 1 more option)
                if (warpType >= TLB) *mWarp = warpType + 1;
            } else if (prevStage == 6) { // change from Ex (warp has 1 less option)
                if (warpType >= TLB) *mWarp = warpType - 1; // if TLB was selected, it changes to End Boss
            }

            // Adjust rank if left on default value
            int rank = *mRank;

            if (stage == 6) {
                if (rank == (mDifficulty > EASY ? NHL_RANK : EASY_RANK)) *mRank = EX_RANK;
            } else if (prevStage == 6) {
                if (rank == EX_RANK) *mRank = (mDifficulty > EASY ? NHL_RANK : EASY_RANK);
            }

            mFrame.SetBound(0, frameMax[stage]);
            prevStage = stage;
        }

        const BossSectionData* GetBossSectionData(int sectionID) {
            if (!sectionID || sectionID >= 10000 || sectionID == TH06_ST4_BOOKS)
                return nullptr;

            for (const BossSectionData& section : bossSections)
                if (section.sectionID == sectionID)
                    return &section;

            debug_msg("Warning: Failed to match boss section %d.", sectionID);
            return nullptr;
        }

        const BossSectionData* curSectionData;
        void BossCtrlsUpdate(const BossSectionData* sectionData = nullptr, bool resetPos = false) {
            if (!sectionData)
                sectionData = GetBossSectionData(CalcSection());

            if (sectionData) {
                if (resetPos || !curSectionData || (curSectionData->spawnPos.x == *mBossSpawnX && curSectionData->spawnPos.y == *mBossSpawnY)) {
                    *mBossSpawnX = sectionData->spawnPos.x;
                    *mBossSpawnY = sectionData->spawnPos.y;
                }

                if (*mBossMoveFree) {
                    mBossSpawnX.SetBound(0, 384);
                    mBossSpawnY.SetBound(0, 448);

                } else {
                    mBossSpawnX.SetBound(sectionData->moveBounds.left + 0, sectionData->moveBounds.right + 0);
                    mBossSpawnY.SetBound(sectionData->moveBounds.top + 0,  sectionData->moveBounds.bottom + 0);
                }

                curSectionData = sectionData;
            }
        }

        void PracticeMenu(Gui::GuiNavFocus& nav_focus) {
            mMode();
            int mode = *mMode;

            if (mStage()) {
                *mSection = *mChapter = 0;
                StageUpdate();
                BossCtrlsUpdate();
            }

            if (mode >= 2) {
                bool dlgSection = false;
                int stage = *mStage;
                int section = 0;

                if (mWarp(TH_WARP, stage == 6 ? TH06NC_WARP_SELECT_EX : TH_WARP_SELECT_FRAME)) {
                    *mSection = *mChapter = *mPhase = *mFrame = 0;
                    BossCtrlsUpdate();
                }

                int warpType = (stage == 6) ? *mWarp : fixType(*mWarp);
                if (warpType) {
                    if (stage == 3 && warpType > MIDBOSS && warpType != FRAME)
                        mFakeShot();

                    section = SectionWidget(warpType);
                    mPhase(TH_PHASE, SpellPhase());

                    dlgSection = SectionHasDlg(section);
                    if (dlgSection) mDlg();
                }

                if (mode % 2 == 0) mLife();
                mBomb();
                mScore();
                mScore.RoundDown(10);
                mPower();
                mGraze();
                mPoint();

                mRank();
                int32_t defaultRank = (stage == 6) ? EX_RANK : (mDifficulty == EASY ? EASY_RANK : NHL_RANK);
                if (*mRank != defaultRank) {
                    ImGui::SameLine();
                    float size = ImGui::GetFrameHeight();

                    ImGui::PushItemFlag(ImGuiItemFlags_NoNav, true);
                    if (ImGui::Button(S(TH06NC_RESET), ImVec2(size, size)))
                        *mRank = defaultRank;
                    ImGui::PopItemFlag();
                }

                if (stage == 6 && warpType > MIDBOSS && warpType != FRAME && section < TH06NC_TLB1)
                    mGuaranteeTLB();

                // Advanced Options
                if (showAdvPracParams && warpType >= MIDBOSS && warpType != FRAME && section != TH06_ST4_BOOKS) {
                    const BossSectionData* sectionData = GetBossSectionData(section);
                    bool unchanged = !*mBossMoveFree && sectionData->spawnPos.x == *mBossSpawnX && sectionData->spawnPos.y == *mBossSpawnY;
                    bool dlgActive = dlgSection && *mDlg;

                    ImGui::NewLine();
                    ImGui::TextUnformatted(S(TH_ADV_PARAMS));
                    ImGui::Separator();

                    ImGui::BeginDisabled(dlgActive);
                    if (mBossMoveFree()) BossCtrlsUpdate(sectionData);
                    mBossSpawnX();
                    mBossSpawnY();

                    ImGui::BeginDisabled(unchanged);
                    if (ImGui::Button(S(TH_RESET))) BossCtrlsReset(sectionData);
                    ImGui::EndDisabled(unchanged);
                    ImGui::EndDisabled(dlgActive);
                }
            }

            nav_focus();
        }

        virtual void OnLocaleChange() override {
            constexpr float asnWidth = 0.26f;
            constexpr float enWidth = asnWidth * 1.2f;
            float asnHeight = showAdvPracParams ? 0.71f : 0.58f;
            float enHeight = asnHeight;

            constexpr float targetX = 0.81f;
            constexpr float asnX = targetX - asnWidth / 2.f;
            constexpr float enX = targetX - enWidth / 2.f;

            float targetY = showAdvPracParams ? 0.45f : 0.4f;
            float asnY = targetY - asnHeight / 2.f;
            float enY = targetY - enHeight / 2.f;

            SetTitle(S(TH_MENU));

            switch (Gui::LocaleGet()) {
            case LOCALE_ZH_CN:
            case LOCALE_JA_JP:
                SetSizeRel(asnWidth, asnHeight);
                SetPosRel(asnX, asnY);
                break;

            case LOCALE_EN_US:
                SetSizeRel(enWidth, enHeight);
                SetPosRel(enX, enY);
                break;

            default:
                break;
            }
        }

        virtual void OnContentUpdate() override {
            ImGui::TextUnformatted(S(TH_MENU));
            ImGui::Separator();

            PracticeMenu(mNavFocus);
        }

        int CalcSection() {
            int stage = *mStage;
            int warpType = *mWarp;
            if (stage != 6) warpType = fixType(warpType);

            switch (warpType) {
            case CHAPTER:
                return *mChapter + 10000;

            case MIDBOSS:
            case ENDBOSS:
                return th_sections_cba[stage][warpType - 2][*mSection];

            case TLB:
                return th_sections_cba[6][2][*mSection];

            case NONSPELL:
            case SPELL:
                return th_sections_cbt[stage][warpType - 5][*mSection];

            default:
                return 0;
            }
        }

        bool SectionHasDlg(int32_t section) {
            switch (section) {
            case TH06_ST1_BOSS1:
            case TH06_ST2_BOSS1:
            case TH06_ST3_BOSS1:
            case TH06_ST4_BOSS1:
            case TH06_ST5_BOSS1:
            case TH06_ST5_MID1:
            case TH06_ST6_BOSS1:
            case TH06_ST6_MID1:
            case TH06_ST7_END_NS1:
            case TH06_ST7_MID1:
            case TH06NC_TLB1:
                return true;
            default:
                return false;
            }
        }

    public:
        bool showAdvPracParams = false;

        __declspec(noinline) void OpenMenu() {
            SetFade(0.8f, 0.1f);
            Open();

            // Adjust rank if changed to/from easy with Ex not selected
            uint32_t curDifficulty = DIFFICULTY();
            if (mDifficulty != curDifficulty && *mStage != 6) {
                int rank = *mRank;

                if (curDifficulty == EASY) {
                    if (rank == NHL_RANK) *mRank = EASY_RANK;
                } else if(mDifficulty == EASY) {
                    if (rank == EASY_RANK) *mRank = NHL_RANK;
                }
            }

            mDifficulty = curDifficulty;
            mShotType = GAME_MANAGER->GetShotID();
        }

        __declspec(noinline) void ConfirmMenu() {
            SetFade(0.8f, 0.8f);
            Close();
            *mNavFocus = 0;
            thPracParam.Reset();

            int mode = *mMode;
            int section = CalcSection();
            bool doDlg = SectionHasDlg(section) ? *mDlg : false;

            thPracParam.mode = mode >= 2;
            thPracParam.gameMode = mode % 2;
            thPracParam.stage = *mStage;
            thPracParam.section = section;
            thPracParam.phase = *mPhase;
            thPracParam.frame = *mFrame;
            thPracParam.lastFrame = 0;
            thPracParam.dlg = doDlg;

            thPracParam.score = *mScore;
            thPracParam.life  = *mLife;
            thPracParam.bomb  = *mBomb;
            thPracParam.power = *mPower;
            thPracParam.graze = *mGraze;
            thPracParam.point = *mPoint;

            const BossSectionData* sectionData = GetBossSectionData(section);
            int32_t bossSpawnX = *mBossSpawnX;
            int32_t bossSpawnY = *mBossSpawnY;

            thPracParam.bossMoveFree = doDlg ? false : *mBossMoveFree;
            thPracParam.bossSpawnAdjust = !doDlg && sectionData && (bossSpawnX != sectionData->spawnPos.x || bossSpawnY != sectionData->spawnPos.y);
            thPracParam.bossSpawnX = bossSpawnX;
            thPracParam.bossSpawnY = bossSpawnY;

            thPracParam.rank = *mRank;
            if (thPracParam.section >= TH06_ST4_BOSS1 && thPracParam.section <= TH06_ST4_BOSS7)
                 thPracParam.fakeType = *mFakeShot;
            else thPracParam.fakeType = 0;
            if (thPracParam.section >= TH06_ST7_END_NS1 && thPracParam.section <= TH06_ST7_END_S10)
                thPracParam.guaranteeTLB = *mGuaranteeTLB;
            else thPracParam.guaranteeTLB = false;
        }

        __declspec(noinline) void CloseMenu() {
            Close();
            *mNavFocus = 0;
        }

        __declspec(noinline) void ClosePracticeScreen() {
            mDifficulty = UINT32_MAX;
        }

        __declspec(noinline) void RestoreDifficulty() {
            // ensure the game menu's difficulty is restored to what it was
            // when practice started (extra stage sets it to 4)
            if (mDifficulty != UINT32_MAX) GAME_MANAGER(difficulty) = mDifficulty;
        }

        inline void BossCtrlsReset(const BossSectionData* sectionData = nullptr) {
            BossCtrlsUpdate(sectionData, true);
            *mBossMoveFree = false;
        }
    };


    // Advanced Options
    class THAdvOptWnd : public Gui::GameGuiWnd {
        Gui::GuiSlider<uint8_t, ImGuiDataType_U8> mFastforwardMult { TH_FPS_RPY_FAST, 2, 64 };
        Gui::GuiSlider<uint8_t, ImGuiDataType_U8> mSlowdownDiv { TH_FPS_RPY_SLOW, 2, 32 };

        const ImVec2 rootChildSize = ImVec2(0.0f, 0.0f);
        uint64_t slowHeldTime = 0;
        adv_opt_ctx mOptCtx;
        bool userVsyncFlag;

        THAdvOptWnd() noexcept {
            SetFade(0.8f, 0.2f);
            SetWndFlag(ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove);
            SetStyle(ImGuiStyleVar_WindowRounding, 0.0f);
            SetStyle(ImGuiStyleVar_WindowBorderSize, 0.0f);
            OnLocaleChange();

            mOptCtx.fps_status = 2;
            *mFastforwardMult = 8;
            *mSlowdownDiv = 2;
        }
        SINGLETON(THAdvOptWnd);

        void FpsSet(double fps) {
            LARGE_INTEGER freq;
            QueryPerformanceFrequency(&freq);
            const uint64_t fpsConstant = (uint64_t)(((double)freq.QuadPart / fps) + 0.5);
            const bool disableVsync = (fps != 60.0);

            if (disableVsync && *(uint64_t*)FPS_LIMITER_CONSTANT == 166667)
                userVsyncFlag = *(uint32_t*)VSYNC_FLAG;

            if (disableVsync || !userVsyncFlag) {
                *(uint32_t*)VSYNC_FLAG = disableVsync;
                SUPERVISOR(vSyncSetting) = !disableVsync;
            }

            *(uint64_t*)FPS_LIMITER_CONSTANT = fpsConstant;
        }

        void ReplayFastFpsSet(uint8_t mult) {
            DWORD oldProtect;
            VirtualProtect((void*)REPLAY_FASTFORWARD_LOOP_CNT, 1, PAGE_EXECUTE_READWRITE, &oldProtect);
            *(uint8_t*)REPLAY_FASTFORWARD_LOOP_CNT = mult - 1;
            VirtualProtect((void*)REPLAY_FASTFORWARD_LOOP_CNT, 1, oldProtect, &oldProtect);

            VirtualProtect((void*)(REPLAY_MULT_STR + 1), 2, PAGE_EXECUTE_READWRITE, &oldProtect);
            snprintf((char*)(REPLAY_MULT_STR + 1), 3, "%u", mult);
            VirtualProtect((void*)(REPLAY_MULT_STR + 1), 2, oldProtect, &oldProtect);
        }

        bool SlowdownPrereqs() {
            return GAME_MANAGER(inReplay) && !GAME_MANAGER(pauseState)
                && !(*(uint32_t*)INPUT_ADDR & RPY_SHOOT) // note: unlike shoot, focus is not tracked in the standard input var during replays
                && (*(uint8_t*)IS_SHIFT_HELD || *(uint8_t*)IS_EITHER_FAR_TRIGGER_HELD);
        }

    public:
        bool splitPracHistory = true;
        bool showYellowBonus = true;
        bool showHistory = true;
        bool showSessionHistory = true;

    protected:
        virtual void OnLocaleChange() override {
            SetTitle(S(TH_SPELL_PRAC));
            SetSizeRel(1.0f, 1.0f);
            SetPosRel(0.0f, 0.0f);
            SetAutoSpacing(true);
        }

        virtual void OnPreUpdate() override {
            if (Gui::GetChordPressed(hotkeys.advanced_menu)) {
                if (this->IsOpen()) this->Close();
                else this->Open();
            }
        }

        virtual void OnContentUpdate() override {
            ImGui::TextUnformatted(S(TH_ADV_OPT));
            ImGui::Separator();
            ImGui::BeginChild("Adv. Options", rootChildSize);

            if (BeginOptGroup<TH_GAME_SPEED>()) {
                if (GameFPSOpt(mOptCtx, false, false))
                    FpsSet((double)mOptCtx.fps);

                ImGui::PushItemWidth(Gui::GetRelWidth(0.23f));
                if (mFastforwardMult("x%d"))
                    ReplayFastFpsSet(*mFastforwardMult);

                mSlowdownDiv("÷%d");
                ImGui::SameLine();
                Gui::HelpMarker(S(TH06NC_SLOWDOWN_HINT));

                ImGui::PopItemWidth();
                EndOptGroup();
            }

            if (BeginOptGroup<TH_GAMEPLAY>()) {
                bool isSpellActive = GetMemContent(ECL_MANAGER_ADDR) && !GAME_MANAGER(inReplay) && *(uint32_t*)SPELLCARD_IS_ACTIVE;

                ImGui::BeginDisabled(isSpellActive);
                ImGui::Checkbox(S(TH06NC_SPLIT_PRAC_HISTORY), &splitPracHistory);
                if (isSpellActive) {
                    ImGui::EndDisabled();
                    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", S(TH06NC_SPLIT_PRAC_HISTORY_DISABLE_HINT));
                }
                ImGui::SameLine();
                Gui::HelpMarker(S(TH06NC_SPLIT_PRAC_HISTORY_DESC));

                ImGui::Checkbox(S(TH06NC_TRACKER_SHOW_YELLOW), &showYellowBonus);
                ImGui::SameLine();
                Gui::HelpMarker(S(TH06NC_TRACKER_SHOW_YELLOW_DESC));

                ImGui::Checkbox(S(TH06NC_TRACKER_SHOW_HISTORY), &showHistory);
                ImGui::Checkbox(S(TH06NC_TRACKER_SHOW_SESSION), &showSessionHistory);

                THGuiPrac& pracGui = THGuiPrac::singleton();
                if (ImGui::Checkbox(S(TH_SHOW_ADV_PARAMS), &pracGui.showAdvPracParams)) {
                    pracGui.RefreshLocale(); // update window height
                    pracGui.BossCtrlsReset();
                }
                EndOptGroup();
            }

            AboutOpt();
            ImGui::EndChild();
            ImGui::SetWindowFocus();
        }

    public:
        bool DoSlowdownSkipTick() {
            if (!SlowdownPrereqs()) return false;
            return slowHeldTime++ % *mSlowdownDiv;
        }

        void SlowdownTextDraw(Float2* stackPos) {
            if (!SlowdownPrereqs()) return;

            // note: would be nice to also lower the text size for v1.07b and above
            if (gameVersion == VER_1_07A) *stackPos = { 305.0f, 439.0f };
            else *stackPos = { 300.0f, 444.0f };

            float alpha = 150.0f + 52.5f * (sin(slowHeldTime * 0.1f) + 1.0f);
            ASCII_MANAGER->curColor = { 0xd6, 0xb4, 0xb5, (uint8_t)alpha };
            DRAW_ASCII_TEXT(ASCII_MANAGER, stackPos, "/%d", *mSlowdownDiv);
            ASCII_MANAGER->curColor = { 255, 255, 255, 255 };
        }
    };


    // In-Game Tracker
    class THTracker : public Gui::GameGuiWnd {
        uint8_t shotID;
        uint32_t blockedHits = 0;
        uint32_t misses = 0;
        uint32_t bombs = 0;

        uint32_t lastSpellID;
        uint32_t lastSpellTimer;

        static const uint32_t BOOKS_ID = 134; // #TLB3 + 1
        struct History { uint32_t attempts; uint32_t captures; };
        History seshStartSpellHistory[BOOKS_ID + 1];
        History seshStartMainHistory[BOOKS_ID];

        const th_glossary_t shotNames[4] = {
            TH_TRACKER_REIMU_A, TH_TRACKER_REIMU_B,
            TH_TRACKER_MARISA_A, TH_TRACKER_MARISA_B
        };

        THTracker() noexcept {
            SetTitle("Tracker");
            SetFade(0.8f, 0.4f);
            SetWndFlag(ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs |
                ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
            OnLocaleChange();
        }
        SINGLETON(THTracker);

    protected:
        void UpdateSize(uint32_t tableLineCnt) {
            constexpr float width = 0.15f;
            const float height = 0.0286f * tableLineCnt + 0.06f;
            SetSizeRel(width, height);

            constexpr float targetX = 0.865f;
            constexpr float targetY = 0.755f;
            SetPosRel(targetX - width / 2.f, targetY - height / 2.f);
        }

        virtual void OnLocaleChange() override {
            UpdateSize(2);
        }

        uint64_t& GetBooksHistory(uint32_t diff) {
            SavefileSpellData& spellData = SPELL_DATA(118); // silent selene unused registers (easy-luna diffs)
            return spellData.spellPracHighScores[diff][shotID];
        }

        virtual void OnPreUpdate() override {
            bool isBooksActive = false;

            if (GAME_MANAGER(stage) == 4) { // check for Books Attempt & increment attempt/cap
                const uint32_t difficulty = GAME_MANAGER(difficulty);
                uint32_t timelineTime = (uint32_t)ENEMY_MANAGER->timelineTime.current;
                isBooksActive = timelineTime >= st4BooksTime && timelineTime < midbossTime[3];

                if (timelineTime == st4BooksTime) { // attempt start
                    uint32_t& attemptCnt = ((uint32_t*)&GetBooksHistory(difficulty))[0];
                    if (attemptCnt < UINT32_MAX) attemptCnt++;
                    *(uint8_t*)SPELLCARD_CAPTURE_FLAG = 1;

                } else if (timelineTime == midbossTime[3] && *(uint8_t*)SPELLCARD_CAPTURE_FLAG) { // cap
                    uint32_t& captureCnt = ((uint32_t*)&GetBooksHistory(difficulty))[1];
                    if (captureCnt < UINT32_MAX) captureCnt++;
                }
            }

            if (isBooksActive) {
                lastSpellID = BOOKS_ID;
                lastSpellTimer = 280;
            } else if (*(uint32_t*)SPELLCARD_IS_ACTIVE) {
                lastSpellID = *(uint32_t*)SPELLCARD_ID;
                lastSpellTimer = 280;
            } else if (GAME_MANAGER(inSpellPrac)) {
                lastSpellID = GAME_MANAGER(spellPracSpellNum);
                lastSpellTimer = 1;
            } else if (lastSpellTimer && !GAME_MANAGER(pauseState))
                lastSpellTimer--;

            if (tracker_open && GetMemContent(ECL_MANAGER_ADDR)) Open();
            else Close();
        }

        virtual void OnContentUpdate() override {
            char shotNameBuf[32];
            snprintf(shotNameBuf, sizeof(shotNameBuf), "%s", S(shotNames[shotID]));
            ImGui::SetCursorPosX(ImGui::GetWindowSize().x * 0.5f - ImGui::CalcTextSize(shotNameBuf).x * 0.5f);
            ImGui::TextUnformatted(shotNameBuf);

            uint32_t tableLineCnt = 0;
            THAdvOptWnd& options = THAdvOptWnd::singleton();
            ImGui::BeginTable("Tracker Table", 2);

            if (!GAME_MANAGER(inSpellPrac) || blockedHits) { // misses
                ImGui::TableNextRow();

                ImGui::TableNextColumn();
                ImGui::TextUnformatted(S(TH_TRACKER_MISS));
                ImGui::TableNextColumn();
                if (blockedHits) ImGui::Text("%d (%d)", misses, blockedHits);
                else ImGui::Text("%d", misses);
                tableLineCnt += 1;
            }

            if (!GAME_MANAGER(inSpellPrac)) { // bombs
                ImGui::TableNextRow();

                ImGui::TableNextColumn();
                ImGui::TextUnformatted(S(TH_TRACKER_BOMB));
                ImGui::TableNextColumn();
                ImGui::Text("%d", bombs);
                tableLineCnt += 1;
            }

            // spell history + Yellow Bonus & SCB (if in prac)
            if (lastSpellTimer) { // note: we keep spell info on screen for a lil after cap (so history can be updated post-cap)
                const bool isBooks = lastSpellID == BOOKS_ID;
                const uint32_t difficulty = GAME_MANAGER(difficulty);
                const bool isEasySt6 = (difficulty == EASY && GAME_MANAGER(stage) == 6); // no allocated spell data

                if (!isEasySt6) { // total history
                    uint32_t captureCnt, attemptCnt;

                    if (isBooks) {
                        uint32_t* booksHistory = (uint32_t*)&GetBooksHistory(difficulty);
                        attemptCnt = booksHistory[0];
                        captureCnt = booksHistory[1];

                    } else {
                        SavefileSpellData& spellData = SPELL_DATA(lastSpellID);

                        if (GAME_MANAGER(inSpellPrac)) {
                            captureCnt = spellData.spellPracCaptures[difficulty][shotID];
                            attemptCnt = spellData.spellPracAttempts[difficulty][shotID];

                        } else if (GAME_MANAGER(inPracticeMode) && options.splitPracHistory) {
                            uint32_t unusedDifficulty = difficulty == EXTRA ? EASY : EXTRA;
                            captureCnt = spellData.spellPracCaptures[unusedDifficulty][shotID];
                            attemptCnt = spellData.spellPracAttempts[unusedDifficulty][shotID];

                        } else {
                            captureCnt = spellData.captureCount;
                            attemptCnt = spellData.attemptCount;
                        }
                    }

                    if (options.showHistory) {
                        ImGui::TableNextRow();

                        ImGui::TableNextColumn();
                        ImGui::TextUnformatted(S(TH_TRACKER_HISTORY));
                        ImGui::TableNextColumn();

                        if (attemptCnt)
                            ImGui::Text("%d / %d (%d%%)", captureCnt, attemptCnt, captureCnt * 100 / attemptCnt);
                        else ImGui::Text("%d / %d", captureCnt, attemptCnt);
                        tableLineCnt++;
                    }

                    // session history
                    if (options.showSessionHistory && !GAME_MANAGER(inReplay) && (GAME_MANAGER(inPracticeMode) || GAME_MANAGER(inSpellPrac))) {
                        ImGui::TableNextRow();

                        ImGui::TableNextColumn();
                        ImGui::TextUnformatted(S(TH_TRACKER_SESSION));
                        ImGui::TableNextColumn();

                        History& seshStartHistory =
                            (isBooks || GAME_MANAGER(inSpellPrac) || options.splitPracHistory)
                            ? seshStartSpellHistory[lastSpellID] : seshStartMainHistory[lastSpellID];

                        int32_t seshAttemptCnt = attemptCnt - seshStartHistory.attempts;
                        int32_t seshCaptureCnt = captureCnt - seshStartHistory.captures;

                        if (seshAttemptCnt)
                            ImGui::Text("%d / %d (%d%%)", seshCaptureCnt, seshAttemptCnt, seshCaptureCnt * 100 / seshAttemptCnt);
                        else ImGui::Text("%d / %d", seshCaptureCnt, seshAttemptCnt);
                        tableLineCnt++;
                    }
                }

                if ((GAME_MANAGER(inPracticeMode) || GAME_MANAGER(inSpellPrac) || GAME_MANAGER(inReplay)) && !isBooks) {
                    bool isSpellActive = *(uint32_t*)SPELLCARD_IS_ACTIVE;

                    if (options.showYellowBonus) {
                        ImGui::TableNextRow();

                        ImGui::TableNextColumn();
                        ImGui::TextUnformatted(S(TH06NC_TRACKER_YELLOW));
                        ImGui::TableNextColumn();

                        if (isSpellActive) { // same calculation as spell cancel, just without the spell cancel
                            uint32_t yellowBonus = 0;
                            uint32_t bonusIncrement = 2000;

                            for (int i = 0; i < 640; i++) {
                                if (((Bullet*)BULLET_ARRAY)[i].state) {
                                    yellowBonus += bonusIncrement;
                                    if (bonusIncrement < 12800) bonusIncrement += 10;
                                }
                            }
                            ImGui::Text("%d", yellowBonus);
                        }
                        else ImGui::Text("%d", ZUN_GUI->impl->storedYellowBonus);
                        tableLineCnt += 1;
                    }

                    ImGui::TableNextRow();

                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(S(TH_TRACKER_SCB));
                    ImGui::TableNextColumn();

                    if (*(uint8_t*)SPELLCARD_CAPTURE_FLAG == 0 && !GAME_MANAGER(inSpellPrac)) {
                        ImGui::TextUnformatted("Failed");
                    } else if (isSpellActive) {
                        uint32_t scbBase = *(uint32_t*)BASE_SPELL_CARD_BONUS;
                        ImGui::Text("%d", scbBase + (ZUN_GUI->bossTimerSec * scbBase) / 10);
                    } else {
                        ImGui::Text("%d", ZUN_GUI->impl->storedSCB);
                    }
                    tableLineCnt += 1;
                }
            }

            ImGui::EndTable();
            UpdateSize(tableLineCnt);
        }

    public:
        void Reset() {
            misses = bombs = 0;
            lastSpellTimer = 0;
            blockedHits = 0;

            this->shotID = GAME_MANAGER->GetShotID();

            if (SUPERVISOR(curState) == IN_RUN && !GAME_MANAGER(inReplay)) { // refresh session start attempt counts
                const uint32_t difficulty = GAME_MANAGER(difficulty);

                if (GAME_MANAGER(inPracticeMode)) {
                    uint32_t unusedDifficulty = (thPracParam.stage == 6) ? EASY : EXTRA; // note: extra difficulty not set yet

                    for (uint32_t i = 0; i < BOOKS_ID; i++) {
                        SavefileSpellData& spellData = SPELL_DATA(i);
                        seshStartMainHistory[i] = { spellData.attemptCount, spellData.captureCount };

                        seshStartSpellHistory[i] = {
                            spellData.spellPracAttempts[unusedDifficulty][shotID],
                            spellData.spellPracCaptures[unusedDifficulty][shotID],
                        };
                    }

                    uint32_t* booksHistory = (uint32_t*)&GetBooksHistory(difficulty);
                    seshStartSpellHistory[BOOKS_ID] = { booksHistory[0], booksHistory[1] };

                } else if (GAME_MANAGER(inSpellPrac)) {
                    for (uint32_t i = 0; i < BOOKS_ID; i++) {
                        SavefileSpellData& spellData = SPELL_DATA(i);

                        seshStartSpellHistory[i] = {
                            spellData.spellPracAttempts[difficulty][shotID],
                            spellData.spellPracCaptures[difficulty][shotID],
                        };
                    }
                }
            }
        }

        void CountMiss() { misses++; }
        void CountBomb() { bombs++; }
        void CountBlockedHit() { blockedHits++; }
    };


    // Overlay (Backspace Menu)
    class THOverlay : public Gui::GameGuiWnd {
        THOverlay() noexcept {
            SetTitle("Mod Menu");
            SetFade(0.5f, 0.5f);
            SetSize(0.0f, 0.0f);
            SetWndFlag(ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize |
                ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                ImGuiWindowFlags_NoNav | 0);
            OnLocaleChange();

            mInvincible.SetupHooksRT(GetHookAddr);
            mInfLives.SetupHooksRT(GetHookAddr);
            mInfBombs.SetupHooksRT(GetHookAddr);
            mInfPower.SetupHooksRT(GetHookAddr);
            mTimeLock.SetupHooksRT(GetHookAddr);
            mAutoBomb.SetupHooksRT(GetHookAddr);
            mElBgm.SetupHooksRT(GetHookAddr);
        }
        SINGLETON(THOverlay);

    protected:
        virtual void OnLocaleChange() override {
            SetPosRel(0.006f, 0.01f);
        }

        virtual void OnPreUpdate() override {
            if (mMenu(false) && !ImGui::IsAnyItemActive()) {
                if (*mMenu) Open();
                else Close();
            }
        }

        virtual void OnContentUpdate() override {
            bool inMainMenu = (GetMemContent(ECL_MANAGER_ADDR) == 0);

            mInvincible();
            if (inMainMenu || GAME_MANAGER(mode) != 1) mInfLives();
            mInfBombs();
            mInfPower();
            mTimeLock();
            mAutoBomb();
            if (inMainMenu || GAME_MANAGER(inPracticeMode)) mElBgm();
        }

        GuiHotKeyChord mMenu{ "ModMenuToggle", "BACKSPACE", hotkeys.backspace_menu };

        HOTKEY_DEFINE_RT(mInvincible, TH_MUTEKI, "F1", VK_F1)
        PATCH_HK(BULLET_HIT_BIG_PARTICLE, NOP(5)),
        EHOOK_HK(BULLET_HIT_SET_PLY_STATE, 7, {
            PLAYER->player_state = 0; // default state (not pre-death)
            THTracker::singleton().CountBlockedHit();
        }),
        PATCH_HK(LASER_HIT_BIG_PARTICLE, NOP(5)),
        EHOOK_HK(LASER_HIT_SET_PLY_STATE, 7, {
            PLAYER->player_state = 0; // default state (not pre-death)
            THTracker::singleton().CountBlockedHit();
        })
        HOTKEY_ENDDEF();

        HOTKEY_DEFINE_RT(mInfLives, TH_INFLIVES, "F2", VK_F2)
        PATCH_HK(LIFE_CNT_FETCH, "B801000000" NOP(2)), // prevent game over
        PATCH_HK(LIFE_CNT_DECREASE, NOP(6)),
        PATCH_HK(LAST_LIFE_HIT_DROP_FS, NOP(6))
        HOTKEY_ENDDEF();

        HOTKEY_DEFINE_RT(mInfBombs, TH_INFBOMBS, "F3", VK_F3)
        PATCH_HK(BOMB_CNT_DECREASE, NOP(6))
        HOTKEY_ENDDEF();

        HOTKEY_DEFINE_RT(mInfPower, TH_INFPOWER, "F4", VK_F4)
        PATCH_HK(POWER_DECREASE, NOP(7)),
        PATCH_HK(POWER_MIN_CHALLENGE_MODE, NOP(8))
        HOTKEY_ENDDEF();

        HOTKEY_DEFINE_RT(mTimeLock, TH_TIMELOCK, "F5", VK_F5)
        PATCH_HK(ENEMY_MGR_TICK_BOSS_TIME, NOP(2)),
        EHOOK_HK(ENEMY_MGR_TICK_TIMELINE, 2, { // freeze timeline progress during st1/2/4/5 mid (missing boss_wait)
            constexpr int32_t midLength[5] = { (24 + 22) * 60, 32 * 60, 0, 40 * 60, (40 + 30) * 60 };
            constexpr int32_t midExtraWait[5] = { 4 * 60, 15 * 60, 0, 10 * 60, 5 * 60 };

            const uint32_t st = GAME_MANAGER(stage) - 1;
            if (st < 5 && st != 2) {
                const bool bossExists = ZUN_GUI->isBossPresent;
                const int32_t midStart = midbossTime[st] + (st == 4 ? 2 : 0);
                const int32_t curTime = (int32_t)pCtx->Rcx;

                if (bossExists && curTime >= midStart && curTime < midStart + midLength[st]) {
                    const int32_t noWaitTime = midStart + midExtraWait[st];

                    if (curTime < noWaitTime) pCtx->Rcx = noWaitTime; // remove unnecessary wait
                    return; // don't tick timeline
                }
            }

            OG_INS(pCtx->Rcx += 1);
            // minor bug: if someone enables Time Lock then disables it then re-enables it in the last midExtraWait frames
            // of the midboss, this fails. not a big deal, obviously
        }),

        // Fixing minor ECL issues caused by Time Lock
        EHOOK_HK(ECL_MODULO_GET_BOSS_TIME, 4, { // boss time ECL access by Meiling midspell (and literally nothing else, I checked)
            pCtx->Rsi = (uintptr_t)&STAGE_BACKGROUND->timelineTime.current; // frozen boss time makes the pattern act strange; anything that *does* tick works fine
        }),
        EHOOK_HK(ECL_SET_IC1, 2, { // Daiyousei loops 8 times by default and then stops (only thing that sets IC1 in Stage 2)
            const bool inDaiyousei = (GAME_MANAGER(stage) == 2);
            *(uint32_t*)pCtx->Rdi = inDaiyousei ? 8 : OG_INS((uint32_t)pCtx->Rax); // don't advance loop
        }),
        EHOOK_HK(ECL_SET_IC0, 2 , { // Rumia midnon leaves after 2 full loops by default
            const bool inRumiaMidnon = (GAME_MANAGER(stage) == 1
                                     && ENEMY_MANAGER->timelineTime.current < (int32_t)bossDlgTime[0]
                                     && !*(uint32_t*)SPELLCARD_IS_ACTIVE);

            *(uint32_t*)pCtx->Rdi = inRumiaMidnon ? 2 : OG_INS((uint32_t)pCtx->Rax); // don't advance loop
        })
        HOTKEY_ENDDEF();

        HOTKEY_DEFINE_RT(mAutoBomb, TH_AUTOBOMB, "F6", VK_F6)
        EHOOK_HK(BOMB_INPUT_CHECK, 6, {
            uint16_t player_state = *(uint16_t*)(pCtx->Rdi + 0x7898);

            if (player_state == 0x2) pCtx->Rip = BOMB_INPUT_CHECK_PASS; // pre-death state
            OG_INS(else if (pCtx->EFlags & EFLAGS::ZF) pCtx->Rip = BOMB_INPUT_CHECK_FAIL);
        })
        HOTKEY_ENDDEF();

    public:
        inline static intptr_t storedBGM;
        static bool ShouldKeepBGM() {
            uint32_t gameState = SUPERVISOR(curState);

            if (!GAME_MANAGER(inPracticeMode)) return false;
            if (gameState != RESTART_END && gameState != RESTART_START) return false;
            if (!thPracParam.mode) return false;
            if (!thPracParam.section && thPracParam.frame < 60) return false;
            if (*(int32_t*)BGM_ADDR != startBGM) return false;

            return true; // keep BGM
        }

        HOTKEY_DEFINE_RT(mElBgm, TH_EL_BGM, "F7", VK_F7)
        EHOOK_HK(PAUSE_MENU_BGM_PAUSE, 5, {
            if (!GAME_MANAGER(inPracticeMode))
                OG_INS(BGM_PAUSE(pCtx->Rcx, 0));
        }),
        EHOOK_HK(GAME_MGR_END_PAUSE_BGM, 6, {
            if (ShouldKeepBGM()) {
                int32_t curBGM = *(int32_t*)BGM_ADDR;
                BGM_RESUME(curBGM, 3); // resume bgm if it was paused (i.e. toggle on ElBgm after pausing)
                storedBGM = curBGM;
                pCtx->Rcx = (uint64_t)-1;

            } else OG_INS(pCtx->Rcx = *(int32_t*)BGM_ADDR); // do stop
        }),
        EHOOK_HK(GAME_MGR_REG_PLAY_BGM, 5, { // disable bgm start (on stage start) when doing restart
            if (ShouldKeepBGM()) {
                *(intptr_t*)BGM_ADDR = storedBGM;
                storedBGM = (intptr_t)nullptr;

            } else OG_INS(BGM_PLAY(pCtx->Rcx, pCtx->Rdx)); // do play
        })
        HOTKEY_ENDDEF();
    };


    // Gui components update
    void GuiUpdate() {
        bool isAdvOptWndOpen = THAdvOptWnd::singleton().IsOpen();
        GameGuiBegin(IMPL_WIN32_DX11, !isAdvOptWndOpen);

        Gui::KeyboardInputUpdate(VK_ESCAPE);
        THGuiPrac::singleton().Update();
        THOverlay::singleton().Update();
        THTracker::singleton().Update();
        THAdvOptWnd::singleton().Update();

        GameGuiEnd(THGuiPrac::singleton().IsOpen() || isAdvOptWndOpen);
    }


    // ECL Patching Tools
    void THPatch(ECLHelper&, int32_t, th_sections_t);
    void THStageWarp(int, int);

    __declspec(noinline) void THSectionPatch() {
        ECLHelper ecl;
        ecl.SetBaseAddr(ECL_MANAGER);
        int32_t section = thPracParam.section;

        if (section < 10000) THPatch(ecl, thPracParam.stage, (th_sections_t)section);
        else THStageWarp(thPracParam.stage, section - 10000);
    }

    void ECLWarp(int32_t time) {
        ENEMY_MANAGER->timelineTime.current = time;
    }

    void PostStartWarpAdjustments() {
        ZUN_GUI->impl->mapleStatus = 2; // hide stage logo/title
        ZUN_GUI->impl->stageIllustration.colorFilter.a = 255; // show stage HUD illustration

        // disable iframes
        PLAYER->player_state = 0;
        PLAYER->state_timer = 0;
    }

    __declspec(noinline) void THStageWarp(int32_t stage, int32_t portion) {
        int32_t warp = stageWarps[stage][portion - 1];

        if (warp) {
            ECLWarp(warp);
            PostStartWarpAdjustments();
        }
    }

    void ECLSetInsTime(ECLHelper& ecl, int offset, int32_t ecl_time, bool timeline = false) {
        ecl << pair{ offset, timeline ? (int16_t)ecl_time : ecl_time };
    }

    template<typename... KVPairs>
    void ECLSetArgs(ECLHelper& ecl, int offset, KVPairs&&... args) {
        (ecl << ... << pair{ offset + 0xc + args.first, args.second });
    }

    template<typename... KVPairs>
    void ECLMakeIns(ECLHelper& ecl, int offset, int32_t ecl_time, ECL_OP op, KVPairs&&... args) {
        ecl.SetPos(offset);
        ecl << ecl_time << op.code << op.size << 0x00ffff00;
        if constexpr (sizeof...(args) > 0) ECLSetArgs(ecl, offset, args...);
    }

    void ECLDisable(ECLHelper& ecl, int offset, bool timeline = false) {
        ecl << pair{ offset + 0x4, (int16_t)(timeline ? 14 : 0) };
    }

    void ECLSkipBossMovement(ECLHelper& ecl, int baseMove = 0, int patternMove = 0) {
        if (baseMove) ECLSetArgs(ecl, baseMove, pair{ 0, 0 });

        if (thPracParam.bossSpawnAdjust) {
            if (baseMove) ECLSetArgs(ecl, baseMove,
                pair{ 0x4, (float)thPracParam.bossSpawnX },
                pair{ 0x8, (float)thPracParam.bossSpawnY });

            if (patternMove) ECLDisable(ecl, patternMove);
        }
    }

    void ECLHandleMoveLimit(ECLHelper& ecl, uint32_t moveLimit) {
        if (thPracParam.bossMoveFree) {
            ECLSetArgs(ecl, moveLimit,
                pair{ 0x0, 0.f },   pair{ 0x4, 0.f }, // bounds start x/y
                pair{ 0x8, 384.f }, pair{ 0xc, 448.f }); // bounds width/height
        }
    }

    int32_t healthOverride;
    int32_t triggerFrame;

    EHOOK_ST(th06nc_trigger_health_interrupt, ECL_TIMELINE_RET, 1, { // end of timeline ECL ontick
        Enemy* boss = *BOSS_PTR;

        if (boss && boss->bossTimer.current >= triggerFrame) {
            boss->curHealth = healthOverride;
            self->Disable();
        }

        OG_INS(pCtx->Rip = PopHelper(pCtx));
    });

    void TriggerHealthInterrupt(int32_t threshold, int32_t atBossFrame = 0) {
        th06nc_trigger_health_interrupt.Enable();
        healthOverride = threshold - 1;
        triggerFrame = atBossFrame;
    }

    void LoadANMFile(const char* filename, int32_t anmID, int32_t spriteIndexOffset) {
        LOAD_ANM_FILE(ANM_MANAGER, anmID, filename, spriteIndexOffset);
    }

    // ECL Patching
    __declspec(noinline) void THPatch(ECLHelper& ecl, int32_t stage, th_sections_t section) {
        PostStartWarpAdjustments();

        switch (stage) {
        case 0: { // Stage 1
            auto s1_boss_warp_skip_move = [&](uint32_t spellMove = 0) {
                constexpr uint32_t st1BossTime = 5093;
                constexpr uint32_t st1BossMoveInterp = 0x1744;
                constexpr uint32_t st1BossMoveLimit = 0x1774;
                constexpr uint32_t st1bsNon1MoveLimit = 0x18a0;

                ECLWarp(st1BossTime);
                ECLSkipBossMovement(ecl, st1BossMoveInterp, spellMove);
                ECLHandleMoveLimit(ecl, st1BossMoveLimit);
                ECLHandleMoveLimit(ecl, st1bsNon1MoveLimit);
            };

            switch (section) {
            case TH06_ST1_MID1: { // Midboss
                constexpr uint32_t st1MidbossMoveInterp = 0xb90;

                if (thPracParam.bossSpawnAdjust)
                    ECLSetArgs(ecl, st1MidbossMoveInterp,
                        pair{ 0x4, (float)thPracParam.bossSpawnX },
                        pair{ 0x8, (float)thPracParam.bossSpawnY });

                ECLWarp(midbossTime[stage]);
                break;
            }

            case TH06_ST1_MID2: { // Midspell (NHL)
                constexpr uint32_t st1mbsSpellMoveLimit = 0x140c;
                constexpr uint32_t st1mbsSpellMoveInterp = 0x1448;

                ECLWarp(midbossTime[stage]);
                TriggerHealthInterrupt(500);
                ECLHandleMoveLimit(ecl, st1mbsSpellMoveLimit);
                ECLSkipBossMovement(ecl, st1mbsSpellMoveInterp);
                break;
            }

            case TH06_ST1_BOSS1: // Non 1
                thPracParam.dlg ? ECLWarp(bossDlgTime[stage]) : s1_boss_warp_skip_move();
                break;

            case TH06_ST1_BOSS2: { // Spell 1 (NHL)
                constexpr uint32_t st1bsNon1TimeThreshold = 0x1870;
                constexpr uint32_t st1bsSpell1InitMove = 0x3b84;

                s1_boss_warp_skip_move(st1bsSpell1InitMove);
                ECLSetArgs(ecl, st1bsNon1TimeThreshold, pair{ 0, 0 });
                break;
            }

            case TH06_ST1_BOSS4: { // Spell 2
                constexpr uint32_t st1bsNon2TimeThreshold = 0x2b20;
                constexpr uint32_t st1bsSpell2InitMove = 0x4384;

                ECLSetArgs(ecl, st1bsNon2TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st1bsSpell2InitMove);
                [[fallthrough]];
            }
            case TH06_ST1_BOSS3: { // Non 2
                constexpr uint32_t st1bsNon1FirstDelayedIns = 0x18dc;
                constexpr uint32_t st1bsNon2ItemDrop = 0x2b50;

                s1_boss_warp_skip_move();
                ECLMakeIns(ecl, st1bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 19 }); // call sub 19 (non2)
                ECLDisable(ecl, st1bsNon2ItemDrop);
                break;
            }

            default: break;
            }
            break;
        }

        case 1: { // Stage 2
            constexpr uint32_t st2bsNon2TimeThreshold = 0x20f4;

            auto s2_boss_warp_skip_fadein = [&]() {
                constexpr uint32_t st2BossTime = 5894;
                constexpr uint32_t st2BossFadeIn = 0x184c;
                constexpr uint32_t st2BossMoveLimit = 0x1818;
                constexpr uint32_t st2BossSetPosition = 0x1834;

                ECLWarp(st2BossTime);
                ECLDisable(ecl, st2BossFadeIn);
                ECLHandleMoveLimit(ecl, st2BossMoveLimit);

                if (thPracParam.bossSpawnAdjust)
                    ECLSetArgs(ecl, st2BossSetPosition,
                        pair{ 0x0, (float)thPracParam.bossSpawnX },
                        pair{ 0x4, (float)thPracParam.bossSpawnY });

            };

            auto s2_boss_non2_warp = [&]() {
                constexpr uint32_t st2bsNon1FirstDelayedIns = 0x192c;
                constexpr uint32_t st2bsNon2ItemDrop = 0x2124;

                s2_boss_warp_skip_fadein();
                ECLMakeIns(ecl, st2bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 25 }); // call sub 25 (non2)
                ECLDisable(ecl, st2bsNon2ItemDrop);
            };

            switch (section) {
            case TH06_ST2_MID1: { // Midboss
                constexpr uint32_t st2mbsNonMove = 0x1580;
                constexpr uint32_t st2mbsNonMoveInterp = 0x1598;

                ECLWarp(midbossTime[stage]);

                if (thPracParam.bossSpawnAdjust) {
                    ECLDisable(ecl, st2mbsNonMove);
                    ECLSkipBossMovement(ecl, st2mbsNonMoveInterp);
                }
                break;
            }

            case TH06_ST2_BOSS1: // Non 1
                if (thPracParam.dlg) {
                    ECLWarp(bossDlgTime[stage]);

                } else {
                    constexpr uint32_t st2bsNon1FirstMove = 0x19f4;

                    s2_boss_warp_skip_fadein();
                    if (thPracParam.bossSpawnAdjust)
                        ECLDisable(ecl, st2bsNon1FirstMove);
                }
                break;

            case TH06_ST2_BOSS2: { // Spell 1
                constexpr uint32_t st2bsNon1TimeThreshold = 0x18ec;
                constexpr uint32_t st2bsSpell1ENInitMove = 0x2890;
                constexpr uint32_t st2bsSpell1HLInitMove = 0x2e38;

                s2_boss_warp_skip_fadein();
                ECLSetArgs(ecl, st2bsNon1TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st2bsSpell1ENInitMove);
                ECLSkipBossMovement(ecl, 0, st2bsSpell1HLInitMove);
                break;
            }

            case TH06_ST2_BOSS3: // Non 2
                s2_boss_non2_warp();
                break;

            case TH06_ST2_BOSS4: { // Spell 2
                constexpr uint32_t st2bsSpell2InitMove = 0x32d8;

                s2_boss_non2_warp();
                ECLSetArgs(ecl, st2bsNon2TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st2bsSpell2InitMove);
                break;
            }

            case TH06_ST2_BOSS5: { // Spell 3
                constexpr uint32_t st2bsNon2HealthThreshold = 0x20d4;
                constexpr uint32_t st2bsNon2TimeCallbackSub = 0x2104;
                constexpr uint32_t st2bsNon3DropItems = 0x377c;
                constexpr uint32_t st2bsNon3Particle = 0x3754;
                constexpr uint32_t st2bsNon3DelayedIns1 = 0x37b0;
                constexpr uint32_t st2bsNon3DelayedIns2 = 0x37c0;
                constexpr uint32_t st2bsNon3DelayedIns3 = 0x37d8;
                constexpr uint32_t st2bsSpell3InitMove = 0x3968;

                s2_boss_non2_warp();
                ECLSetArgs(ecl, st2bsNon2HealthThreshold, pair{ 0, 1400 });
                ECLSetArgs(ecl, st2bsNon2TimeCallbackSub, pair{ 0, 39 }); // call sub39
                ECLSetArgs(ecl, st2bsNon2TimeThreshold, pair{ 0, 0 });
                ECLDisable(ecl, st2bsNon3DropItems);
                ECLDisable(ecl, st2bsNon3Particle);
                ECLSetInsTime(ecl, st2bsNon3DelayedIns1, 0);
                ECLSetInsTime(ecl, st2bsNon3DelayedIns2, 0);
                ECLSetInsTime(ecl, st2bsNon3DelayedIns3, 0);
                ECLSkipBossMovement(ecl, 0, st2bsSpell3InitMove);
                break;
            }

            default: break;
            }
            break;
        }

        case 2: { // Stage 3
            constexpr uint32_t st3BossTime = bossDlgTime[2];
            constexpr uint32_t st3bsNon1FirstDelayedIns = 0x23f8;
            constexpr uint32_t st2bsNon3TimeThreshold = 0x3500;

            auto s3_midboss_warp = [&]() {
                constexpr uint32_t st3mbsMoveLimit = 0x10e0;

                ECLWarp(midbossTime[stage]);
                ECLHandleMoveLimit(ecl, st3mbsMoveLimit);
            };

            auto s3_boss_warp_skip_setup = [&](uint32_t spellMove = 0) {
                constexpr uint32_t st3DialogRead = 0x95e8;
                constexpr uint32_t st3DialogWait = 0x95f0;
                constexpr uint32_t st3BossInterupt = 0x95f8;

                ECLWarp(st3BossTime);
                ECLSetInsTime(ecl, st3DialogRead, st3BossTime, true);
                ECLDisable(ecl, st3DialogRead, true);
                ECLSetInsTime(ecl, st3DialogWait, st3BossTime, true);
                ECLDisable(ecl, st3DialogWait, true);
                ECLSetInsTime(ecl, st3BossInterupt, st3BossTime, true);

                constexpr uint32_t st3BossMoveInterp = 0x2258;
                constexpr uint32_t st3BossSub10Call = 0x2274;
                constexpr uint32_t st3BossMoveLimit = 0x228c;
                constexpr uint32_t st3BossBossSet = 0x22a8;
                constexpr uint32_t st3bsNon1MoveLimit = 0x23dc;

                ECLSkipBossMovement(ecl, st3BossMoveInterp, spellMove);
                ECLDisable(ecl, st3BossSub10Call);
                ECLHandleMoveLimit(ecl, st3BossMoveLimit);
                ECLSetInsTime(ecl, st3BossBossSet, 0);
                ECLHandleMoveLimit(ecl, st3bsNon1MoveLimit);
            };

            auto s3_boss_non3_warp = [&]() {
                constexpr uint32_t st3bsNon3ItemDrop = 0x3540;
                constexpr uint32_t st3bsNon3MoveLimit = 0x35ac;

                s3_boss_warp_skip_setup();
                ECLMakeIns(ecl, st3bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 30 }); // call sub 30 (non3)
                ECLDisable(ecl, st3bsNon3ItemDrop);
                ECLHandleMoveLimit(ecl, st3bsNon3MoveLimit);
            };

            switch (section) {
            case TH06_ST3_MID1: { // Midnon
                constexpr uint32_t st3MidbossMoveInterp = 0x106c;

                if (thPracParam.bossSpawnAdjust)
                    ECLSetArgs(ecl, st3MidbossMoveInterp,
                        pair{ 0x4, (float)thPracParam.bossSpawnX },
                        pair{ 0x8, (float)thPracParam.bossSpawnY });

                s3_midboss_warp();
                break;
            }

            case TH06_ST3_MID2: { // Midspell
                constexpr uint32_t st3mbsSub10Call = 0x1088;
                constexpr uint32_t st3mbsSpellENMoveInterp = 0x17f8;
                constexpr uint32_t st3mbsSpellHLMoveInterp = 0x1c90;

                s3_midboss_warp();
                TriggerHealthInterrupt(1300);
                ECLDisable(ecl, st3mbsSub10Call); // makes boss intangible since we skip to the spell while it's executing
                ECLSkipBossMovement(ecl, st3mbsSpellENMoveInterp);
                ECLSkipBossMovement(ecl, st3mbsSpellHLMoveInterp);
                break;
            }

            case TH06_ST3_BOSS1: // Non 1
                thPracParam.dlg ? ECLWarp(st3BossTime) : s3_boss_warp_skip_setup();
                break;

            case TH06_ST3_BOSS2: { // Spell 1
                constexpr uint32_t st3bsNon1TimeThreshold = 0x2360;
                constexpr uint32_t st3bsSpell1InitMove = 0x3d10;

                s3_boss_warp_skip_setup(st3bsSpell1InitMove);
                ECLSetArgs(ecl, st3bsNon1TimeThreshold, pair{ 0, 0 });
                break;
            }

            case TH06_ST3_BOSS4: { // Spell 2 (HL)
                constexpr uint32_t st3bsNon2TimeThreshold = 0x290c;
                constexpr uint32_t st3bsSpell2InitMove = 0x43b0;

                ECLSetArgs(ecl, st3bsNon2TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st3bsSpell2InitMove);
                [[fallthrough]];
            }
            case TH06_ST3_BOSS3: { // Non 2
                constexpr uint32_t st3bsNon2ItemDrop = 0x294c;
                constexpr uint32_t st3bsNon1MoveLimit = 0x29bc;

                s3_boss_warp_skip_setup();
                ECLMakeIns(ecl, st3bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 24 }); // call sub 24 (non2)
                ECLDisable(ecl, st3bsNon2ItemDrop);
                ECLHandleMoveLimit(ecl, st3bsNon1MoveLimit);
                break;
            }

            case TH06_ST3_BOSS5: // Non 3
                s3_boss_non3_warp();
                break;

            case TH06_ST3_BOSS6: { // Spell 3
                constexpr uint32_t st3bsSpell3ENInitMove = 0x4798;
                constexpr uint32_t st3bsSpell3HLInitMove = 0x4d04;

                s3_boss_non3_warp();
                ECLSetArgs(ecl, st2bsNon3TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st3bsSpell3ENInitMove);
                ECLSkipBossMovement(ecl, 0, st3bsSpell3HLInitMove);
                break;
            }

            case TH06_ST3_BOSS7: { // Spell 4 (NHL)
                constexpr uint32_t st3bsNon3HealthThreshold = 0x34d0;
                constexpr uint32_t st3bsNon3TimeCallbackSubN = 0x3510;
                constexpr uint32_t st3bsNon3TimeCallbackSubHL = 0x3520;
                constexpr uint32_t st3bsNon4DropItems = 0x52f4;
                constexpr uint32_t st3bsNon4TimeThreshold = 0x5304;
                constexpr uint32_t st3bsNon4Particle = 0x5364;
                constexpr uint32_t st3bsNon4DelayedIns1 = 0x538c;
                constexpr uint32_t st3bsNon4DelayedIns2 = 0x53a4;
                constexpr uint32_t st3bsSpell4InitMove = 0x54a8;

                s3_boss_non3_warp();
                ECLSetArgs(ecl, st3bsNon3HealthThreshold, pair{ 0, 2000 });
                ECLSetArgs(ecl, st3bsNon3TimeCallbackSubN, pair{ 0, 45 }); // call sub45 (non4)
                ECLSetArgs(ecl, st3bsNon3TimeCallbackSubHL, pair{ 0, 45 }); // call sub45 (non4)
                ECLSetArgs(ecl, st2bsNon3TimeThreshold, pair{ 0, 0 });
                ECLDisable(ecl, st3bsNon4DropItems);
                ECLDisable(ecl, st3bsNon4Particle);
                ECLSetArgs(ecl, st3bsNon4TimeThreshold, pair{ 0, 2100 }); // account for starting spell 60f sooner & time not resetting on cast
                ECLSetInsTime(ecl, st3bsNon4DelayedIns1, 0);
                ECLSetInsTime(ecl, st3bsNon4DelayedIns2, 0);
                ECLSkipBossMovement(ecl, 0, st3bsSpell4InitMove);
                break;
            }

            default: break;
            }
            break;
        }

        case 3: { // Stage 4
            constexpr uint32_t st4bsNon1FirstDelayedIns = 0x2890;
            constexpr uint32_t st4bsNon3FirstDelayedIns = 0x7c4c;

            auto s4_boss_warp_skip_move = [&](uint32_t spellMove = 0) {
                constexpr uint32_t st4BossTime = 10511;
                constexpr uint32_t st4BossMoveInterp = 0x2310;
                constexpr uint32_t st4bsNon1MoveLimit = 0x2420;

                ECLWarp(st4BossTime);
                ECLSkipBossMovement(ecl, st4BossMoveInterp, spellMove);
                ECLHandleMoveLimit(ecl, st4bsNon1MoveLimit);
            };

            auto s4_boss_non3_warp = [&]() {
                constexpr uint32_t st4bsNon3ItemDrop = 0x7a9c;

                s4_boss_warp_skip_move();
                ECLMakeIns(ecl, st4bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 39 }); // call sub 39 (non3)
                ECLDisable(ecl, st4bsNon3ItemDrop);
            };

            auto s4_boss_post_non3_warp = [&](int subNum) {
                s4_boss_non3_warp();

                // trigger non 4/5 via timer threshold to set health to expected sp2/3 amount
                ECLMakeIns(ecl, st4bsNon3FirstDelayedIns, 0, TIMER_CALLBACK, pair{ 0, subNum });
                ECLMakeIns(ecl, st4bsNon3FirstDelayedIns + TIMER_CALLBACK.size, 0, TIMER_THRESHOLD, pair{ 0, 0 });
                ECLMakeIns(ecl, st4bsNon3FirstDelayedIns + TIMER_CALLBACK.size + TIMER_THRESHOLD.size, 1, NOP);
            };

            switch (section) {
            case TH06_ST4_BOOKS: { // Books
                ECLWarp(st4BooksTime - 45);
                break;
            }

            case TH06_ST4_MID1: { // Midboss
                constexpr uint32_t st4mbsMoveLimit = 0x1f0c;
                constexpr uint32_t st4mbsSetPosition = 0x1f68;

                ECLWarp(midbossTime[stage]);
                ECLHandleMoveLimit(ecl, st4mbsMoveLimit);
                if (thPracParam.bossSpawnAdjust)
                    ECLSetArgs(ecl, st4mbsSetPosition, pair{ 0x0, (float)thPracParam.bossSpawnX },
                                                       pair{ 0x4, (float)thPracParam.bossSpawnY });
                break;
            }

            case TH06_ST4_BOSS1: // Non 1
                thPracParam.dlg ? ECLWarp(bossDlgTime[stage]) : s4_boss_warp_skip_move();
                break;

            case TH06_ST4_BOSS2: { // Spell 1
                constexpr uint32_t st4bsSpell1InitMove[] = { 0x82c8, 0x8788, 0x90f0, 0x9648, 0x9b60, 0xa06c, 0xab6c, 0xaea4 };

                s4_boss_warp_skip_move();
                ECLMakeIns(ecl, st4bsNon1FirstDelayedIns, 0, TIMER_THRESHOLD, pair{ 0, 0 });

                for (uint32_t initMove : st4bsSpell1InitMove)
                    ECLSkipBossMovement(ecl, 0, initMove);
                break;
            }

            case TH06_ST4_BOSS3: { // Spell 2
                constexpr uint32_t st4bsSpell2InitMove[] = { 0x82c8, 0x8788, 0x8c8c, 0x90f0, 0x9b60, 0xa06c, 0xa624, 0xab6c, 0xaea4, 0xb208, 0xb5e8, 0xb8fc };
                constexpr uint32_t st4bsNon2FirstDelayedIns = 0x7568;

                ECLMakeIns(ecl, st4bsNon2FirstDelayedIns, 0, TIMER_THRESHOLD, pair{ 0, 0 });
                ECLMakeIns(ecl, st4bsNon2FirstDelayedIns + TIMER_THRESHOLD.size, 1, NOP);

                for (uint32_t initMove : st4bsSpell2InitMove)
                    ECLSkipBossMovement(ecl, 0, initMove);
                [[fallthrough]];
            }
            case TH06_ST4_BOSS4: { // Non 2
                constexpr uint32_t st4bsNon2ItemDrop = 0x6ec4;

                s4_boss_warp_skip_move();
                ECLMakeIns(ecl, st4bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 37 }); // call sub 37 (non2)
                ECLDisable(ecl, st4bsNon2ItemDrop);
                break;
            }

            case TH06_ST4_BOSS5: { // Spell 3
                constexpr uint32_t st4bsSpell3InitMove[] = { 0xbc34, 0xc158, 0xc750, 0xccf4, 0xd10c };
                constexpr uint32_t st4bsNon3DelayedInstrs[] = { 0x7c5c, 0x7c7c, 0x7c9c, 0x7cbc, 0x7cdc };

                s4_boss_non3_warp();
                ECLSetInsTime(ecl, st4bsNon3FirstDelayedIns, 0);
                for (uint32_t delayedIns : st4bsNon3DelayedInstrs)
                    ECLSetInsTime(ecl, delayedIns, 0);

                for (uint32_t initMove : st4bsSpell3InitMove)
                    ECLSkipBossMovement(ecl, 0, initMove);
                break;
            }

            case TH06_ST4_BOSS6: { // Spell 4
                constexpr uint32_t st4bsNon4ItemDrop = 0x7d2c;
                constexpr uint32_t st4bsNon4Particle = 0x7e58;
                constexpr uint32_t st4bsSpell4InitMove[] = { 0xbc34, 0xc158, 0xc750, 0xccf4, 0xd10c };
                constexpr uint32_t st4bsNon4DelayedInstrs[] = { 0x7e80, 0x7e90, 0x7eb0, 0x7ed0, 0x7ef0, 0x7f10 };

                s4_boss_post_non3_warp(40); // non 4
                ECLDisable(ecl, st4bsNon4ItemDrop);
                ECLDisable(ecl, st4bsNon4Particle);
                for (uint32_t delayedIns : st4bsNon4DelayedInstrs)
                    ECLSetInsTime(ecl, delayedIns, 0);

                for (uint32_t initMove : st4bsSpell4InitMove)
                    ECLSkipBossMovement(ecl, 0, initMove);
                break;
            }

            case TH06_ST4_BOSS7: { // Spell 5
                constexpr uint32_t st4bsNon3HealthThresholdHL = 0x7ba8;
                constexpr uint32_t st4bsNon5ItemDrop = 0x7f60;
                constexpr uint32_t st4bsNon5Particle = 0x804c;
                constexpr uint32_t st4bsSpell5InitMove[] = { 0xbc34, 0xc158, 0xc750, 0xccf4, 0xd10c };
                constexpr uint32_t st4bsNon5DelayedInstrs[] = { 0x8074, 0x8084, 0x80a4, 0x80c4, 0x80e4, 0x8104 };

                ECLSetArgs(ecl, st4bsNon3HealthThresholdHL, pair{ 0, 1700 });
                s4_boss_post_non3_warp(41); // non 5

                ECLDisable(ecl, st4bsNon5ItemDrop);
                ECLDisable(ecl, st4bsNon5Particle);
                for (uint32_t delayedIns : st4bsNon5DelayedInstrs)
                    ECLSetInsTime(ecl, delayedIns, 0);

                for (uint32_t initMove : st4bsSpell5InitMove)
                    ECLSkipBossMovement(ecl, 0, initMove);
                break;
            }

            default: break;
            }
            break;
        }

        case 4: { // Stage 5
            constexpr uint32_t st5BossTime = bossDlgTime[4];
            constexpr uint32_t st5bsNon1FirstDelayedIns = 0x24a4;

            auto s5_midboss_warp_skip_move = [&](uint32_t spellMove = 0) {
                constexpr uint32_t st5MidbossDialogRead = 0x7944;
                constexpr uint32_t st5MidbossMoveInterp = 0x1360;
                constexpr uint32_t st5mbsNonMoveLimit = 0x1470;
                constexpr uint32_t st5mbsNonMove = 0x150c;

                ECLWarp(midbossTime[stage]);
                ECLDisable(ecl, st5MidbossDialogRead, true);
                ECLSkipBossMovement(ecl, st5MidbossMoveInterp, spellMove);
                ECLHandleMoveLimit(ecl, st5mbsNonMoveLimit);
                if (thPracParam.bossSpawnAdjust) ECLDisable(ecl, st5mbsNonMove);
            };

            auto s5_boss_warp_skip_move = [&](uint32_t spellMove = 0) {
                constexpr uint32_t st5BossDialogRead = 0x8b1c;
                constexpr uint32_t st5BossMoveInterp = 0x22dc;
                constexpr uint32_t st5bsNon1MoveLimit = 0x23d4;
                constexpr uint32_t st5bsNon1Particle = 0x23f0;

                ECLWarp(st5BossTime);
                ECLDisable(ecl, st5BossDialogRead, true);
                ECLSkipBossMovement(ecl, st5BossMoveInterp, spellMove);
                ECLHandleMoveLimit(ecl, st5bsNon1MoveLimit);
                ECLDisable(ecl, st5bsNon1Particle);
            };

            switch (section) {
            case TH06_ST5_MID1: // Midboss
                thPracParam.dlg ? ECLWarp(midbossTime[stage]) : s5_midboss_warp_skip_move();
                break;

            case TH06_ST5_MID2: { // Midspell
                constexpr uint32_t st5mbsInteractable = 0x1524;
                constexpr uint32_t st5mbsInitMove = 0x1b20;

                s5_midboss_warp_skip_move(st5mbsInitMove);
                ECLSetInsTime(ecl, st5mbsInteractable, 0);
                TriggerHealthInterrupt(710);
                break;
            }

            case TH06_ST5_BOSS1: // Non 1
                thPracParam.dlg ? ECLWarp(st5BossTime) : s5_boss_warp_skip_move();
                break;

            case TH06_ST5_BOSS2: { // Spell 1
                constexpr uint32_t st5bsNon1TimeThreshold = 0x2404;
                constexpr uint32_t st5bsSpell1ENInitMove = 0x50bc;
                constexpr uint32_t st5bsSpell1HLInitMove = 0x5538;

                s5_boss_warp_skip_move(st5bsSpell1ENInitMove);
                ECLSkipBossMovement(ecl, 0, st5bsSpell1HLInitMove);
                ECLMakeIns(ecl, st5bsNon1FirstDelayedIns, 0, BULLET_SOUND, pair{ 0, 22 }); // fix bullet sounds
                ECLSetArgs(ecl, st5bsNon1TimeThreshold, pair{ 0, 0 });
                break;
            }

            case TH06_ST5_BOSS4: { // Spell 2
                constexpr uint32_t st5bsNon2TimeThreshold = 0x3a44;
                constexpr uint32_t st5bsSpell2ENInitMove = 0x59a4;
                constexpr uint32_t st5bsSpell2HLInitMove = 0x5df8;

                ECLSetArgs(ecl, st5bsNon2TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st5bsSpell2ENInitMove);
                ECLSkipBossMovement(ecl, 0, st5bsSpell2HLInitMove);
                [[fallthrough]];
            }
            case TH06_ST5_BOSS3: { // Non 2
                constexpr uint32_t st5bsNon2ItemDrop = 0x3980;
                constexpr uint32_t st5bsNon2MoveLimit = 0x3a14;
                constexpr uint32_t st5bsNon2Particle = 0x3a30;

                s5_boss_warp_skip_move();
                ECLMakeIns(ecl, st5bsNon1FirstDelayedIns, 0, BULLET_SOUND, pair{ 0, 22 }); // fix bullet sounds
                ECLMakeIns(ecl, st5bsNon1FirstDelayedIns + BULLET_SOUND.size, 0, CALL, pair{ 0, 36 }); // call sub 36 (non2)
                ECLDisable(ecl, st5bsNon2ItemDrop);
                ECLHandleMoveLimit(ecl, st5bsNon2MoveLimit);
                ECLDisable(ecl, st5bsNon2Particle);
                break;
            }

            case TH06_ST5_BOSS6: { // Spell 3
                constexpr uint32_t st5bsNon3TimeThreshold = 0x49cc;
                constexpr uint32_t st5bsSpell3InitMove = 0x6568;

                ECLSetArgs(ecl, st5bsNon3TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st5bsSpell3InitMove);
                [[fallthrough]];
            }
            case TH06_ST5_BOSS5: { // Non 3
                constexpr uint32_t st5bsNon3ItemDrop = 0x4908;
                constexpr uint32_t st5bsNon3MoveLimit = 0x499c;
                constexpr uint32_t st5bsNon3Particle = 0x49b8;

                s5_boss_warp_skip_move();
                ECLMakeIns(ecl, st5bsNon1FirstDelayedIns, 0, BULLET_SOUND, pair{ 0, 22 }); // fix bullet sounds
                ECLMakeIns(ecl, st5bsNon1FirstDelayedIns + BULLET_SOUND.size, 0, CALL, pair{ 0, 43 }); // call sub 43 (non3)
                ECLDisable(ecl, st5bsNon3ItemDrop);
                ECLHandleMoveLimit(ecl, st5bsNon3MoveLimit);
                ECLDisable(ecl, st5bsNon3Particle);
                break;
            }

            default: break;
            }
            break;
        }

        case 5: { // Stage 6
            constexpr uint32_t st6bsNon1FirstDelayedIns = 0x1834;

            auto s6_midboss_warp_skip_move = [&](uint32_t spellMove = 0) {
                constexpr uint32_t st6MidbossMoveInterp = 0xa80;
                constexpr uint32_t st6MidbossDialogRead = 0x9584;
                constexpr uint32_t st6mbsNonMoveLimit = 0xb90;
                constexpr uint32_t st6mbsNonMove = 0xdb8;

                ECLWarp(midbossTime[stage]);
                ECLDisable(ecl, st6MidbossDialogRead, true);
                ECLSkipBossMovement(ecl, st6MidbossMoveInterp, spellMove);
                ECLHandleMoveLimit(ecl, st6mbsNonMoveLimit);
                if (thPracParam.bossSpawnAdjust) ECLDisable(ecl, st6mbsNonMove);
            };

            auto s6_boss_warp_skip_move = [&](uint32_t spellMove = 0) {
                constexpr uint32_t st6BossTime = 3098;
                constexpr uint32_t st6BossMoveInterp = 0x1618;
                constexpr uint32_t st6bsNon1MoveLimit = 0x1764;
                constexpr uint32_t st6bsNon1Particle = 0x1780;

                ECLWarp(st6BossTime);
                ECLSkipBossMovement(ecl, st6BossMoveInterp, spellMove);
                ECLHandleMoveLimit(ecl, st6bsNon1MoveLimit);
                ECLDisable(ecl, st6bsNon1Particle);
                LoadANMFile("data/eff06.anm", BACKGROUND, 0x2d3);
            };

            switch (section) {
            case TH06_ST6_MID1: // Midboss
                thPracParam.dlg ? ECLWarp(midbossTime[stage]) : s6_midboss_warp_skip_move();
                break;

            case TH06_ST6_MID2: { // Midspell
                constexpr uint32_t st6mbsPreInteractable = 0xdd0;
                constexpr uint32_t st6mbsInteractable = 0xde0;
                constexpr uint32_t st6mbsInitMove = 0x13dc;

                s6_midboss_warp_skip_move(st6mbsInitMove);
                ECLSetInsTime(ecl, st6mbsPreInteractable, 0);
                ECLSetInsTime(ecl, st6mbsInteractable, 0);
                TriggerHealthInterrupt(750); // lowest (interrupt corrects health)
                break;
            }

            case TH06_ST6_BOSS1: // Non 1
                thPracParam.dlg ? ECLWarp(bossDlgTime[stage]) : s6_boss_warp_skip_move();
                break;

            case TH06_ST6_BOSS2: { // Spell 1
                constexpr uint32_t st6bsNon1TimeThreshold = 0x1794;
                constexpr uint32_t st6bsSpell1NInitMove = 0x3b20;
                constexpr uint32_t st6bsSpell1HLInitMove = 0x3f30;

                s6_boss_warp_skip_move(st6bsSpell1NInitMove);
                ECLSkipBossMovement(ecl, 0, st6bsSpell1HLInitMove);
                ECLSetArgs(ecl, st6bsNon1TimeThreshold, pair{ 0, 0 });
                ECLMakeIns(ecl, st6bsNon1FirstDelayedIns, 0, BULLET_SOUND, pair{ 0, 7 }); // fix bullet sounds
                ECLMakeIns(ecl, st6bsNon1FirstDelayedIns + BULLET_SOUND.size, 10, NOP);
                break;
            }

            case TH06_ST6_BOSS4: { // Spell 2
                constexpr uint32_t st6bsNon2TimeThreshold = 0x1e14;
                constexpr uint32_t st6bsSpell2NInitMove = 0x4388;
                constexpr uint32_t st6bsSpell2HLInitMove = 0x47f8;

                ECLSetArgs(ecl, st6bsNon2TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st6bsSpell2NInitMove);
                ECLSkipBossMovement(ecl, 0, st6bsSpell2HLInitMove);
                [[fallthrough]];
            }
            case TH06_ST6_BOSS3: { // Non 2
                constexpr uint32_t st6bsNon2ItemDrop = 0x1d38;
                constexpr uint32_t st6bsNon2MoveLimit = 0x1de4;
                constexpr uint32_t st6bsNon2Particle = 0x1e00;

                s6_boss_warp_skip_move();
                ECLMakeIns(ecl, st6bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 21 }); // call sub 21 (non2)
                ECLDisable(ecl, st6bsNon2ItemDrop);
                ECLHandleMoveLimit(ecl, st6bsNon2MoveLimit);
                ECLDisable(ecl, st6bsNon2Particle);
                break;
            }

            case TH06_ST6_BOSS6: { // Spell 3
                constexpr uint32_t st6bsNon3TimeThreshold = 0x2bf8;
                constexpr uint32_t st6bsSpell3NInitMove = 0x4d14;
                constexpr uint32_t st6bsSpell3HLInitMove = 0x5188;

                ECLSetArgs(ecl, st6bsNon3TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st6bsSpell3NInitMove);
                ECLSkipBossMovement(ecl, 0, st6bsSpell3HLInitMove);
                [[fallthrough]];
            }
            case TH06_ST6_BOSS5: { // Non 3
                constexpr uint32_t st6bsNon3ItemDrop = 0x2b1c;
                constexpr uint32_t st6bsNon3MoveLimit = 0x2bc8;
                constexpr uint32_t st6bsNon3Particle = 0x2be4;

                s6_boss_warp_skip_move();
                ECLMakeIns(ecl, st6bsNon1FirstDelayedIns, 0, BULLET_SOUND, pair{ 0, 23 }); // fix bullet sounds
                ECLMakeIns(ecl, st6bsNon1FirstDelayedIns + BULLET_SOUND.size, 0, CALL, pair{ 0, 25 }); // call sub 25 (non3)
                ECLDisable(ecl, st6bsNon3ItemDrop);
                ECLHandleMoveLimit(ecl, st6bsNon3MoveLimit);
                ECLDisable(ecl, st6bsNon3Particle);
                break;
            }

            case TH06_ST6_BOSS8: { // Spell 4
                constexpr uint32_t st6bsNon4TimeThreshold = 0x30bc;
                constexpr uint32_t st6bsNon4FirstDelayedIns = 0x3154;
                constexpr uint32_t st6bsSpell4NInitMove = 0x58f8;
                constexpr uint32_t st6bsSpell4HLInitMove = 0x60ec;

                ECLSetArgs(ecl, st6bsNon4TimeThreshold, pair{ 0, 0 });
                ECLMakeIns(ecl, st6bsNon4FirstDelayedIns, 0, BULLET_SOUND, pair{ 0, 25 }); // fix bullet sounds
                ECLMakeIns(ecl, st6bsNon4FirstDelayedIns + BULLET_SOUND.size, 10, NOP);
                ECLSkipBossMovement(ecl, 0, st6bsSpell4NInitMove);
                ECLSkipBossMovement(ecl, 0, st6bsSpell4HLInitMove);
                [[fallthrough]];
            }
            case TH06_ST6_BOSS7: { // Non 4
                constexpr uint32_t st6bsNon4ItemDrop = 0x2fe0;
                constexpr uint32_t st6bsNon4MoveLimit = 0x308c;
                constexpr uint32_t st6bsNon4Particle = 0x30a8;

                s6_boss_warp_skip_move();
                ECLMakeIns(ecl, st6bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 28 }); // call sub 28 (non4)
                ECLDisable(ecl, st6bsNon4ItemDrop);
                ECLHandleMoveLimit(ecl, st6bsNon4MoveLimit);
                ECLDisable(ecl, st6bsNon4Particle);
                break;
            }

            case TH06_ST6_BOSS9: { // Spell 5 (Scarlet Gensokyo)
                constexpr uint32_t st6bsNon1HealthThreshold = 0x17c4;
                constexpr uint32_t st6bsNNon5ItemDrop = 0x6720;
                constexpr uint32_t st6bsNNon5MoveLimit = 0x67b4;
                constexpr uint32_t st6bsNNon5DelayedIns1 = 0x6800;
                constexpr uint32_t st6bsNNon5DelayedIns2 = 0x6810;
                constexpr uint32_t st6bsNNon5DelayedIns3 = 0x6820;
                constexpr uint32_t st6bsNNon5DelayedIns4 = 0x6834;
                constexpr uint32_t st6bsNNon5DelayedIns5 = 0x684c;
                constexpr uint32_t st6bsNSpell5InitMove = 0x69c0;

                constexpr uint32_t st6bsHLNon5ItemDrop = 0x6e24;
                constexpr uint32_t st6bsHLNon5MoveLimit = 0x6eb8;
                constexpr uint32_t st6bsHLNon5DelayedIns1 = 0x6f04;
                constexpr uint32_t st6bsHLNon5DelayedIns2 = 0x6f14;
                constexpr uint32_t st6bsHLNon5DelayedIns3 = 0x6f24;
                constexpr uint32_t st6bsHLNon5DelayedIns4 = 0x6f38;
                constexpr uint32_t st6bsHLNon5DelayedIns5 = 0x6f50;
                constexpr uint32_t st6bsHLSpell5InitMove = 0x70c4;

                s6_boss_warp_skip_move();
                ECLSetArgs(ecl, st6bsNon1HealthThreshold, pair{0, -1});
                ECLMakeIns(ecl, st6bsNon1FirstDelayedIns, 0, BULLET_SOUND, pair{ 0, 25 }); // fix bullet sounds

                if (GAME_MANAGER(difficulty) <= NORMAL) {
                    ECLMakeIns(ecl, st6bsNon1FirstDelayedIns + BULLET_SOUND.size, 0, CALL, pair{ 0, 61 }); // call sub 61 (non5 for N)

                    ECLDisable(ecl, st6bsNNon5ItemDrop);
                    ECLHandleMoveLimit(ecl, st6bsNNon5MoveLimit);
                    ECLSetInsTime(ecl, st6bsNNon5DelayedIns1, 0);
                    ECLSetInsTime(ecl, st6bsNNon5DelayedIns2, 0);
                    ECLSetInsTime(ecl, st6bsNNon5DelayedIns3, 0);
                    ECLSetInsTime(ecl, st6bsNNon5DelayedIns4, 0);
                    ECLSetInsTime(ecl, st6bsNNon5DelayedIns5, 0);
                    ECLSkipBossMovement(ecl, 0, st6bsNSpell5InitMove);

                } else {
                    ECLMakeIns(ecl, st6bsNon1FirstDelayedIns + BULLET_SOUND.size, 0, CALL, pair{ 0, 64 }); // call sub 64 (non5 for HL)

                    ECLDisable(ecl, st6bsHLNon5ItemDrop);
                    ECLHandleMoveLimit(ecl, st6bsHLNon5MoveLimit);
                    ECLSetInsTime(ecl, st6bsHLNon5DelayedIns1, 0);
                    ECLSetInsTime(ecl, st6bsHLNon5DelayedIns2, 0);
                    ECLSetInsTime(ecl, st6bsHLNon5DelayedIns3, 0);
                    ECLSetInsTime(ecl, st6bsHLNon5DelayedIns4, 0);
                    ECLSetInsTime(ecl, st6bsHLNon5DelayedIns5, 0);
                    ECLSkipBossMovement(ecl, 0, st6bsHLSpell5InitMove);
                }
                break;
            }

            default: break;
            }
            break;
        }

        case 6: { // Extra Stage
            constexpr uint32_t st7MidbossFirstSub = 0x1ad4;
            constexpr uint32_t st7bsNon1FirstDelayedIns = 0x360e;
            constexpr uint32_t st7TLBFirstSubCall = 0xd2f2;

            auto ex_midboss_warp_skip_move = [&](uint32_t spellMove) {
                constexpr uint32_t st7MidbossDialogRead = 0x11800;
                constexpr uint32_t st7MidbossMoveInterp = 0x1ab8;
                constexpr uint32_t st7mbsNon1MoveLimit = 0x1bc8;

                ECLWarp(midbossTime[stage]);
                ECLDisable(ecl, st7MidbossDialogRead, true);
                ECLSkipBossMovement(ecl, st7MidbossMoveInterp, spellMove);
                ECLHandleMoveLimit(ecl, st7mbsNon1MoveLimit);
            };

            auto ex_boss_warp_skip_move = [&](uint32_t spellMove = 0) {
                constexpr uint32_t st7BossTime = 8494;
                constexpr uint32_t st7BossMoveInterp = 0x341a;
                constexpr uint32_t st7bsNon1MoveLimit = 0x34f2;

                ECLWarp(st7BossTime);
                ECLSkipBossMovement(ecl, st7BossMoveInterp, spellMove);
                ECLHandleMoveLimit(ecl, st7bsNon1MoveLimit);
                LoadANMFile("data/eff07.anm", BACKGROUND, 0x2d3);
            };

            auto ex_tlb_warp_skip_anim = [&](uint32_t spellMove) {
                constexpr uint32_t st7TLBTime = 8500;
                constexpr uint32_t st7TLBSetPosition = 0xcc96;
                constexpr uint32_t st7TLBInstantEnmCreate = 0xcd0a;

                ECLWarp(st7TLBTime);
                LoadANMFile("data/eff07.anm", BACKGROUND, 0x2d3);
                LoadANMFile("data/frame_stage7_1.anm", STAGE_ILLUST_MAIN, 0x782);
                ECLDisable(ecl, st7TLBInstantEnmCreate);

                if (thPracParam.bossSpawnAdjust) {
                    ECLSetArgs(ecl, st7TLBSetPosition, pair{ 0x0, (float)thPracParam.bossSpawnX }, pair{ 0x4, (float)thPracParam.bossSpawnY });
                    ECLSkipBossMovement(ecl, 0, spellMove);
                }

                uintptr_t difficultyVM = (uintptr_t)&(ZUN_GUI->impl->difficultyVM);
                ANM_VM_SET_SPRITE(ANM_MANAGER, difficultyVM, 0x647);
            };

            auto ex_adjust_times = [&](uint32_t start, uint32_t end, int32_t skipTo, int32_t startDelay = 0) {
                uint32_t curIns = start;
                int32_t timeAcc = startDelay;
                int32_t prevInsTime = 0;
                int32_t curInsTime;
                int16_t curInsSize;

                while (curIns <= end) {
                    ecl.SetPos(curIns);
                    ecl >> curInsTime;
                    ecl.SetPos(curIns + 0x6);
                    ecl >> curInsSize;

                    if (curInsTime < skipTo) {
                        ECLSetInsTime(ecl, curIns, 0);
                        ECLDisable(ecl, curIns);

                    } else {
                        if (prevInsTime)
                            timeAcc += (curInsTime - prevInsTime);

                        ECLSetInsTime(ecl, curIns, timeAcc);
                        prevInsTime = curInsTime;
                    }

                    curIns = curIns + curInsSize;
                }
            };

            switch (section) {
            case TH06_ST7_MID1: { // Midspell 1
                constexpr uint32_t st7mbsSpell1InitMove = 0x210e;
                thPracParam.dlg ? ECLWarp(midbossTime[stage]) : ex_midboss_warp_skip_move(st7mbsSpell1InitMove);
                break;
            }

            case TH06_ST7_MID2: { // Midspell 2
                constexpr uint32_t st7mbsNon2MoveLimit = 0x1d08;
                constexpr uint32_t st7mbsNon2ItemDrop = 0x1d54;
                constexpr uint32_t st7mbsSpell2InitMove = 0x24b0;

                ex_midboss_warp_skip_move(st7mbsSpell2InitMove);
                ECLSetArgs(ecl, st7MidbossFirstSub, pair{ 0, 18 }); // sub 18
                ECLDisable(ecl, st7mbsNon2ItemDrop);
                ECLHandleMoveLimit(ecl, st7mbsNon2MoveLimit);
                break;
            }

            case TH06_ST7_MID3: { // Midspell 3
                constexpr uint32_t st7mbsNon3MoveLimit = 0x1e58;
                constexpr uint32_t st7mbsNon3ItemDrop = 0x1ea4;
                constexpr uint32_t st7mbsSpell3InitMove = 0x2b96;

                ex_midboss_warp_skip_move(st7mbsSpell3InitMove);
                ECLSetArgs(ecl, st7MidbossFirstSub, pair{ 0, 19 }); // sub 19
                ECLDisable(ecl, st7mbsNon3ItemDrop);
                ECLHandleMoveLimit(ecl, st7mbsNon3MoveLimit);
                break;
            }

            case TH06_ST7_END_NS1: // Non 1
                thPracParam.dlg ? ECLWarp(bossDlgTime[stage]) : ex_boss_warp_skip_move();
                break;

            case TH06_ST7_END_S1: { // Spell 1
                constexpr uint32_t st7bsNon1TimeThreshold = 0x3572;
                constexpr uint32_t st7bsSpell1InitMove = 0x38c8;

                ex_boss_warp_skip_move(st7bsSpell1InitMove);
                ECLSetArgs(ecl, st7bsNon1TimeThreshold, pair{ 0, 0 });
                break;
            }

            case TH06_ST7_END_S2: { // Spell 2
                constexpr uint32_t st7bsNon2TimeThreshold = 0x443c;
                constexpr uint32_t st7bsSpell2InitMove = 0x4702;
                constexpr uint32_t st7bsSpell2MoveLimit = 0x4746;

                ECLSetArgs(ecl, st7bsNon2TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st7bsSpell2InitMove);
                ECLHandleMoveLimit(ecl, st7bsSpell2MoveLimit);
                [[fallthrough]];
            }
            case TH06_ST7_END_NS2: { // Non 2
                constexpr uint32_t st7bsNon2ItemDrop = 0x44e8;
                constexpr uint32_t st7bsNon2MoveLimit = 0x43bc;

                ex_boss_warp_skip_move();
                ECLMakeIns(ecl, st7bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 43 }); // call sub 43 (non2)
                ECLDisable(ecl, st7bsNon2ItemDrop);
                ECLHandleMoveLimit(ecl, st7bsNon2MoveLimit);
                break;
            }

            case TH06_ST7_END_S3: { // Spell 3
                constexpr uint32_t st7bsNon3TimeThreshold = 0x4fba;
                constexpr uint32_t st7bsSpell3InitMove = 0x5280;
                constexpr uint32_t st7bsSpell3StartMove = 0x5328;

                ECLSetArgs(ecl, st7bsNon3TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st7bsSpell3InitMove);
                ECLSkipBossMovement(ecl, 0, st7bsSpell3StartMove);
                [[fallthrough]];
            }
            case TH06_ST7_END_NS3: { // Non 3
                constexpr uint32_t st7bsNon3ItemDrop = 0x5066;
                constexpr uint32_t st7bsNon3MoveLimit = 0x4f3a;

                ex_boss_warp_skip_move();
                ECLMakeIns(ecl, st7bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 48 }); // call sub 48 (non3)
                ECLDisable(ecl, st7bsNon3ItemDrop);
                ECLHandleMoveLimit(ecl, st7bsNon3MoveLimit);
                break;
            }

            case TH06_ST7_END_S4: { // Spell 4
                constexpr uint32_t st7bsNon4TimeThreshold = 0x5d90;
                constexpr uint32_t st7bsSpell4InitMove = 0x6056;

                ECLSetArgs(ecl, st7bsNon4TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st7bsSpell4InitMove);
                [[fallthrough]];
            }
            case TH06_ST7_END_NS4: { // Non 4
                constexpr uint32_t st7bsNon4ItemDrop = 0x5e3c;
                constexpr uint32_t st7bsNon4MoveLimit = 0x5d10;

                ex_boss_warp_skip_move();
                ECLMakeIns(ecl, st7bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 55 }); // call sub 55 (non4)
                ECLDisable(ecl, st7bsNon4ItemDrop);
                ECLHandleMoveLimit(ecl, st7bsNon4MoveLimit);
                break;
            }

            case TH06_ST7_END_S5: { // Spell 5
                constexpr uint32_t st7bsNon5TimeThreshold = 0x67d2;
                constexpr uint32_t st7bsSpell5InitMove = 0x6a98;
                constexpr uint32_t st7bsSpell5MoveLimit = 0x6ac4;
                constexpr uint32_t st7bsSpell5InitMove2 = 0x6ae0;

                ECLSetArgs(ecl, st7bsNon5TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st7bsSpell5InitMove);
                ECLHandleMoveLimit(ecl, st7bsSpell5MoveLimit);
                ECLSkipBossMovement(ecl, 0, st7bsSpell5InitMove2);
                [[fallthrough]];
            }
            case TH06_ST7_END_NS5: { // Non 5
                constexpr uint32_t st7bsNon5ItemDrop = 0x687e;
                constexpr uint32_t st7bsNon5MoveLimit = 0x6752;

                ex_boss_warp_skip_move();
                ECLMakeIns(ecl, st7bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 61 }); // call sub 61 (non5)
                ECLDisable(ecl, st7bsNon5ItemDrop);
                ECLHandleMoveLimit(ecl, st7bsNon5MoveLimit);
                break;
            }

            case TH06_ST7_END_S6: { // Spell 6
                constexpr uint32_t st7bsNon6TimeThreshold = 0x6fb8;
                constexpr uint32_t st7bsSpell6InitMove = 0x727e;

                ECLSetArgs(ecl, st7bsNon6TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st7bsSpell6InitMove);
                [[fallthrough]];
            }
            case TH06_ST7_END_NS6: { // Non 6
                constexpr uint32_t st7bsNon6ItemDrop = 0x7064;
                constexpr uint32_t st7bsNon6MoveLimit = 0x6f38;

                ex_boss_warp_skip_move();
                ECLMakeIns(ecl, st7bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 65 }); // call sub 65 (non6)
                ECLDisable(ecl, st7bsNon6ItemDrop);
                ECLHandleMoveLimit(ecl, st7bsNon6MoveLimit);
                break;
            }

            case TH06_ST7_END_S7: { // Spell 7
                constexpr uint32_t st7bsNon7TimeThreshold = 0x7db2;
                constexpr uint32_t st7bsSpell7InitMove = 0x8078;

                ECLSetArgs(ecl, st7bsNon7TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st7bsSpell7InitMove);
                [[fallthrough]];
            }
            case TH06_ST7_END_NS7: { // Non 7
                constexpr uint32_t st7bsNon7ItemDrop = 0x7e5e;
                constexpr uint32_t st7bsNon7MoveLimit = 0x7d32;

                ex_boss_warp_skip_move();
                ECLMakeIns(ecl, st7bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 71 }); // call sub 71 (non7)
                ECLDisable(ecl, st7bsNon7ItemDrop);
                ECLHandleMoveLimit(ecl, st7bsNon7MoveLimit);
                break;
            }

            case TH06_ST7_END_S8: { // Spell 8
                constexpr uint32_t st7bsNon8TimeThreshold = 0x8a7c;
                constexpr uint32_t st7bsSpell8InitMove = 0x8d42;

                ECLSetArgs(ecl, st7bsNon8TimeThreshold, pair{ 0, 0 });
                ECLSkipBossMovement(ecl, 0, st7bsSpell8InitMove);
                [[fallthrough]];
            }
            case TH06_ST7_END_NS8: { // Non 8
                constexpr uint32_t st7bsNon8ItemDrop = 0x8b28;
                constexpr uint32_t st7bsNon8MoveLimit = 0x89fc;

                ex_boss_warp_skip_move();
                ECLMakeIns(ecl, st7bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 76 }); // call sub 76 (non8)
                ECLDisable(ecl, st7bsNon8ItemDrop);
                ECLHandleMoveLimit(ecl, st7bsNon8MoveLimit);
                break;
            }

            case TH06_ST7_END_S9: { // Spell 9 (Timeout)
                constexpr uint32_t st7bsNon9MoveLimit = 0x996a;
                constexpr uint32_t st7bsNon9ItemDrop = 0x9a96;
                constexpr uint32_t st7bsNon9TimeThreshold = 0x99ea;
                constexpr uint32_t st7bsTimeoutTimeThreshold = 0x9c64;
                constexpr uint32_t st7bsTimeoutInitMove = 0x9c84;
                constexpr uint32_t st7bsTimeoutStart = 0x9d50;
                constexpr uint32_t st7bsTimeoutEnd = 0x9f90;

                ex_boss_warp_skip_move(st7bsTimeoutInitMove);
                ECLMakeIns(ecl, st7bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 81 }); // call sub 81 (non9)
                ECLHandleMoveLimit(ecl, st7bsNon9MoveLimit);
                ECLDisable(ecl, st7bsNon9ItemDrop);
                ECLSetArgs(ecl, st7bsNon9TimeThreshold, pair{ 0, 0 });

                switch (thPracParam.phase) {
                case 1:
                    ex_adjust_times(st7bsTimeoutStart, st7bsTimeoutEnd, 1856, 45);
                    ECLSetArgs(ecl, st7bsTimeoutTimeThreshold, pair{ 0, 5160 - 1856 + 45 });
                    break;

                case 2:
                    ex_adjust_times(st7bsTimeoutStart, st7bsTimeoutEnd, 4416, 45);
                    ECLSetArgs(ecl, st7bsTimeoutTimeThreshold, pair{ 0, 5160 - 4416 + 45 });
                    break;
                }
                break;
            }

            case TH06_ST7_END_S10: { // Spell 10 (QED)
                constexpr uint32_t st7bsNon10MoveLimit = 0xc470;
                constexpr uint32_t st7bsNon10ItemDrop = 0xc58c;
                constexpr uint32_t st7bsNon10TimeThreshold = 0xc4f0;
                constexpr uint32_t st7bsSpell10InitMove = 0xc81a;

                ex_boss_warp_skip_move(st7bsSpell10InitMove);
                ECLMakeIns(ecl, st7bsNon1FirstDelayedIns, 0, CALL, pair{ 0, 91 }); // call sub 91 (non10)
                ECLHandleMoveLimit(ecl, st7bsNon10MoveLimit);
                ECLDisable(ecl, st7bsNon10ItemDrop);
                ECLSetArgs(ecl, st7bsNon10TimeThreshold, pair{ 0, 0 });

                // for rage phase warp, cf. th06nc_qed_phase_warp
                // (yes, QED is mostly hardcoded lol)

                if (thPracParam.phase == 1) {
                    constexpr uint32_t st7bsSpell10ParticleLoop = 0xc8aa;
                    ECLDisable(ecl, st7bsSpell10ParticleLoop);
                    TriggerHealthInterrupt(1800, 3); // (6000f * 30%)
                }
                break;
            }

            case TH06NC_TLB1: {
                constexpr uint32_t st7TLBDlgTime = 8497;
                constexpr uint32_t st7TLB1NonMoveLimit = 0xd1d6;
                constexpr uint32_t st7TLB1NonMoveLimit2 = 0xd46c;
                constexpr uint32_t st7TLB1InitMove = 0xd450;
                constexpr uint32_t st7TLB1SetWingLength = 0xd54c;

                if (thPracParam.dlg) {
                    ECLWarp(st7TLBDlgTime);
                    LoadANMFile("data/eff07.anm", BACKGROUND, 0x2d3);
                }
                else {
                    ex_tlb_warp_skip_anim(st7TLB1InitMove);
                    ECLHandleMoveLimit(ecl, st7TLB1NonMoveLimit);
                    ECLHandleMoveLimit(ecl, st7TLB1NonMoveLimit2);
                }

                if (thPracParam.phase)
                    ECLSetArgs(ecl, st7TLB1SetWingLength, pair{ 0x4, 140 });
                break;
            }

            case TH06NC_TLB2: {
                constexpr uint32_t st7TLB2NonMoveLimit = 0xdce4;
                constexpr uint32_t st7TLB2NonInitMove = 0xdd00;
                constexpr uint32_t st7TLB2NonFirstDelayedIns = 0xde1c;
                constexpr uint32_t st7TLB2SetAimedBubbleDelay = 0xe062;

                ex_tlb_warp_skip_anim(st7TLB2NonInitMove);
                ECLHandleMoveLimit(ecl, st7TLB2NonMoveLimit);
                ECLSetArgs(ecl, st7TLBFirstSubCall, pair{ 0, 106 }); // sub 106 (TLB2 fake non)
                ECLMakeIns(ecl, st7TLB2NonFirstDelayedIns, 0, CALL, pair{ 0, 107 }); // sub 107 (TLB2 start)

                if (thPracParam.phase)
                    ECLSetArgs(ecl, st7TLB2SetAimedBubbleDelay, pair{ 0x4, 100 });
                break;
            }

            case TH06NC_TLB3: {
                constexpr uint32_t st7TLB3NonMoveLimit = 0xe7ba;
                constexpr uint32_t st7TLB3NonInitMove = 0xe7d6;
                constexpr uint32_t st7TLB3NonFirstDelayedIns = 0xe8f2;

                ex_tlb_warp_skip_anim(st7TLB3NonInitMove);
                ECLHandleMoveLimit(ecl, st7TLB3NonMoveLimit);
                ECLSetArgs(ecl, st7TLBFirstSubCall, pair{ 0, 112 }); // sub 112 (TLB3 fake non)
                ECLMakeIns(ecl, st7TLB3NonFirstDelayedIns, 0, CALL, pair{ 0, 113 }); // sub 113 (TLB3 start)

                if (thPracParam.phase) {
                    // like QED, some of this spell is hardcoded (cf. th06nc_danmaku_heart_phase_warp)
                    // the very first wave behaves differently and has higher post-wave delay, so we skip it
                    constexpr uint32_t st7TLB3FirstWave1 = 0xeb40;
                    constexpr uint32_t st7TLB3FirstWave2 = 0xeb64;
                    constexpr uint32_t st7TLB3LoopStart = 0xeb88;
                    constexpr uint32_t st7TLB3LoopParticles = 0xebc4;
                    constexpr uint32_t st7TLB3LoopDelay = 0xed08;
                    constexpr uint32_t st7TLB3LoopEnd = 0xed20;

                    ex_adjust_times(st7TLB3LoopStart, st7TLB3LoopEnd, 600, 2);
                    ECLDisable(ecl, st7TLB3FirstWave1);
                    ECLDisable(ecl, st7TLB3FirstWave2);
                    ECLSetArgs(ecl, st7TLB3LoopParticles, pair{ 0, 2 });
                    ECLSetArgs(ecl, st7TLB3LoopDelay, pair{ 0, 4 });
                    ECLSetArgs(ecl, st7TLB3LoopEnd, pair{ 0, 2 });
                }
                break;
            }

            default: break;
            }
            break;
        }

        default: break;
        }
    }

    ImVec2 GetWindowSize() {
        float windowWidth = (float)GetMemContent<int32_t>(WINDOW_WIDTH);
        float windowHeight = (float)GetMemContent<int32_t>(WINDOW_HEIGHT);
        return { windowWidth, windowHeight };
    }

    float GetWindowScale() {
        return 1.15f * GetWindowSize().x / 1280.f;
    }

    HOOKSET_DEFINE(THMainHooks)

    // Prac Menu UX
    EHOOK_DY(th06nc_skip_prac_mode, MENU_SET_PRAC_STATE, 6, { // subshot select confirm input, writing next state
        if (MAIN_MENU(inPractice)) {
            MAIN_MENU(curState) = (uint32_t)MENU_STATE_START_GAME;
            pCtx->Rdx = (uintptr_t)-1; // prevent triggering unwanted interrupts (ty to zero318 for insight)
            THGuiPrac::singleton().OpenMenu();
            return;
        }

        OG_INS(MAIN_MENU(curState) = (uint32_t)pCtx->Rdx);
    })

    EHOOK_DY(th06nc_skip_prac_mode_2, MENU_SET_PRAC_STATE_2, 5, { // after setting -1 interrupts
        if (pCtx->Rdx == (uintptr_t)-1) pCtx->Rdx = MENU_STATE_START_GAME;
    })

    EHOOK_DY(th06nc_cancel_prac, MENU_CANCEL_CONFIRM_STATE, 6, { // start prompt back input, writing next state
        if (MAIN_MENU(inPractice)) {
            pCtx->Rip = MENU_SET_SUBSHOT_SEL_STATE; // pretend we just exited mode selection
            THGuiPrac::singleton().CloseMenu();
            return;
        }

        OG_INS(MAIN_MENU(curState) = (uint32_t)pCtx->Rax);
    })

    EHOOK_DY(th06nc_confirm_prac, MENU_SET_CONFIRMED_STATE, 10, { // start prompt confirm input
        if (MAIN_MENU(inPractice)) {
            THGuiPrac::singleton().ConfirmMenu();
            STAGE_NUM() = (uint32_t)thPracParam.stage;
            SUPERVISOR(curMode) = (uint8_t)thPracParam.gameMode;
        }

        OG_INS(MAIN_MENU(curState) = MENU_STATE_POST_START);
    })

    EHOOK_DY(th06nc_setup_prac_screen, MENU_LOAD_DIFF_CHECK, 5, { // first check of difficulty upon returning to prac menu
        if (MAIN_MENU(inPractice))
            THGuiPrac::singleton().RestoreDifficulty();

        OG_INS(pCtx->Rcx = MENU_LOAD_DIFF_CHECK_ECX);
    })

    // Core Hooks
    EHOOK_DY(th06nc_update, POST_ON_TICK, 1, { // end of run_all_on_tick
        GuiUpdate();
        OG_INS(pCtx->Rip = PopHelper(pCtx));
    })

    EHOOK_DY(th06nc_render, POST_RENDER_FINISH, 2, { // after post-processing / top-layer ANM render
        GameGuiRender(IMPL_WIN32_DX11);

        if (gameVersion == VER_1_08)
             OG_INS(pCtx->Rsi = 0);
        else OG_INS(pCtx->Rdi = 0);
    })

    EHOOK_DY(th06nc_title_screen_transition, MENU_POST_SET_TITLE_STATE, 3, { // transition to title screen (main menu state 3)
        thPracParam.Reset();
        THGuiPrac::singleton().ClosePracticeScreen();
        OG_INS(*(int32_t*)(pCtx->Rsi + 0x30) = 0);
    })

    EHOOK_DY(th06nc_resolution_change, POST_DIMENSION_CHANGE, 1, { // window dimensions have changed
        ImGui_ImplDX11_InvalidateDeviceObjects();
        Gui::Rescale(16.0f, GetWindowScale());
        ImGui_ImplDX11_CreateDeviceObjects();

        ImGui::GetIO().DisplaySize = GetWindowSize();
        THGuiPrac::singleton().RefreshLocale();
        THOverlay::singleton().RefreshLocale();
        THTracker::singleton().RefreshLocale();
        THAdvOptWnd::singleton().RefreshLocale();

        OG_INS(pCtx->Rip = PopHelper(pCtx));
    })
    HOOKSET_ENDDEF()


    HOOKSET_DEFINE(THPatchHooks) // On Prac (Re)Start
    EHOOK_DY(th06nc_patch_main, GAME_MANAGER_REGISTERED, 1, { // end of GameManager::on_registration
        OG_INS(pCtx->Rip = PopHelper(pCtx));
        if (thPracParam.mode != 1) return;

        int32_t section = thPracParam.section;
        startBGM = *(int32_t*)BGM_ADDR;

        GAME_MANAGER(curPower) = thPracParam.power;
        GAME_MANAGER(actualScore) = GAME_MANAGER(visualScore) = thPracParam.score;
        GAME_MANAGER(stageGraze) = GAME_MANAGER(totalGraze) = thPracParam.graze;
        GAME_MANAGER(stagePointItems) = GAME_MANAGER(totalPointItems) = thPracParam.point;
        GAME_MANAGER(livesRemaining) = thPracParam.life;
        GAME_MANAGER(bombsRemaining) = thPracParam.bomb;
        GAME_MANAGER(rank) = thPracParam.rank;
        GAME_MANAGER(spellPracSpellNum) = 0; // cf. th06nc_bg_fastforward

        if (thPracParam.guaranteeTLB || (section >= TH06NC_TLB1 && section <= TH06NC_TLB3))
            GAME_MANAGER(spellCapsForTLB) = 6;

        if (GAME_MANAGER(difficulty) != EXTRA) { // avoid triggering score extends
            if (thPracParam.score >= 60000000) GAME_MANAGER(scoreExtends) = 4;
            else if (thPracParam.score >= 40000000) GAME_MANAGER(scoreExtends) = 3;
            else if (thPracParam.score >= 20000000) GAME_MANAGER(scoreExtends) = 2;
            else if (thPracParam.score >= 10000000) GAME_MANAGER(scoreExtends) = 1;
        }

        if (section) THSectionPatch();
        else if(int32_t frame = thPracParam.frame) {
            if (frame > 60) PostStartWarpAdjustments();
            ECLWarp(frame);
        }
    })

    EHOOK_DY(th06nc_patchouli_fakeshot, ECL_RETRIEVE_SHOT_ID, 6, { // retrieving shottype ID in ECL
        if (thPracParam.mode && thPracParam.fakeType)
            *(int32_t*)ECL_PLAYER_SHOT = thPracParam.fakeType - 1;
        else
            OG_INS(*(int32_t*)ECL_PLAYER_SHOT = (int32_t)pCtx->Rcx);
    })

    EHOOK_DY(th06nc_patchouli_fakeshot_2, FUNCSET_PATCHY_GET_LAST3, 4, {  // retrieving patchy's last 3 spells
        if (thPracParam.mode && thPracParam.fakeType) {
            uintptr_t patchyLastSpellsEntry = PATCHY_LAST_SPELLS_TABLE + (thPracParam.fakeType - 1) * 0xc;

            *(int32_t*)(pCtx->R8 + 0x4c) = GetMemContent<int32_t>(patchyLastSpellsEntry);
            *(int32_t*)(pCtx->R8 + 0x50) = GetMemContent<int32_t>(patchyLastSpellsEntry + 0x4);
            *(int32_t*)(pCtx->R8 + 0x54) = GetMemContent<int32_t>(patchyLastSpellsEntry + 0x8);
        }
        else OG_INS(*(int32_t*)(pCtx->R8 + 0x54) = (int32_t)pCtx->Rax);
    })

    EHOOK_DY(th06nc_qed_phase_warp, FUNCSET_QED_GET_HEALTH, 7, { // QED retrieving boss health (or 0 if timer is under 2min)
        const Enemy* flandre = (Enemy*)pCtx->Rcx;

        if (thPracParam.mode && thPracParam.section == TH06_ST7_END_S10 && thPracParam.phase == 2) pCtx->Rax = 0;
        else OG_INS(pCtx->Rax = flandre->bossTimer.current < 7200 ? flandre->curHealth : 0);
    })

    EHOOK_DY(th06nc_danmaku_heart_phase_warp, FUNCSET_DH_GET_HEALTH, 8, { // DH retrieving boss health (or 0 if timer is under 2min) (yes these 2 spells work the exact same way)
        const Enemy* flandre = (Enemy*)pCtx->Rcx;

        if (thPracParam.mode && thPracParam.section == TH06NC_TLB3 && thPracParam.phase) pCtx->Rax = 0;
        else OG_INS(pCtx->R8 = flandre->bossTimer.current < 7200 ? flandre->curHealth : 0);
    })

    EHOOK_DY(th06nc_bg_fastforward, GAME_MGR_REG_BG_FF_CHECK, 2, { // spell prac check for fast-forwarding stage background
        if (thPracParam.mode && (thPracParam.section || thPracParam.frame)) {
            pCtx->Rip = GAME_MGR_REG_BG_FF_CHECK_PASS; // trigger fastforward (cf. below hook)
            return;
        }

        OG_INS(pCtx->Rip = GAME_MANAGER(inSpellPrac) ? GAME_MGR_REG_BG_FF_CHECK_PASS
                                                     : GAME_MGR_REG_BG_FF_CHECK_FAIL);
    })

    EHOOK_DY(th06nc_bg_fastforward_2, BG_FASTFORWARD_FRAME_TEST, 2, { // testing target stage frame before performing fast-forward
        if (!GAME_MANAGER(inSpellPrac)) { // i.e. triggered above
            auto section = thPracParam.section;
            auto stage = thPracParam.stage;
            uint32_t targetFrame = 0;

            if (section) {
                if (section > 10000) // stage section
                    targetFrame = stageWarps[stage][section - 10001];

                else // boss warp
                    targetFrame = (th_sections_bgm[section] ? bossDlgTime : midbossTime)[stage];

            } else { // frame warping
                auto frame = thPracParam.frame;
                if (frame) targetFrame = frame;
            }

            // counteract timeline / stage background desync
            // for stages with no post-mid sync section
            switch (stage) {
            case 2:
                if (targetFrame > midbossTime[2]) targetFrame += 2038;
                break;

            case 5:
                if (targetFrame >= bossDlgTime[5] && !thPracParam.dlg)
                    targetFrame += 1480;
                else if (targetFrame > midbossTime[5])
                    targetFrame += 1360;
                else if (section == TH06_ST6_MID2)
                    targetFrame += 700;
                else if (targetFrame == midbossTime[5] && !thPracParam.dlg)
                    targetFrame += 300;

                break;

            default: break;
            }

            pCtx->Rsi = targetFrame;
        }

        OG_INS(pCtx->EFlags &= ~(EFLAGS::ZF | EFLAGS::SF));
    })

    EHOOK_DY(th06nc_stage_bgm, GAME_MGR_REG_BGM_PICK, 3, { // stage start bgm pick (0x80 = boss, set by spell prac)
        if (thPracParam.mode) {
            int32_t section = thPracParam.section;

            if (section && section < 10000 && !thPracParam.dlg) {
                uint8_t bgmID = th_sections_bgm[section];

                if (bgmID == 2) {
                    pCtx->Rdx += 0x100; // flan TLB theme
                    return;

                } else if (bgmID) {
                    pCtx->Rdx += 0x80;
                    return;
                }

            } else if ((uint32_t)thPracParam.frame > bossDlgTime[thPracParam.stage]) {
                pCtx->Rdx += 0x80;
                return;
            }
        }

        if (gameVersion == VER_1_08)
             OG_INS(pCtx->Rdx += pCtx->Rbp);
        else OG_INS(pCtx->Rdx += pCtx->R15);
    })

    EHOOK_DY(th06nc_bgm_title, BGM_NAME_GET_TRANSLATIONS, 7, { // after setting BGM name translation key
        OG_INS(pCtx->R13 = *(uintptr_t*)LOCLIZATION_RELATED_PTR);
        if (!thPracParam.mode) return;
        int32_t section = thPracParam.section;

        if (section && section < 10000 && !thPracParam.dlg) {
            if (section >= TH06NC_TLB1)
                pCtx->Rax = 0x100;
            else if (th_sections_bgm[section])
                pCtx->Rax = 0x80;

        } else if ((uint32_t)thPracParam.frame > bossDlgTime[thPracParam.stage]) {
            pCtx->Rax = 0x80;
        }
    })

    EHOOK_DY(th06nc_bgm_title_2, BGM_NAME_LOAD, 8, { // before call to load BGM name ascii
        bool isTLBDialogueWarp = thPracParam.section == TH06NC_TLB1 && thPracParam.dlg;
        bool isBGMKeptRestart = *THOverlay::singleton().mElBgm && THOverlay::ShouldKeepBGM();

        if (isTLBDialogueWarp || isBGMKeptRestart)
            pCtx->Rip = self->addr + 0xd; // dont load it

        OG_INS(*(uint32_t*)(pCtx->Rsp + 0x20) = 0x10101);
    })

    // fix extra prac using wrong/invalid registers for high scores
    // we use unused spell prac registers for Spell #1 high scores on unreachable difficulties (easy/normal, hard-only spell)
    // v108 forced me to dumb this logic down considerably :c
    EHOOK_DY(th06nc_practice_high_score_read, PRAC_HIGH_SCORE_READ, 7, { // initializing high score for this practice mode stage/diff/shot/char
        if (GAME_MANAGER(stage) == 6) { // game later adds 1 to this for reasons unknown
            uint32_t offset = GAME_MANAGER->GetShotID() * 2 + GAME_MANAGER(mode);
            uint64_t* addr = (uint64_t*)&SPELL_DATA(0).spellPracHighScores + offset;
            GAME_MANAGER(highScore) = *addr;
            return;
        }

        uint64_t highScore = (gameVersion == VER_1_08) ? pCtx->Rax : pCtx->Rcx;
        OG_INS(GAME_MANAGER(highScore) = highScore);
    })

    EHOOK_DY(th06nc_practice_high_score_write, PRAC_HIGH_SCORE_WRITE, 4, { // retrieving practice high score register on run end
        if (GAME_MANAGER(stage) == 7) {
            uint32_t offset = GAME_MANAGER->GetShotID() * 2 + GAME_MANAGER(mode);
            uintptr_t addr = (uintptr_t)&SPELL_DATA(0).spellPracHighScores + offset * 0x8;

            if (gameVersion == VER_1_08)
                 OG_INS(pCtx->Rdi = addr - 0xc);
            else OG_INS(pCtx->Rbx = addr - 0x38);
            pCtx->Rax = 0;
            return;
        }

        OG_INS(pCtx->Rax = pCtx->Rcx * 3);
    })

    EHOOK_DY(th06nc_practice_extend_history_1, SPELL_ATTEMPT_CNT_INCR, 4, { // instead of 9999-capped all-shot 16bit registers, we use uncapped shot-separated 32bit free ones
        SavefileSpellData* spellData = (SavefileSpellData*)(gameVersion == VER_1_08 ? pCtx->Rbx : pCtx->Rsi);

        if (GAME_MANAGER(inPracticeMode) && THAdvOptWnd::singleton().splitPracHistory) {
            DIFFICULTY cacheDiff = (GAME_MANAGER(difficulty) == EXTRA) ? EASY : EXTRA; // select difficulty spell doesn't exist in
            uint32_t& attempts = spellData->spellPracAttempts[cacheDiff][GAME_MANAGER->GetShotID()];
            if (attempts < UINT32_MAX) ++attempts;

            pCtx->Rax = pCtx->Rcx; // skip increment
            return;
        }

        OG_INS(pCtx->Rax = spellData->attemptCount);
    })

    EHOOK_DY(th06nc_practice_extend_history_2, SPELL_CAPTURE_CNT_INCR, 9, { // same as above but for caps
        SavefileSpellData* spellData = &SPELL_DATA(pCtx->R8);

        if (GAME_MANAGER(inPracticeMode) && THAdvOptWnd::singleton().splitPracHistory) {
            DIFFICULTY cacheDiff = (GAME_MANAGER(difficulty) == EXTRA) ? EASY : EXTRA; // select difficulty spell doesn't exist in
            uint32_t& captures = spellData->spellPracCaptures[cacheDiff][GAME_MANAGER->GetShotID()];
            if (captures < UINT32_MAX) ++captures;

            pCtx->Rax = 9999; // skip increment
            return;
        }

        OG_INS(pCtx->Rax = spellData->captureCount);
    })

    EHOOK_DY(th06nc_fix_boss_interrupt_crash, BOSS_INTERRUPT_SET, 6, { // fix crash when setting boss interrupt with no boss present (possible with Frame warping)
        if (pCtx->Rcx)
            OG_INS(*(uint32_t*)(pCtx->Rcx + 0xf70) = (uint32_t)pCtx->Rax);
    })

    EHOOK_DY(th06nc_challenge_guarantee_tlb, TLB_CHALLENGE_MODE_CHECK, 2, {
        if (thPracParam.mode && thPracParam.guaranteeTLB)
            pCtx->Rip = TLB_CHALLENGE_MODE_CHECK_PASS;

        OG_INS(if (GAME_MANAGER(mode) == 0) pCtx->Rip = TLB_CHALLENGE_MODE_CHECK_PASS);
    })
    HOOKSET_ENDDEF()


    /*HOOKSET_DEFINE(THReplayHooks) // Practice Mode Replays (lotta hooks, we're changing how the menus work!)
    EHOOK_DY(th06nc_practice_game_over, PRAC_GAME_OVER_SET_STATE, 10, { // setting state to go back to main menu on prac game over
        GAME_MANAGER->spellPracEndFlag = true;
        if (!*THOverlay::singleton().mElBgm) BGM_PAUSE(*(int32_t*)BGM_ADDR, 0); // consistency's sake
    })
    EHOOK_DY(th06nc_practice_end, SET_RETURN_TO_MENU_STATE, 10, { // idem but for prac end (stage end)
        if (GAME_MANAGER->inPracticeMode) { // note: this hook also triggers on Extra stage end
            GAME_MANAGER->spellPracEndFlag = true;
            ASCII_MANAGER->spellPracEndWin = true;
        }
        else OG_INS(SUPERVISOR->curState = RUN_END_NO_ENDING);
    })

    EHOOK_DY(th06nc_replay_practice_stage_end, SET_STG_TRANSITION_STATE, 10, {  // practice mode replay end leads to title screen/spell prac instead of replay menu on stages 1-5
        if (GAME_MANAGER->inReplay && !GetMemContent((uintptr_t)ZUN_GUI + 0x68, 0x70, 0x40 + 0x8 * GAME_MANAGER->stage)) // check if no replay entry for next stage
            SUPERVISOR->curState = REPLAY_MENU_EXIT;
        else
            OG_INS(SUPERVISOR->curState = STAGE_TRANSITION);
    })

    EHOOK_DY(th06nc_prac_end_restart_bgm, SPELL_PRAC_KEEP_BGM_FLAG, 7, { // setting flag to not restart bgm (note: in retrospect i could've just used this for elbgm...)
        bool isBGMKeptRestart = *THOverlay::singleton().mElBgm && THOverlay::ShouldKeepBGM();

        if (!GAME_MANAGER->inPracticeMode || isBGMKeptRestart)
            OG_INS(*(uint8_t*)VANILLA_ELBGM_FLAG = 1);
    })

    EHOOK_DY(th06nc_prac_end_opts, SPELL_PRAC_END_LOAD_OPTS, 3, { // fetching the translation key strings to use for the spell practice end menu
        if (GAME_MANAGER->inPracticeMode && pCtx->Rbx == 0) // option 1
            pCtx->R9 = RETURN_TO_STAGE_SELECT_STR; // normally the "Return to Spell Card Select" str
        else
            OG_INS(pCtx->R9 = *(uint64_t*)pCtx->Rdi);
    })
    EHOOK_DY(th06nc_prac_pause_opts, PAUSE_MENU_LOAD_OPTS, 3, { // fetching the translation key strings to use for the pause menu
        if (GAME_MANAGER->inPracticeMode && !GAME_MANAGER->inReplay && pCtx->Rdi == 2) // option 3
            pCtx->R9 = SPELL_PRAC_SAVE_REPLAY_STR; // normally the "Return to Title" str
        else
            OG_INS(pCtx->R9 = *(uint64_t*)pCtx->Rbx);
    })

    EHOOK_DY(th06nc_return_title_prac, PAUSE_MENU_RETURN_TITLE, 5, { // map option 3 (Return to Title) to Save Replay func from Spell Prac End menu
        if (GAME_MANAGER->inPracticeMode && !GAME_MANAGER->inReplay && pCtx->R9 == 2) {
            thPracParam.lastFrame = GAME_MANAGER->stageTime;
            GAME_MANAGER->pauseState = 0x0;
            GAME_MANAGER->spellPracEndFlag = true;
            ASCII_MANAGER->spellPracEndState = 0x2;
            (*SAVE_REPLAY_MENU_PTR)->curState = 0x1;
            pCtx->Rip = PAUSE_MENU_POST_RETURN_TITLE;

        } else OG_INS(pCtx->Rdx = 0x2);
    })
    HOOKSET_ENDDEF()*/

    /*EHOOK_ST(th06nc_prac_exit_replay_save_fix_options, PAUSE_MENU_TICK_END, 1, { // fix option strings on next pause menu tick (they get fucked up fsr)
        FETCH_PAUSE_MENU_OPT_STRS(&ASCII_MANAGER->pauseMenu);
        OG_INS(pCtx->Rip = PopHelper(pCtx));
        self->Disable();
    });*/

    /*HOOKSET_DEFINE(THReplayHooks2)
    EHOOK_DY(th06nc_prac_exit_replay_save, SPELL_PRAC_EXIT_RPY_SAVE, 7, { // undo th06nc_return_title_prac when exiting the Save Replay menu
        if (GAME_MANAGER->inPracticeMode && !GAME_MANAGER->inReplay && thPracParam.lastFrame) {
            thPracParam.lastFrame = 0;
            GAME_MANAGER->pauseState = 0x1;
            GAME_MANAGER->spellPracEndFlag = false;
            ASCII_MANAGER->spellPracEndState = 0x0;
            (*SAVE_REPLAY_MENU_PTR)->curState = 0x0;
            th06nc_prac_exit_replay_save_fix_options.Enable();
        }
        else OG_INS(ASCII_MANAGER->spellPracEndState = 1);
    })

    EHOOK_DY(th06nc_save_replay, POST_REPLAY_SAVE, 7, { // replay save, filename on stack
        if (GAME_MANAGER->inPracticeMode && (thPracParam.mode || thPracParam.lastFrame)) {
            char* rpyName = (char*)(pCtx->Rsp + 0x97);
            std::wstring w = L"replay/" + std::wstring(rpyName, rpyName + strlen(rpyName));

            Sleep(10); // ugly! awful! but otherwise the handle might not be closed, so writing fails (just 1 fixes the issue, 10 is added safety)
            ReplaySaveParam(w.c_str(), thPracParam.GetJson());

            if (thPracParam.lastFrame) { // unfortunately saving multiple replays of the same run is glitchy so we have to disable it :/
                SUPERVISOR->curState = RUN_END_NO_ENDING;
                GAME_MANAGER->spellPracEndFlag = false;
            }
        }

        OG_INS(pCtx->Rdx = pCtx->Rsi + 0x9e88);
    })

    EHOOK_DY(th06nc_select_replay, REPLAY_SELECT_PATH_FETCH, 2, { // replay selection, filename in rcx
        char* rpyName = (char*)pCtx->Rcx;
        std::wstring w = std::wstring(rpyName, rpyName + strlen(rpyName));

        thPracParam.Reset();
        std::string param;

        if (ReplayLoadParam(w.c_str(), param) && thPracParam.ReadJson(param))
            if (thPracParam.lastFrame)
                th06nc_end_rpy_on_last_frame.Enable();

        OG_INS(pCtx->Rdx = 0x1);
    })
    HOOKSET_ENDDEF()*/

    /*EHOOK_ST(th06nc_end_rpy_on_last_frame, GAME_MANAGER_TICK_TIMER, 6, { // runs on tick, so we don't want this enabled unless needed
        OG_INS(GAME_MANAGER->stageTime += 1);

        if (GAME_MANAGER->stageTime > thPracParam.lastFrame) {
            SUPERVISOR->curState = REPLAY_MENU_EXIT;
            self->Disable();
        }
    });*/

    /*HOOKSET_DEFINE(THReplayHooks3)
    EHOOK_DY(th06nc_main_replay_sel_show_prac, REPLAY_SEL_FETCH_MODE_STR, 8, { // if prac sentinel set, show "Practice" in main menu replay selection
        if (*(uint8_t*)(pCtx->Rdi + 0x2))
            pCtx->Rax = (uintptr_t)PRAC_STR;
        else
            OG_INS(pCtx->Rax = *(int64_t*)(pCtx->R12 + pCtx->Rax * 8 + MODE_STRINGS));
    })

    EHOOK_DY(th06nc_ingame_replay_sel_show_prac, PRAC_RPY_SEL_GET_MODE_STR, 8, { // same as above but for in-game save replay scren
        if (*(uint8_t*)(pCtx->Rbx + 0x2))
            pCtx->Rax = (uintptr_t)PRAC_STR;
        else
            OG_INS(pCtx->Rax = *(int64_t*)(pCtx->R9 + pCtx->Rax * 8 + MODE_STRINGS));
    })

    EHOOK_DY(th06nc_mark_replay_prac, POST_LOAD_REPLAY_META, 1, { // setting prac sentinel when loading replay meta
        std::string param;
        wchar_t rpyPath[32];
        swprintf(rpyPath, 32, L"replay/th6_%02u.rpy", (uint32_t)pCtx->Rdi);

        if (ReplayLoadParam(rpyPath, param))
            *(uint8_t*)(pCtx->Rax + 0x9) = 1; // sentinel byte (seemingly unused) (we're not modifying the replay, so its fine :))

        OG_INS(pCtx->Rip = PopHelper(pCtx));
    })

    EHOOK_DY(th06nc_ingame_replay_sel_save_prac, PRAC_RPY_SAVE_GET_MODE_ST, 8, { // show "Practice" when saving replay in-game (if it'll have prac params)
        if (GAME_MANAGER->inPracticeMode && (thPracParam.mode || thPracParam.lastFrame))
            pCtx->Rax = (uintptr_t)PRAC_STR;
        else
            OG_INS(pCtx->Rax = *(int64_t*)(pCtx->Rcx + pCtx->R8 * 8 + MODE_STRINGS));
    })
    HOOKSET_ENDDEF()*/

    HOOKSET_DEFINE(THTrackerHooks) // Tracker hooks
    EHOOK_DY(th06nc_enter, RUN_START_SET_POWER, 4, { // run start (including restarts, not including stage transitions)
        THTracker::singleton().Reset();
        OG_INS(GAME_MANAGER(curPower) = (uint16_t)pCtx->Rax);
    })

    EHOOK_DY(th06nc_count_miss, PLAYER_SET_RESPAWN_STATE, 4, { // on miss confirmed
        THTracker::singleton().CountMiss();

        OG_INS(PLAYER->player_state = 0x1);
        if (gameVersion != VER_1_08) pCtx->Rip = self->addr + 0x7;
    })

    EHOOK_DY(th06nc_count_bomb, PLAYER_DECREMENT_BOMBS, 2, { // on bomb
        THTracker::singleton().CountBomb();
        OG_INS(pCtx->Rcx -= 1);
    })
    HOOKSET_ENDDEF()

    HOOKSET_DEFINE(THFPSHooks) // Replay Slowdown hooks
    EHOOK_DY(th06nc_replay_slowdown, ON_TICK_CALL, 5, { // main call to run_all_on_tick
        if (THAdvOptWnd::singleton().DoSlowdownSkipTick()) {
            GuiUpdate();
            pCtx->Rax = 0; // tick failed
            return;
        }

        OG_INS(pCtx->Rax = RUN_ALL_ON_TICK(pCtx->Rcx));
    })

    EHOOK_DY(th06nc_pre_render, POST_DRAW_POWER_TEXT, 7, { // draw our text in a context where AsciiManager vars (& stack?) are as they should be
        THAdvOptWnd::singleton().SlowdownTextDraw((Float2*)(pCtx->Rsp + 0x30));
        OG_INS(pCtx->R9 = GAME_MANAGER(visualScore));
    })

    EHOOK_DY(th06nc_override_vsync, VSYNC_FLAG_SET, 6, { // override vsync flag changes when higher FPS is set (otherwise it'll reset it to 60)
        if (*(uint64_t*)FPS_LIMITER_CONSTANT != 166667) {
            log_mboxf(NULL, MB_ICONINFORMATION, S(TH06NC_VSYNC_UNCHANGED), S(TH06NC_VSYNC_UNCHANGED_DESC));
            *(uint32_t*)VSYNC_FLAG = 1;
            SUPERVISOR(vSyncSetting) = 0;
            return;
        }

        OG_INS(*(uint32_t*)VSYNC_FLAG = (uint32_t)pCtx->Rax);
    })
    HOOKSET_ENDDEF()


    static __declspec(noinline) void THGuiCreate() {
        if (ImGui::GetCurrentContext()) return;

        // Grab key globals
        ASCII_MANAGER = (AsciiManager*)ASCII_MANAGER_ADDR;
        GAME_MANAGER = (GameManager*)GAME_MANAGER_ADDR;
        RPY_GAME_MANAGER = (GameManager_v108*)RPY_GAME_MANAGER_ADDR;
        PLAYER = (Player*)PLAYER_ADDR;
        STAGE_BACKGROUND = (StageBackground*)STAGE_BACKGROUND_ADDR;
        ANM_MANAGER = *(void**)ANM_MANAGER_PTR_ADDR;
        ENEMY_MANAGER = (EnemyManager*)ENEMY_MANAGER_ADDR;
        ECL_MANAGER = (void*)ECL_MANAGER_ADDR;
        ZUN_GUI = (ZUNGui*)ZUN_GUI_ADDR;
        BOSS_PTR = (Enemy**)BOSS_PTR_ADDR;
        MAIN_MENU = (MainMenu*)MAIN_MENU_ADDR;
        SUPERVISOR = (Supervisor*)SUPERVISOR_ADDR;
        //SAVE_REPLAY_MENU_PTR = (SaveReplayMenu**)SAVE_REPLAY_MENU_PTR_ADDR;

        // Init
        GameGuiInit(IMPL_WIN32_DX11, D3D_DEVICE_PTR, HWND_PTR,
                    Gui::INGAGME_INPUT_GEN1, INPUT_ADDR, INPUT_PREV_ADDR,
                    EIGTH_FRAME_INPUT_HELD_ADDR, GetWindowScale(), D3D_DEVICE_CONTEXT);
        ImGui::GetIO().DisplaySize = GetWindowSize();

        // Gui components creation
        THGuiPrac::singleton();
        THOverlay::singleton();
        THTracker::singleton();
        THAdvOptWnd::singleton();

        // Hooks
        EnableAllHooksVersion(THMainHooks);
        EnableAllHooksVersion(THPatchHooks);
        //EnableAllHooksVersion(THReplayHooks);
        //EnableAllHooksVersion(THReplayHooks2);
        //EnableAllHooksVersion(THReplayHooks3);
        EnableAllHooksVersion(THTrackerHooks);
        EnableAllHooksVersion(THFPSHooks);
        SetupHook(th06nc_trigger_health_interrupt);
        //SetupHook(th06nc_prac_exit_replay_save_fix_options);
        //SetupHook(th06nc_end_rpy_on_last_frame);

        // Reset thPracParam
        thPracParam.Reset();
    }

    auto Fake_SteamInternal_InitContext(uintptr_t o) {
        static uintptr_t(*fake_funcs[])() = {
            []() -> uintptr_t { return 1; }, []() -> uintptr_t { return 1; },
            []() -> uintptr_t { return 1; }, []() -> uintptr_t { return 1; },
            []() -> uintptr_t { return 1; }, []() -> uintptr_t { return 1; },
            []() -> uintptr_t { return 1; }, []() -> uintptr_t { return 1; },
            []() -> uintptr_t { return 1; }, []() -> uintptr_t { return 1; },
        };

        log_printf("Fake_SteamIntenal_InitContext call: 0x%" PRIxPTR "\r\n", o);

        static auto* fake_vtable = &fake_funcs;
        static auto* fake_class = &fake_vtable;
        return &fake_class;
    }

    static constinit auto th06nc_fake_steam_patchbuf = &Fake_SteamInternal_InitContext;

    // Could be hooks, but they're good enough as patches, so patches it is
    HOOKSET_DEFINE(THFakeSteamHook)
    {
        .addr = STEAM_CONTEXTINIT_IAT,
        .data = PatchBufferImpl(&th06nc_fake_steam_patchbuf, sizeof(th06nc_fake_steam_patchbuf))
    },
    PATCH_DY(, GET_CONTROLLERTYPE_STEAM, "B801000000C3") // instantly return 1

    // Skip over other Steam initialization stuff and go straight to language checking.
    // Yes, this instruction can be exactly the same in every version.
    PATCH_DY(th06nc_steam_skip_to_lang, STEAM_INIT_POST_REG_SAVE, "31FFE9B800000090")
            
    HOOKSET_ENDDEF()

    static std::string_view steam_lang_get(std::string_view acf) {
        for (std::string_view key : {"\"UserConfig\"", "\"language\""}) {
            auto pos = acf.find(key);
            if (pos == acf.npos) return {};
            acf.remove_prefix(pos + key.size());
        }
        auto open = acf.find('"');
        if (open == acf.npos) return {};
        acf.remove_prefix(open + 1);
        return acf.substr(0, acf.find('"'));
    }

    HOOKSET_DEFINE(THInitHook)
    EHOOK_DY(th06nc_steam_init_failed, STEAM_INIT_FAILED, 6, {
        MappedFile f(L"..\\..\\appmanifest_4659620.acf");

        auto lang = steam_lang_get({ (char*)f.fileMapView, f.fileSize });
        log_printf("lang.length() = 0%d\r\n", lang.length());

        if (lang.length() < 16) {
            // Copy into some buffer that we know will live long enough that the game
            // will be able to perform it's strcmp checks on. The buffer into which the
            // real language code will later be stored in just so happens to be perfect.
            // If the language code is more than 16 chars long, it's not valid anyways,
            // and the original game will fall back on English if it gets an empty string.
            memcpy(((std_string*)LANG_CODE_ADDR)->_Bx._Buf, lang.data(), lang.length());
        }

        // Needs to be an allocation because the game will try to free it
        *(uintptr_t*)STEAM_CALLBACK_ADDR = OPERATOR_NEW(0x28);

        EnableAllHooksVersion(THFakeSteamHook);

        pCtx->Rax = LANG_CODE_ADDR;
        
        // Since this hook is always placed after a short jump that 
        // gets taken if Steam initialization succeeds, this line will
        // set the instruction pointer to the place the jump would go.
        pCtx->Rip = self->addr + *(uint8_t*)(self->addr - 1);
    })
    EHOOK_DY(th06nc_gui_init_main, GUI_INIT_MAIN, 1, { // main menu ontick
        THGuiCreate();
        self->Disable();
        OG_INS(pCtx->Rip = PopHelper(pCtx));
    })
    EHOOK_DY(th06nc_gui_init_launch, GUI_INIT_LAUNCH, 1, { // initial loading (supervisor initialized)
        THGuiCreate();
        self->Disable();
        OG_INS(pCtx->Rip = PopHelper(pCtx));
    })
    HOOKSET_ENDDEF()
}


void TH06NC_Init(TH06NC::VERSION ver) {
    // TODO: the launcher already has to associate a Steam AppId with every game,
    // and SteamAppId is only part of the LauncherGame struct. Should SteamAppId
    // be moved into the GameVersion struct, or is doing this in every game init
    // function fine?
    SetEnvironmentVariableW(L"SteamAppId", L"4659620");

    ingame_image_base = (uintptr_t)CurrentPeb()->ImageBaseAddress;
    SetupGameVersion(ver);
    TH06NC::EnableAllHooksVersion(THInitHook);
}

void TH06NC_v1_07a_InitReal() { TH06NC_Init(TH06NC::VER_1_07A); }
void TH06NC_v1_07b_InitReal() { TH06NC_Init(TH06NC::VER_1_07B); }
void TH06NC_v1_08_InitReal() { TH06NC_Init(TH06NC::VER_1_08); }
void TH06NC_v1_09_InitReal() { TH06NC_Init(TH06NC::VER_1_08); }
