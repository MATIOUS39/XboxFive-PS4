/*
 * xemu-ps4: what is drawn over the emulated picture (ImGui): notifications and error messages
 * (xemu-notifications.h, which the desktop's xui implements), the frame rate, what is missing
 * before a game can start, and the quick menu (L3+R3: games, reset, picture, CPU layout, quit).
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */
/* XboxFive PS4 port and UI modifications: MATIOUS39
 * https://github.com/MATIOUS39 — 2026-12-08
 */

#include "ps4-frontend.h"
#include "ps4-settings.h"
#include "ui/xemu-notifications.h"
#include "ui/xemu-settings.h"
#include "hw/xbox/nv2a/debug.h"

#include "imgui.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cerrno>
#include <cstring>
#include <cerrno>
#include <fcntl.h>
#include <deque>
#include <dirent.h>
#include <mutex>
#include <string>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#include <orbis/Pad.h>

extern "C" unsigned ps4_kit_cpu_mhz(void);

namespace
{
using Clock = std::chrono::steady_clock;

// --- notifications ---------------------------------------------------------------------------

struct Message
{
    std::string text;
    bool error;
    Clock::time_point shown;
};

std::mutex sMutex;
std::deque<Message> sQueue;     // waiting to be shown, oldest first
Message sCurrent;
bool sShowing;
constexpr auto kShowTime = std::chrono::seconds(4);
constexpr auto kErrorShowTime = std::chrono::seconds(10);

void Queue(const char *msg, bool error)
{
    std::lock_guard<std::mutex> lock(sMutex);
    sQueue.push_back({ msg, error, {} });
}

void DrawNotification()
{
    std::lock_guard<std::mutex> lock(sMutex);
    const auto now = Clock::now();
    if (sShowing && now - sCurrent.shown > (sCurrent.error ? kErrorShowTime : kShowTime)) {
        sShowing = false;
    }
    if (!sShowing && !sQueue.empty()) {
        sCurrent = sQueue.front();
        sCurrent.shown = now;
        sQueue.pop_front();
        sShowing = true;
    }
    if (!sShowing) {
        return;
    }
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y - 80.0f), ImGuiCond_Always,
                            ImVec2(0.5f, 1.0f));
    ImGui::SetNextWindowBgAlpha(0.8f);
    ImGui::Begin("##notification", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing |
                     ImGuiWindowFlags_NoInputs);
    if (sCurrent.error) {
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", sCurrent.text.c_str());
    } else {
        ImGui::TextUnformatted(sCurrent.text.c_str());
    }
    ImGui::End();
}

// --- frame rate ------------------------------------------------------------------------------

// Top left: the game's frame rate (NV2A flips), the display's, and (Show load) GPU and threads
void DrawPerformance()
{
    static Clock::time_point last = Clock::now();
    static unsigned lastFlips;
    static uint64_t lastFrames;
    static float gameFps, displayFps;
    const auto now = Clock::now();
    const float secs = std::chrono::duration<float>(now - last).count();
    if (secs >= 0.5f) {
        uint64_t frames, displayFrames;
        ps4_present_stats(&frames, &displayFrames);
        const unsigned flips = g_nv2a_stats.frame_count;
        gameFps = (flips - lastFlips) / secs;
        displayFps = (frames - lastFrames) / secs;
        lastFlips = flips;
        lastFrames = frames;
        last = now;
    }
    if (!ps4_settings.show_fps && !ps4_pad_intercepted()) {
        return;
    }
    ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.55f);
    ImGui::Begin("##performance", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing |
                     ImGuiWindowFlags_NoInputs);
    if (ps4_settings.show_fps) {
        if (ps4_settings.show_stats && ps4_perf_gpu >= 0) {
            ImGui::Text("Game %.1f FPS   Display %.0f FPS   GPU %d%%", gameFps, displayFps,
                        ps4_perf_gpu);
        } else {
            ImGui::Text("Game %.1f FPS", gameFps);
        }
    }
    if (ps4_pad_intercepted()) {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.3f, 1.0f),
                           "Controller input held by the PS4 system");
    }
    if (ps4_settings.show_fps && ps4_settings.show_stats && ps4_perf_threads[0] != '\0') {
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "%s", ps4_perf_threads);
    }
    ImGui::End();
}

// --- setup help ------------------------------------------------------------------------------

// Until the BIOS files are in place the Xbox can't start: say where they go
void DrawSetupHelp()
{
    const bool haveBootrom = g_config.sys.files.bootrom_path[0] != '\0' &&
                             access(g_config.sys.files.bootrom_path, R_OK) == 0;
    const bool haveFlash = g_config.sys.files.flashrom_path[0] != '\0' &&
                           access(g_config.sys.files.flashrom_path, R_OK) == 0;
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    if (haveBootrom && haveFlash) {
        if (ps4_setup_problem != nullptr) {
            ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y * 0.5f), ImGuiCond_Always,
                                    ImVec2(0.5f, 0.5f));
            ImGui::SetNextWindowSize(ImVec2(screen.x * 0.6f, 0.0f));
            ImGui::Begin("XboxFive for PS4", nullptr,
                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoResize);
            ImGui::TextWrapped("%s", ps4_setup_problem);
            ImGui::End();
        }
        return;
    }
    ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y * 0.5f), ImGuiCond_Always,
                            ImVec2(0.5f, 0.5f));
    ImGui::Begin("XboxFive for PS4", nullptr,
                 ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoMove);
    ImGui::TextUnformatted("The Xbox BIOS files are missing.");
    ImGui::Spacing();
    ImGui::TextUnformatted("Copy them to /data/xemu/bios on the PS4 (FTP), then restart:");
    ImGui::BulletText("MCPX boot ROM (512 bytes)%s", haveBootrom ? ": found" : "");
    ImGui::BulletText("flash BIOS (256 KiB or 1 MiB)%s", haveFlash ? ": found" : "");
    ImGui::Spacing();
    ImGui::TextUnformatted("Hard disk image: /data/xemu/hdd/xbox_hdd.qcow2");
    ImGui::TextUnformatted("Games (.iso): /data/xemu/games");
    ImGui::End();
}

// --- the quick menu --------------------------------------------------------------------------

constexpr const char *kGamesDir = "/data/xemu/games";
constexpr const char *kImportDir = "/data/xemu/import";

enum Page { kMain, kGames, kStorageTypes, kStorageFiles, kSettings, kStore, kAbout };
enum StorageKind { kBootrom, kFlashrom, kHdd };
enum Row {
    kResume, kGamesRow, kStorageRow, kEject, kReset, kScaling, kFilter, kShowFps, kShowStats, kCpuLayout,
    kResampler, kHrtf, kMonitor, kTlbIndex, kAutoProfile, kAot, kAotRecord, kProfileNow, kQuit,
    kRowCount
};

struct Menu
{
    Page page = kMain;
    int row = 0;
    int settingsRow = 0;
    int gameRow = 0;
    std::vector<std::string> games;     // file names in kGamesDir
    int importRow = 0;
    std::vector<std::string> importFiles; // local ISO/XISO files in kImportDir
    int storageRow = 0;
    int fileRow = 0;
    StorageKind storageKind = kBootrom;
    std::vector<std::string> files;
    // done under the main loop lock (ps4_hud_update): the menu draws without it
    std::string loadPath;
    bool eject = false, reset = false, quit = false, pause = false;
    bool restartNote = false;
    bool dashboardSettings = false;
    bool dashboardGames = false;
    bool dashboardStore = false;
    bool dashboardAbout = false;
} M;

void ScanGames()
{
    M.games.clear();
    if (DIR *dir = opendir(kGamesDir)) {
        while (dirent *e = readdir(dir)) {
            const char *dot = strrchr(e->d_name, '.');
            if (e->d_name[0] != '.' && dot &&
                (strcasecmp(dot, ".iso") == 0 || strcasecmp(dot, ".xiso") == 0)) {
                M.games.emplace_back(e->d_name);
            }
        }
        closedir(dir);
    }
    std::sort(M.games.begin(), M.games.end(), [](const std::string &a, const std::string &b) {
        return strcasecmp(a.c_str(), b.c_str()) < 0;
    });
    M.gameRow = std::min(M.gameRow, std::max(0, (int)M.games.size() - 1));
}

bool IsXboxImage(const char *name)
{
    const char *dot = strrchr(name, '.');
    return dot && (strcasecmp(dot, ".iso") == 0 || strcasecmp(dot, ".xiso") == 0);
}

void ScanImportFiles()
{
    M.importFiles.clear();
    mkdir("/data/xemu", 0755);
    mkdir(kGamesDir, 0755);
    mkdir(kImportDir, 0755);

    if (DIR *dir = opendir(kImportDir)) {
        while (dirent *e = readdir(dir)) {
            if (e->d_name[0] == '.' || !IsXboxImage(e->d_name)) {
                continue;
            }
            const std::string path = std::string(kImportDir) + "/" + e->d_name;
            struct stat st;
            if (stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) {
                M.importFiles.emplace_back(e->d_name);
            }
        }
        closedir(dir);
    }

    std::sort(M.importFiles.begin(), M.importFiles.end(),
              [](const std::string &a, const std::string &b) {
                  return strcasecmp(a.c_str(), b.c_str()) < 0;
              });
    M.importRow = std::min(M.importRow, std::max(0, (int)M.importFiles.size() - 1));
}

bool ImportGameFile(const std::string &filename)
{
    if (filename.empty() || filename.find('/') != std::string::npos ||
        filename == "." || filename == "..") {
        return false;
    }

    const std::string source = std::string(kImportDir) + "/" + filename;
    const std::string destination = std::string(kGamesDir) + "/" + filename;

    struct stat sourceStat;
    if (stat(source.c_str(), &sourceStat) != 0 ||
        !S_ISREG(sourceStat.st_mode) || sourceStat.st_size <= 0) {
        return false;
    }

    const int input = open(source.c_str(), O_RDONLY);
    if (input < 0) {
        return false;
    }

    // O_EXCL avoids overwriting an existing game with the same filename.
    const int output = open(destination.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (output < 0) {
        close(input);
        return false;
    }

    char buffer[256 * 1024];
    off_t copied = 0;
    bool ok = true;

    while (ok) {
        ssize_t got;
        do {
            got = read(input, buffer, sizeof(buffer));
        } while (got < 0 && errno == EINTR);

        if (got == 0) {
            break;
        }
        if (got < 0) {
            ok = false;
            break;
        }

        ssize_t offset = 0;
        while (offset < got) {
            ssize_t put;
            do {
                put = write(output, buffer + offset, (size_t)(got - offset));
            } while (put < 0 && errno == EINTR);

            if (put <= 0) {
                ok = false;
                break;
            }
            offset += put;
        }
        copied += got;
    }

    if (copied != sourceStat.st_size || fsync(output) != 0) {
        ok = false;
    }
    close(input);
    if (close(output) != 0) {
        ok = false;
    }

    if (!ok) {
        unlink(destination.c_str());
    }
    return ok;
}


const char *StorageDirectory(StorageKind kind)
{
    return kind == kHdd ? "/data/xemu/hdd" : "/data/xemu/bios";
}

const char *StorageTitle(StorageKind kind)
{
    switch (kind) {
    case kBootrom: return "MCPX Boot ROM";
    case kFlashrom: return "Flash BIOS";
    case kHdd: return "Xbox HDD image";
    }
    return "Files";
}

static bool XboxFiveReadableFileSize(const char *path, long long *size_out)
{
    FILE *file = std::fopen(path, "rb");
    if (file == nullptr) {
        return false;
    }
    if (std::fseek(file, 0, SEEK_END) != 0) {
        std::fclose(file);
        return false;
    }
    const long end = std::ftell(file);
    std::fclose(file);
    if (end < 0) {
        return false;
    }
    *size_out = static_cast<long long>(end);
    return true;
}

void ScanStorageFiles(StorageKind kind)
{
    M.files.clear();
    const char *directory = StorageDirectory(kind);
    int seen = 0;
    int accepted = 0;

    DIR *dir = opendir(directory);
    if (dir == nullptr) {
        std::fprintf(stderr, "[XboxFive storage] opendir(%s) failed: %s\n",
                     directory, std::strerror(errno));
    } else {
        while (dirent *e = readdir(dir)) {
            if (e->d_name[0] == '.') {
                continue;
            }

            ++seen;
            const std::string path = std::string(directory) + "/" + e->d_name;
            long long file_size = -1;
            if (!XboxFiveReadableFileSize(path.c_str(), &file_size)) {
                std::fprintf(stderr, "[XboxFive storage] cannot read %s: %s\n",
                             path.c_str(), std::strerror(errno));
                continue;
            }

            const bool compatible =
                (kind == kBootrom && file_size == 512) ||
                (kind == kFlashrom &&
                 (file_size == 256 * 1024 || file_size == 1024 * 1024)) ||
                (kind == kHdd && file_size > 0);

            std::fprintf(stderr,
                         "[XboxFive storage] %s size=%lld kind=%d compatible=%d\n",
                         path.c_str(), file_size, static_cast<int>(kind), compatible ? 1 : 0);

            if (!compatible) {
                continue;
            }
            M.files.emplace_back(e->d_name);
            ++accepted;
        }
        closedir(dir);
    }

    std::fprintf(stderr,
                 "[XboxFive storage] directory=%s kind=%d entries=%d compatible=%d\n",
                 directory, static_cast<int>(kind), seen, accepted);

    std::sort(M.files.begin(), M.files.end(),
              [](const std::string &a, const std::string &b) {
                  return strcasecmp(a.c_str(), b.c_str()) < 0;
              });

    M.fileRow = std::min(M.fileRow, std::max(0, (int)M.files.size() - 1));
}

void OpenStorageFiles(StorageKind kind)
{
    M.storageKind = kind;
    M.fileRow = 0;
    ScanStorageFiles(kind);
    M.page = kStorageFiles;
}

const char *DiscName()
{
    const char *p = g_config.sys.files.dvd_path;
    if (p == nullptr || p[0] == '\0') {
        return "no disc";
    }
    const char *slash = strrchr(p, '/');
    return slash ? slash + 1 : p;
}

std::string RowText(int row)
{
    static const char *const scaling[] = { "Fit", "Stretch", "Integer" };
    static const char *const filter[] = { "Smooth", "Sharp" };
    switch (row) {
    case kResume: return "Resume";
    case kGamesRow: return std::string("Games...   (") + DiscName() + ")";
    case kStorageRow: return "BIOS / HDD configuration...";
    case kEject: return "Eject disc";
    case kReset: return "Reset Xbox";
    case kScaling: return std::string("Picture          < ") + scaling[ps4_settings.scaling] + " >";
    case kFilter: return std::string("Filter           < ") + filter[ps4_settings.filter] + " >";
    case kShowFps: return std::string("Show frame rate  < ") + (ps4_settings.show_fps ? "On" : "Off") + " >";
    case kShowStats: return std::string("Show load        < ") + (ps4_settings.show_stats ? "On" : "Off") + " >";
    case kCpuLayout:
        return std::string("CPU layout       < ") +
               (ps4_settings.cpu_layout == PS4_CPU_PINNED ? "Pinned" : "Floating") + " >  (restart)";
    case kResampler:
        return std::string("Voice resampling < ") + (ps4_settings.audio_resampler ? "Sinc" : "Linear") +
               " >  (restart)";
    case kHrtf: return std::string("3D audio (HRTF)  < ") + (g_config.audio.hrtf ? "On" : "Off") + " >";
    case kMonitor: return std::string("Monitor log      < ") + (ps4_settings.monitor_log ? "On" : "Off") + " >";
    case kTlbIndex:
        return std::string("TLB dirty index  < ") + (ps4_settings.tlb_index ? "On" : "Off") + " >  (restart)";
    case kAutoProfile:
        return std::string("Auto profile     < ") + (ps4_settings.auto_profile ? "On" : "Off") + " >";
    case kAot:
        return std::string("Translated code  < ") + (ps4_settings.aot ? "On" : "Off") + " >  (next game)";
    case kAotRecord:
        return std::string("Record for PC    < ") + (ps4_settings.aot_record ? "On" : "Off") +
               " >  (next game)";
    case kProfileNow: return "Profile 8 s now (profiles/)";
    case kQuit: return "Quit XboxFive";
    }
    return "";
}

void Change(int row, int dir)
{
    switch (row) {
    case kScaling: ps4_settings.scaling = (ps4_settings.scaling + 3 + dir) % 3; break;
    case kFilter: ps4_settings.filter ^= 1; break;
    case kShowFps: ps4_settings.show_fps = !ps4_settings.show_fps; break;
    case kShowStats: ps4_settings.show_stats = !ps4_settings.show_stats; break;
    case kCpuLayout: ps4_settings.cpu_layout ^= 1; M.restartNote = true; break;
    case kResampler: ps4_settings.audio_resampler ^= 1; M.restartNote = true; break;
    case kHrtf: g_config.audio.hrtf = !g_config.audio.hrtf; xemu_settings_save(); return;
    case kMonitor: ps4_settings.monitor_log = !ps4_settings.monitor_log; break;
    case kAutoProfile: ps4_settings.auto_profile = !ps4_settings.auto_profile; break;
    case kTlbIndex: ps4_settings.tlb_index = !ps4_settings.tlb_index; M.restartNote = true; break;
    case kAot: ps4_settings.aot = !ps4_settings.aot; ps4_settings_apply_aot(); break;
    case kAotRecord: ps4_settings.aot_record = !ps4_settings.aot_record; ps4_settings_apply_aot(); break;
    default: return;
    }
    ps4_settings_save();
}

void Activate(int row)
{
    switch (row) {
    case kResume: ps4_menu_open = false; break;
    case kGamesRow:
        ps4_menu_open = false;
        if (ps4_emulation_started) {
            M.pause = true;     // the game waits while the library is up (ps4_hud_update)
        }
        ps4_launcher_open();
        break;
    case kStorageRow:
        M.page = kStorageTypes;
        M.storageRow = 0;
        break;
    case kEject: M.eject = true; ps4_menu_open = false; break;
    case kReset: M.reset = true; ps4_menu_open = false; break;
    case kQuit: M.quit = true; break;
    case kProfileNow:
        Queue(ps4_profile_now("menu") ? "Profiling 8 s: /data/xemu/profiles" : "A profile is running", false);
        ps4_menu_open = false;
        break;
    default: Change(row, 1); break;
    }
}

void HandleInput()
{
    /*
     * The dashboard owns the controller queue while no HUD menu is open.
     * Do not consume its button presses from the inactive HUD menu.
     */
    if (!ps4_menu_open) {
        return;
    }

    const uint32_t b = ps4_pad_menu_pressed();
    if (b == 0) {
        return;
    }
    if (M.page == kStorageTypes) {
        if (b & ORBIS_PAD_BUTTON_UP) {
            M.storageRow = (M.storageRow + 2) % 3;
        }
        if (b & ORBIS_PAD_BUTTON_DOWN) {
            M.storageRow = (M.storageRow + 1) % 3;
        }
        if (b & ORBIS_PAD_BUTTON_CROSS) {
            OpenStorageFiles((StorageKind)M.storageRow);
        }
        if (b & ORBIS_PAD_BUTTON_CIRCLE) {
            M.page = M.dashboardSettings ? kSettings : kMain;
        }
        return;
    }

    if (M.page == kStorageFiles) {
        const int n = (int)M.files.size();

        if (b & ORBIS_PAD_BUTTON_UP) {
            M.fileRow = n ? (M.fileRow + n - 1) % n : 0;
        }
        if (b & ORBIS_PAD_BUTTON_DOWN) {
            M.fileRow = n ? (M.fileRow + 1) % n : 0;
        }
        if (b & ORBIS_PAD_BUTTON_CIRCLE) {
            M.page = kStorageTypes;
            return;
        }

        if ((b & ORBIS_PAD_BUTTON_CROSS) && n) {
            const std::string path =
                std::string(StorageDirectory(M.storageKind)) + "/" +
                M.files[M.fileRow];

            if (M.storageKind == kHdd) {
                const bool ok = ps4_configure_hdd_file(path.c_str());
                Queue(ok ? "Xbox HDD path saved; restart XboxFive to apply"
                         : "Could not use this HDD image", !ok);
            } else {
                const bool bootrom = M.storageKind == kBootrom;
                const bool ok = ps4_configure_bios_file(bootrom, path.c_str());

                if (!ok) {
                    Queue("Invalid or unreadable BIOS file", true);
                } else if (ps4_setup_problem != nullptr) {
                    Queue(ps4_setup_problem, true);
                } else {
                    Queue(bootrom
                              ? "MCPX Boot ROM saved; restart XboxFive to apply"
                              : "Flash BIOS saved; restart XboxFive to apply",
                          false);
                }
            }

            M.page = kStorageTypes;
        }
        return;
    }

    if (M.page == kStore) {
        const int n = (int)M.importFiles.size();
        if (b & ORBIS_PAD_BUTTON_UP) {
            M.importRow = n ? (M.importRow + n - 1) % n : 0;
        }
        if (b & ORBIS_PAD_BUTTON_DOWN) {
            M.importRow = n ? (M.importRow + 1) % n : 0;
        }
        if (b & ORBIS_PAD_BUTTON_TRIANGLE) {
            ScanImportFiles();
            Queue("Store folder rescanned", false);
        }
        if ((b & ORBIS_PAD_BUTTON_CROSS) && n) {
            const std::string filename = M.importFiles[M.importRow];
            if (ImportGameFile(filename)) {
                ScanImportFiles();
                ScanGames();
                Queue((std::string("Imported: ") + filename).c_str(), false);
            } else {
                Queue("Import failed: check space or duplicate filename", true);
            }
        }
        if (b & ORBIS_PAD_BUTTON_CIRCLE) {
            M.dashboardStore = false;
            M.page = kMain;
            ps4_menu_open = false;
        }
        return;
    }

    if (M.page == kAbout) {
        if (b & (ORBIS_PAD_BUTTON_CIRCLE | ORBIS_PAD_BUTTON_CROSS)) {
            M.dashboardAbout = false;
            M.page = kMain;
            ps4_menu_open = false;
        }
        return;
    }

    if (M.page == kSettings) {
        static const int settingsRows[] = {
            kStorageRow, kScaling, kFilter, kShowFps, kShowStats,
            kCpuLayout, kResampler, kHrtf, kMonitor, kTlbIndex,
            kAutoProfile, kAot, kAotRecord, kProfileNow
        };
        const int count = (int)(sizeof(settingsRows) / sizeof(settingsRows[0]));

        if (b & ORBIS_PAD_BUTTON_UP) {
            M.settingsRow = (M.settingsRow + count - 1) % count;
        }
        if (b & ORBIS_PAD_BUTTON_DOWN) {
            M.settingsRow = (M.settingsRow + 1) % count;
        }
        if (b & ORBIS_PAD_BUTTON_LEFT) {
            Change(settingsRows[M.settingsRow], -1);
        }
        if (b & ORBIS_PAD_BUTTON_RIGHT) {
            Change(settingsRows[M.settingsRow], 1);
        }
        if (b & ORBIS_PAD_BUTTON_CROSS) {
            Activate(settingsRows[M.settingsRow]);
        }
        if (b & ORBIS_PAD_BUTTON_CIRCLE) {
            M.page = kMain;
            M.dashboardSettings = false;
            ps4_menu_open = false;
        }
        return;
    }

    if (M.page == kGames) {
        const int n = (int)M.games.size();
        if (b & ORBIS_PAD_BUTTON_UP) M.gameRow = n ? (M.gameRow + n - 1) % n : 0;
        if (b & ORBIS_PAD_BUTTON_DOWN) M.gameRow = n ? (M.gameRow + 1) % n : 0;
        if ((b & ORBIS_PAD_BUTTON_CROSS) && n) {
            M.loadPath = std::string(kGamesDir) + "/" + M.games[M.gameRow];
            M.page = kMain;
            M.dashboardGames = false;
            M.dashboardSettings = false;
            ps4_menu_open = false;
        }
        if (b & ORBIS_PAD_BUTTON_CIRCLE) {
            if (M.dashboardGames) {
                M.dashboardGames = false;
                ps4_menu_open = false;
                M.page = kMain;
            } else {
                M.page = kMain;
            }
        }
        return;
    }
    if (b & ORBIS_PAD_BUTTON_UP) M.row = (M.row + kRowCount - 1) % kRowCount;
    if (b & ORBIS_PAD_BUTTON_DOWN) M.row = (M.row + 1) % kRowCount;
    if (b & ORBIS_PAD_BUTTON_LEFT) Change(M.row, -1);
    if (b & ORBIS_PAD_BUTTON_RIGHT) Change(M.row, 1);
    if (b & ORBIS_PAD_BUTTON_CROSS) Activate(M.row);
    if (b & ORBIS_PAD_BUTTON_CIRCLE) ps4_menu_open = false;
}

void DrawRow(ImDrawList *dl, ImVec2 pos, float width, const std::string &text, bool selected)
{
    const float h = ImGui::GetTextLineHeightWithSpacing() + 8.0f;
    if (selected) {
        dl->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + h), IM_COL32(16, 124, 16, 230), 6.0f);
    }
    dl->AddText(ImVec2(pos.x + 16.0f, pos.y + 4.0f), selected ? IM_COL32_WHITE : IM_COL32(220, 220, 220, 255),
                text.c_str());
}

void DrawMenu()
{
    HandleInput();
    if (!ps4_menu_open) {
        M.page = kMain;
        M.dashboardSettings = false;
        M.dashboardGames = false;
        M.dashboardStore = false;
        M.dashboardAbout = false;
        return;
    }
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float width = screen.x * 0.42f;
    const float rowH = ImGui::GetTextLineHeightWithSpacing() + 8.0f;
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(width + 64.0f, screen.y), IM_COL32(8, 12, 8, 225));
    ImVec2 pos(32.0f, 48.0f);
    const char *menuTitle =
        M.page == kGames ? "XboxFive  -  Games" :
        M.page == kStorageTypes ? "XboxFive  -  BIOS / HDD" :
        M.page == kStorageFiles ? StorageTitle(M.storageKind) :
        M.page == kSettings ? "XboxFive  -  Settings" :
        M.page == kStore ? "XboxFive  -  Local Store / Import" :
        M.page == kAbout ? "About XboxFive" :
        "XboxFive  -  Quick menu";
    dl->AddText(pos, IM_COL32(120, 220, 90, 255), menuTitle);
    pos.y += rowH * 1.5f;
    if (M.page == kGames) {
        if (M.games.empty()) {
            dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(220, 220, 220, 255),
                        "No .iso files in /data/xemu/games");
        }
        const int visible = std::max(1, (int)((screen.y - pos.y - 120.0f) / rowH));
        const int first = std::max(0, std::min(M.gameRow - visible / 2,
                                               std::max(0, (int)M.games.size() - visible)));
        for (int i = first; i < (int)M.games.size() && i < first + visible; i++) {
            DrawRow(dl, pos, width, M.games[i], i == M.gameRow);
            pos.y += rowH;
        }
    } else if (M.page == kStorageTypes) {
        static const char *const labels[] = {
            "MCPX Boot ROM  (512 bytes)",
            "Flash BIOS  (256 KiB or 1 MiB)",
            "Xbox HDD image"
        };
        for (int i = 0; i < 3; i++) {
            DrawRow(dl, pos, width, labels[i], i == M.storageRow);
            pos.y += rowH;
        }
        pos.y += rowH * 0.5f;
        dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(170, 190, 170, 255),
                    "BIOS folder: /data/xemu/bios");
        pos.y += rowH;
        dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(170, 190, 170, 255),
                    "HDD folder: /data/xemu/hdd");
    } else if (M.page == kStorageFiles) {
        const char *directory = StorageDirectory(M.storageKind);
        if (M.files.empty()) {
            std::string empty = std::string("No compatible files in ") + directory;
            dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(220, 220, 220, 255),
                        empty.c_str());
        } else {
            const int visible = std::max(1, (int)((screen.y - pos.y - 120.0f) / rowH));
            const int first = std::max(0, std::min(M.fileRow - visible / 2,
                                                   std::max(0, (int)M.files.size() - visible)));
            for (int i = first; i < (int)M.files.size() && i < first + visible; i++) {
                DrawRow(dl, pos, width, M.files[i], i == M.fileRow);
                pos.y += rowH;
            }
        }
        pos.y += rowH * 0.5f;
        std::string folder = std::string("Folder: ") + directory;
        dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(170, 190, 170, 255),
                    folder.c_str());
    } else if (M.page == kStore) {
        if (M.importFiles.empty()) {
            dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(220, 220, 220, 255),
                        "No ISO/XISO files found in the import folder");
        } else {
            const int visible = std::max(1, (int)((screen.y - pos.y - 220.0f) / rowH));
            const int first = std::max(0, std::min(M.importRow - visible / 2,
                                                   std::max(0, (int)M.importFiles.size() - visible)));
            for (int i = first; i < (int)M.importFiles.size() && i < first + visible; i++) {
                DrawRow(dl, pos, width, M.importFiles[i], i == M.importRow);
                pos.y += rowH;
            }
        }
        pos.y += rowH * 0.75f;
        dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(170, 210, 170, 255),
                    "Put your .iso / .xiso files here:");
        pos.y += rowH;
        dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(220, 240, 220, 255), kImportDir);
        pos.y += rowH;
        dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(170, 210, 170, 255),
                    "Cross imports the selected file into /data/xemu/games");
    } else if (M.page == kAbout) {
        dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32_WHITE,
                    "XboxFive - Original Xbox emulator frontend for PS4");
        pos.y += rowH * 1.5f;
        dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(180, 220, 180, 255),
                    "Emulation core: Xemu");
        pos.y += rowH;
        dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(180, 220, 180, 255),
                    "PS4 port and XboxFive integration: MATIOUS39");
        pos.y += rowH;
        dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(180, 220, 180, 255),
                    "github.com/MATIOUS39");
        pos.y += rowH * 1.5f;
        dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(180, 190, 180, 255),
                    "Cross or Circle returns to the XboxFive dashboard");
    } else if (M.page == kSettings) {
        static const int settingsRows[] = {
            kStorageRow, kScaling, kFilter, kShowFps, kShowStats,
            kCpuLayout, kResampler, kHrtf, kMonitor, kTlbIndex,
            kAutoProfile, kAot, kAotRecord, kProfileNow
        };
        const int count = (int)(sizeof(settingsRows) / sizeof(settingsRows[0]));
        for (int i = 0; i < count; i++) {
            DrawRow(dl, pos, width, RowText(settingsRows[i]), i == M.settingsRow);
            pos.y += rowH;
        }
        if (M.restartNote) {
            pos.y += rowH * 0.5f;
            dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(255, 200, 80, 255),
                        "Takes effect at the next start");
        }
    } else {
        for (int i = 0; i < kRowCount; i++) {
            DrawRow(dl, pos, width, RowText(i), i == M.row);
            pos.y += rowH;
        }
        if (M.restartNote) {
            pos.y += rowH * 0.5f;
            dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(255, 200, 80, 255),
                        "Takes effect at the next start");
        }
        pos.y += rowH;
        char line[96];
        snprintf(line, sizeof(line), "CPU %u MHz", ps4_kit_cpu_mhz());
        dl->AddText(ImVec2(pos.x + 16.0f, pos.y), IM_COL32(160, 160, 160, 255), line);
    }
    const char *hint =
        M.page == kGames ? "Cross: load   Circle: back" :
        M.page == kStorageTypes ? "D-pad: choose   Cross: open   Circle: back" :
        M.page == kStorageFiles ? "D-pad: choose file   Cross: save   Circle: back" :
        M.page == kStore ? "D-pad: choose   Cross: import   Triangle: rescan   Circle: Dashboard" :
        M.page == kAbout ? "Cross / Circle: Dashboard" :
        M.page == kSettings ? "D-pad: navigate   Cross: open/change   Left/Right: change   Circle: Dashboard" :
        "Cross: select   Left/Right: change   Circle: close   L3+R3: menu";
    dl->AddText(ImVec2(48.0f, screen.y - 72.0f), IM_COL32(160, 160, 160, 255), hint);
}
} // namespace

bool ps4_menu_open;

extern "C" void xemu_queue_notification(const char *msg)
{
    fprintf(stderr, "notification: %s\n", msg);
    Queue(msg, false);
}

extern "C" void xemu_queue_error_message(const char *msg)
{
    fprintf(stderr, "error: %s\n", msg);
    Queue(msg, true);
}

extern "C" void ps4_hud_process_sdl_event(const SDL_Event *event)
{
    (void)event;
}

/* the menu's actions that need the emulator: here, under the main loop lock */
extern "C" void ps4_hud_update(void)
{
    if (!M.loadPath.empty()) {
        const bool ok = ps4_load_disc(M.loadPath.c_str());
        Queue(ok ? (std::string("Disc: ") + DiscName()).c_str() : "Couldn't load the disc", !ok);
        M.loadPath.clear();
    }
    if (const char *pick = ps4_launcher_take_pick()) {
        const bool ok = ps4_launch_game(pick);
        Queue(ok ? (std::string("Starting ") + DiscName()).c_str() : "Couldn't start the game", !ok);
    }
    if (M.pause) {
        ps4_pause_emulation(true);
        M.pause = false;
    }
    if (M.eject) {
        ps4_eject_disc();
        M.eject = false;
    }
    if (M.reset) {
        ps4_request_reset();
        M.reset = false;
    }
    if (M.quit) {
        ps4_request_quit();
        M.quit = false;
    }
}

extern "C" void ps4_hud_open_games(void)
{
    ScanGames();
    M.page = kGames;
    M.dashboardGames = true;
    M.dashboardSettings = false;
    M.dashboardStore = false;
    M.dashboardAbout = false;
    ps4_menu_open = true;
}

extern "C" void ps4_hud_open_settings(void)
{
    M.page = kSettings;
    M.settingsRow = 0;
    M.dashboardSettings = true;
    M.dashboardGames = false;
    M.dashboardStore = false;
    M.dashboardAbout = false;
    M.restartNote = false;
    ps4_menu_open = true;
}

extern "C" void ps4_hud_open_store(void)
{
    M.page = kStore;
    M.importRow = 0;
    ScanImportFiles();
    M.dashboardStore = true;
    M.dashboardSettings = false;
    M.dashboardGames = false;
    M.dashboardAbout = false;
    ps4_menu_open = true;
}

extern "C" void ps4_hud_open_about(void)
{
    M.page = kAbout;
    M.dashboardAbout = true;
    M.dashboardStore = false;
    M.dashboardSettings = false;
    M.dashboardGames = false;
    ps4_menu_open = true;
}

extern "C" void ps4_hud_draw(void)
{
    const bool library = ps4_launcher_draw();
    if (!library) {
        DrawPerformance();
    }
    DrawSetupHelp();
    DrawMenu();
    DrawNotification();
}
