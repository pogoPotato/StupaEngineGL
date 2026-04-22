#pragma once
//  STUPA Engine — AudioSystem v2.0


#include <string>
#include <unordered_map>
#include <vector>
#include <memory>
#include <optional>
#include <mutex>
#include <random>
#include <array>

#include "miniaudio/miniaudio.h"

namespace STUPA {

using AudioHandle = uint32_t;
static constexpr AudioHandle INVALID_AUDIO_HANDLE = 0;

//bus indices
enum class AudioBus : int { Master = 0, SFX = 1, Music = 2, UI = 3, COUNT = 4 };
static constexpr const char* k_busNames[] = { "Master", "SFX", "Music", "UI" };

//checks the meta data u will get this json only if u use STUPA_AUDIOLAB-- need to edit and export from this app to load 
struct AudioLabMeta {
    uint64_t    loopStart        = 0;
    uint64_t    loopEnd          = 0;
    float       defaultVolume    = 1.0f;
    float       randomPitchRange = 0.0f;   // semitones ±
    float       randomVolumeRange= 0.0f;   // dB ±
    uint32_t    sampleRate       = 0;
    uint32_t    channels         = 1;
    double      durationSeconds  = 0.0;

    bool hasLoop() const { return loopEnd > loopStart; }
};

//actual asset -- buffer 
struct SoundAsset {
    AudioHandle             handle     = INVALID_AUDIO_HANDLE;
    std::string             filePath;
    AudioLabMeta            meta;
    ma_audio_buffer_config  bufferConfig{};
    ma_audio_buffer         maBuffer{};
    std::vector<float>      pcmData;
    uint32_t                sampleRate = 44100;
    uint32_t                channels   = 1;
    uint64_t                frameCount = 0;
    bool                    loaded     = false;
};

//playback instance like the one currently playing -- tbh this shit also buggy just crashed the fucking engine mid when u try to play
struct SoundInstance {
    AudioHandle handle      = INVALID_AUDIO_HANDLE;
    AudioHandle assetHandle = INVALID_AUDIO_HANDLE;
    ma_sound    maSound{};
    bool        active      = false;
    bool        looping     = false;
    float       volume      = 1.0f;
    float       pitch       = 1.0f;
    AudioBus    bus         = AudioBus::SFX;
};

//all the optiosn for playback
struct PlayOptions {
    float       volume          = -1.0f;
    float       pitch           = 1.0f;
    bool        loop            = false;
    bool        useLoopRegion   = false;
    bool        randomizePitch  = false;
    bool        randomizeVolume = false;
    bool        spatial         = false;
    float       posX = 0, posY = 0, posZ = 0;
    AudioBus    bus             = AudioBus::SFX;
};

//state of bus
struct BusState {
    float volume  = 1.0f;
    bool  muted   = false;
    bool  soloed  = false;
};

//audio system 
class AudioSystem {
public:
    static AudioSystem& getInstance();

    bool    init();
    void    shutdown();
    void    update();

    //manage assets 
    AudioHandle load(const std::string& filePath);
    void        unload(AudioHandle handle);
    void        unloadAll();

    //plays the sound -- obsly donst work 
    AudioHandle play(AudioHandle assetHandle, const PlayOptions& opts = {});
    AudioHandle playOneShot(AudioHandle assetHandle, const PlayOptions& opts = {});
    void        stop(AudioHandle instanceHandle);
    void        stopAll();
    void        stopBus(AudioBus bus);
    void        pause(AudioHandle instanceHandle);
    void        resume(AudioHandle instanceHandle);
    void        pauseAll();
    void        resumeAll();

    //bus controll
    void    setBusVolume(AudioBus bus, float volume);
    float   getBusVolume(AudioBus bus) const;
    void    setBusMuted(AudioBus bus, bool muted);
    bool    getBusMuted(AudioBus bus) const;
    BusState& getBusState(AudioBus bus) { return m_buses[(int)bus]; }

    //main audio controller
    void    setMasterVolume(float volume);
    float   getMasterVolume() const { return m_buses[(int)AudioBus::Master].volume; }

    // idk what this is !!
    bool                isPlaying(AudioHandle instanceHandle) const;
    bool                isInitialized() const { return m_initialized; }
    const AudioLabMeta* getMeta(AudioHandle assetHandle) const;
    std::string         getFilePath(AudioHandle assetHandle) const;
    float               getDurationSeconds(AudioHandle assetHandle) const;
    float               getPlaybackPosition(AudioHandle instanceHandle) const;
    int                 getActiveInstanceCount() const;
    const std::unordered_map<AudioHandle, SoundAsset>& getAssets() const { return m_assets; }

    //for games baby u need sound from surrounding so 3d audio type shit
    void    setListenerPosition(float x, float y, float z);
    void    setListenerDirection(float x, float y, float z);

    AudioSystem(const AudioSystem&) = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;

private:
    AudioSystem();
    ~AudioSystem();

    AudioLabMeta loadSidecarJSON(const std::string& audioPath);
    bool         loadPCMIntoAsset(SoundAsset& asset);
    void         releaseStaleInstances();
    void         applyBusVolumes();
    AudioHandle  nextHandle();
    float        resolveEffectiveVolume(AudioBus bus, float baseVol) const;

    ma_engine   m_engine{};
    bool        m_initialized = false;

    std::unordered_map<AudioHandle, SoundAsset>    m_assets;
    std::unordered_map<AudioHandle, SoundInstance> m_instances;

    std::array<BusState, (int)AudioBus::COUNT> m_buses;
    AudioHandle     m_nextHandle = 1;
    mutable std::mutex m_mutex;
    std::mt19937    m_rng{ std::random_device{}() };
};

} // namespace 


// Put this in components.h or include it there.
// Keeping here for self-contained delivery.
namespace AudioSourceComp {
    enum class PlayMode { None, OnPlay, OnAwake };
}

struct AudioSource {
    std::string         filePath;
    STUPA::AudioHandle  assetHandle  = STUPA::INVALID_AUDIO_HANDLE;
    STUPA::AudioHandle  instHandle   = STUPA::INVALID_AUDIO_HANDLE;
    float               volume       = 1.0f;
    float               pitch        = 1.0f;
    bool                loop         = false;
    bool                spatial      = false;
    bool                playOnAwake  = false;
    STUPA::AudioBus     bus          = STUPA::AudioBus::SFX;

    // Runtime state
    bool                wasPlaying   = false;
    char                filePathBuf[512] = {};

    AudioSource() { filePathBuf[0] = '\0'; }
};