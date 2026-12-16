#pragma once

#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

namespace obelisk::state
{
enum class Language
{
    English = 0,
    PortugueseBR = 1,
    Spanish = 2,
    ChineseSimplified = 3,
    Japanese = 4
};

inline constexpr int kLanguageCount = 5;

enum class TextId
{
    // Main 7 knob tooltips
    TooltipTarget = 0,
    TooltipFloor,
    TooltipSpeed,
    TooltipMix,
    TooltipPerceptual,
    TooltipSidechain,
    TooltipOutput,

    // Main header / footer / fader tooltips
    TooltipAutoLearn,
    TooltipLiveMode,
    TooltipStudioMode,
    TooltipHelpToggle,
    TooltipSettingsMenu,
    TooltipAdvDrawer,
    TooltipAutoOff,
    TooltipAutoWrite,
    TooltipAutoRead,
    TooltipDirBoth,
    TooltipDirBoost,
    TooltipDirCut,
    TooltipScFollow,
    TooltipScDuck,
    TooltipRiderFader,

    // Oscilloscope tooltips
    TooltipScopeOut,
    TooltipScopeDiff,

    // Advanced drawer tooltips
    TooltipRangeMax,
    TooltipRangeMin,
    TooltipPauseGain,
    TooltipDetectorHp,
    TooltipDetectorLp,
    TooltipSidechainSpeed,
    TooltipIdleReturn,
    TooltipIdleHold,
    TooltipIdleGate,
    TooltipListenOff,
    TooltipListenDet,
    TooltipListenSc,
    TooltipCloseAdv,

    // Advanced drawer headings
    AdvHeadingTitle,
    AdvHeadingPause,
    AdvHeadingListen,

    // Preset & settings menus
    MenuCopyAB,
    MenuUndo,
    MenuRedo,
    MenuShowTooltips,
    MenuLanguage,
    MenuReportBug,
    MenuCopySystemInfo,
    MenuSupportDonate,

    Count
};

inline constexpr const char* kSupportUrl =
    "https://github.com/studioinsound-audio/monolith-rider";
inline constexpr const char* kBugReportBaseUrl =
    "https://github.com/studioinsound-audio/monolith-rider/issues/new";

struct SystemInfoContext
{
    juce::String version;
    juce::String formatName;
    double sampleRate = 0.0;
    int blockSize = 0;
    Language language = Language::English;
};

const char* languageCode(Language lang) noexcept;
juce::String languageNativeName(Language lang);
Language parseLanguageCode(const juce::String& code) noexcept;
bool isCjkLanguage(Language lang) noexcept;

juce::String getText(TextId id, Language lang);

juce::File getGlobalSettingsFile();
Language loadGlobalLanguagePreference() noexcept;
void saveGlobalLanguagePreference(Language lang) noexcept;
Language loadLanguagePreferenceFromFile(const juce::File& file) noexcept;
bool saveLanguagePreferenceToFile(const juce::File& file, Language lang) noexcept;

juce::String buildSystemInfoReport(const SystemInfoContext& ctx);
juce::URL buildBugReportUrl(const SystemInfoContext& ctx);
} // namespace obelisk::state
