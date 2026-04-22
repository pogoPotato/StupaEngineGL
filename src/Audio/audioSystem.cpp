// AudioSystem.cpp - Audio management using miniaudio -- update still doesnt work?? idk whyyy

#define MA_IMPLEMENTATION
#include "miniaudio/miniaudio.h"
#include "audioSystem.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <iostream>
#include <cmath>
#include <algorithm>

namespace {

std::optional<double> jsonGetNumber(const std::string& json, const std::string& key) {
    std::string search = "\"" + key + "\"";
    auto pos = json.find(search);
    if (pos == std::string::npos) return std::nullopt;
    pos = json.find(':', pos + search.size());
    if (pos == std::string::npos) return std::nullopt;
    ++pos;
    while (pos < json.size() && std::isspace((unsigned char)json[pos])) ++pos;
    std::string numStr;
    while (pos < json.size() && (std::isdigit(json[pos]) || json[pos]=='.'||json[pos]=='-'||json[pos]=='e'||json[pos]=='E'||json[pos]=='+'))
        numStr += json[pos++];
    if (numStr.empty()) return std::nullopt;
    try { return std::stod(numStr); } catch (...) { return std::nullopt; }
}

std::string readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) return "";
    std::ostringstream ss; ss << f.rdbuf(); return ss.str();
}

float semitonesToPitch(float semitones) { return std::pow(2.0f, semitones / 12.0f); }
float dbToLinear(float db) { return std::pow(10.0f, db / 20.0f); }

} // anon

namespace STUPA {

AudioSystem& AudioSystem::getInstance() { static AudioSystem inst; return inst; }
AudioSystem::AudioSystem()  = default;
AudioSystem::~AudioSystem() { if (m_initialized) shutdown(); }

bool AudioSystem::init() {
    if (m_initialized) return true;

    ma_engine_config cfg = ma_engine_config_init();
    cfg.listenerCount = 1;
    ma_result r = ma_engine_init(&cfg, &m_engine);
    if (r != MA_SUCCESS) {
        std::cerr << "[AudioSystem] Init failed: " << ma_result_description(r) << "\n";
        return false;
    }

    // Default bus volumes
    for (auto& b : m_buses) { b.volume = 1.0f; b.muted = false; b.soloed = false; }

    m_initialized = true;
    std::cout << "[AudioSystem] Ready. SR=" << ma_engine_get_sample_rate(&m_engine) << "\n";
    return true;
}

void AudioSystem::shutdown() {
    if (!m_initialized) return;
    stopAll();
    for (auto& [h, inst] : m_instances)
        if (inst.active) ma_sound_uninit(&inst.maSound);
    m_instances.clear();
    for (auto& [h, a] : m_assets)
        if (a.loaded) ma_audio_buffer_uninit(&a.maBuffer);
    m_assets.clear();
    ma_engine_uninit(&m_engine);
    m_initialized = false;
}

void AudioSystem::update() {
    if (!m_initialized) return;
    std::lock_guard<std::mutex> lk(m_mutex);
    releaseStaleInstances();
}

// asset loading and management

AudioHandle AudioSystem::load(const std::string& filePath) {
    if (!m_initialized) return INVALID_AUDIO_HANDLE;
    for (auto& [h, a] : m_assets)
        if (a.filePath == filePath) return h;

    SoundAsset asset;
    asset.handle   = nextHandle();
    asset.filePath = filePath;
    asset.meta     = loadSidecarJSON(filePath);

    if (!loadPCMIntoAsset(asset)) {
        std::cerr << "[AudioSystem] Failed to load: " << filePath << "\n";
        return INVALID_AUDIO_HANDLE;
    }

    AudioHandle h = asset.handle;
    m_assets.emplace(h, std::move(asset));
    std::cout << "[AudioSystem] Loaded '" << filePath << "' -> handle " << h << "\n";
    return h;
}

void AudioSystem::unload(AudioHandle handle) {
    std::lock_guard<std::mutex> lk(m_mutex);
    auto it = m_assets.find(handle);
    if (it == m_assets.end()) return;
    for (auto& [ih, inst] : m_instances)
        if (inst.assetHandle == handle && inst.active) {
            ma_sound_stop(&inst.maSound);
            ma_sound_uninit(&inst.maSound);
            inst.active = false;
        }
    if (it->second.loaded) ma_audio_buffer_uninit(&it->second.maBuffer);
    m_assets.erase(it);
}

void AudioSystem::unloadAll() {
    std::vector<AudioHandle> hs;
    for (auto& [h, _] : m_assets) hs.push_back(h);
    for (auto h : hs) unload(h);
}

//play back 

AudioHandle AudioSystem::play(AudioHandle assetHandle, const PlayOptions& opts) {
    if (!m_initialized) return INVALID_AUDIO_HANDLE;
    std::lock_guard<std::mutex> lk(m_mutex);

    auto assetIt = m_assets.find(assetHandle);
    if (assetIt == m_assets.end() || !assetIt->second.loaded) return INVALID_AUDIO_HANDLE;
    SoundAsset& asset = assetIt->second;

    AudioHandle instHandle = nextHandle();
    SoundInstance& inst = m_instances[instHandle];
    inst.handle      = instHandle;
    inst.assetHandle = assetHandle;
    inst.active      = true;
    inst.looping     = opts.loop || (opts.useLoopRegion && asset.meta.hasLoop());
    inst.bus         = opts.bus;

    // Volume
    float vol = (opts.volume >= 0.0f) ? opts.volume : asset.meta.defaultVolume;
    if (opts.randomizeVolume && asset.meta.randomVolumeRange > 0.0f) {
        std::uniform_real_distribution<float> d(-asset.meta.randomVolumeRange, asset.meta.randomVolumeRange);
        vol *= dbToLinear(d(m_rng));
    }
    vol = std::clamp(vol, 0.0f, 2.0f) * resolveEffectiveVolume(opts.bus, 1.0f);
    inst.volume = vol;

    // Pitch being a bitch
    float pitch = opts.pitch;
    if (opts.randomizePitch && asset.meta.randomPitchRange > 0.0f) {
        std::uniform_real_distribution<float> d(-asset.meta.randomPitchRange, asset.meta.randomPitchRange);
        pitch *= semitonesToPitch(d(m_rng));
    }
    inst.pitch = pitch;

    ma_uint32 flags = MA_SOUND_FLAG_NO_SPATIALIZATION;
    if (opts.spatial)                                  flags &= ~MA_SOUND_FLAG_NO_SPATIALIZATION;
    if (std::abs(pitch - 1.0f) < 1e-4f && !opts.randomizePitch) flags |= MA_SOUND_FLAG_NO_PITCH;

    ma_result r = ma_sound_init_from_data_source(&m_engine, &asset.maBuffer, flags, nullptr, &inst.maSound);
    if (r != MA_SUCCESS) {
        m_instances.erase(instHandle);
        return INVALID_AUDIO_HANDLE;
    }

    ma_sound_set_volume(&inst.maSound, vol);
    if (std::abs(pitch - 1.0f) > 1e-4f) ma_sound_set_pitch(&inst.maSound, pitch);

    if (opts.useLoopRegion && asset.meta.hasLoop()) {
        ma_data_source_set_loop_point_in_pcm_frames(&asset.maBuffer, asset.meta.loopStart, asset.meta.loopEnd);
        ma_sound_set_looping(&inst.maSound, MA_TRUE);
    } else if (opts.loop) {
        ma_sound_set_looping(&inst.maSound, MA_TRUE);
    }

    if (opts.spatial) ma_sound_set_position(&inst.maSound, opts.posX, opts.posY, opts.posZ);

    ma_sound_start(&inst.maSound);
    return instHandle;
}

AudioHandle AudioSystem::playOneShot(AudioHandle assetHandle, const PlayOptions& opts) {
    PlayOptions o = opts; o.loop = false; o.useLoopRegion = false;
    return play(assetHandle, o);
}

void AudioSystem::stop(AudioHandle h) {
    std::lock_guard<std::mutex> lk(m_mutex);
    auto it = m_instances.find(h);
    if (it == m_instances.end() || !it->second.active) return;
    ma_sound_stop(&it->second.maSound);
    ma_sound_uninit(&it->second.maSound);
    it->second.active = false;
}

void AudioSystem::stopAll() {
    std::lock_guard<std::mutex> lk(m_mutex);
    for (auto& [h, inst] : m_instances)
        if (inst.active) { ma_sound_stop(&inst.maSound); ma_sound_uninit(&inst.maSound); inst.active = false; }
    m_instances.clear();
}

void AudioSystem::stopBus(AudioBus bus) {
    std::lock_guard<std::mutex> lk(m_mutex);
    for (auto& [h, inst] : m_instances)
        if (inst.active && inst.bus == bus) {
            ma_sound_stop(&inst.maSound);
            ma_sound_uninit(&inst.maSound);
            inst.active = false;
        }
}

void AudioSystem::pause(AudioHandle h) {
    std::lock_guard<std::mutex> lk(m_mutex);
    auto it = m_instances.find(h);
    if (it != m_instances.end() && it->second.active) ma_sound_stop(&it->second.maSound);
}

void AudioSystem::resume(AudioHandle h) {
    std::lock_guard<std::mutex> lk(m_mutex);
    auto it = m_instances.find(h);
    if (it != m_instances.end() && it->second.active) ma_sound_start(&it->second.maSound);
}

void AudioSystem::pauseAll() {
    std::lock_guard<std::mutex> lk(m_mutex);
    for (auto& [h, inst] : m_instances)
        if (inst.active) ma_sound_stop(&inst.maSound);
}

void AudioSystem::resumeAll() {
    std::lock_guard<std::mutex> lk(m_mutex);
    for (auto& [h, inst] : m_instances)
        if (inst.active) ma_sound_start(&inst.maSound);
}


float AudioSystem::resolveEffectiveVolume(AudioBus bus, float baseVol) const {
    float masterVol = m_buses[(int)AudioBus::Master].muted ? 0.f : m_buses[(int)AudioBus::Master].volume;
    float busVol    = (bus == AudioBus::Master || m_buses[(int)bus].muted) ? 0.f : m_buses[(int)bus].volume;
    return baseVol * masterVol * busVol;
}

void AudioSystem::setBusVolume(AudioBus bus, float vol) {
    m_buses[(int)bus].volume = std::clamp(vol, 0.f, 1.f);
    if (bus == AudioBus::Master)
        if (m_initialized) ma_engine_set_volume(&m_engine, m_buses[(int)AudioBus::Master].volume);
}

float AudioSystem::getBusVolume(AudioBus bus) const { return m_buses[(int)bus].volume; }
void  AudioSystem::setBusMuted(AudioBus bus, bool m) { m_buses[(int)bus].muted = m; }
bool  AudioSystem::getBusMuted(AudioBus bus) const   { return m_buses[(int)bus].muted; }

void AudioSystem::setMasterVolume(float v) { setBusVolume(AudioBus::Master, v); }

bool AudioSystem::isPlaying(AudioHandle h) const {
    std::lock_guard<std::mutex> lk(m_mutex);
    auto it = m_instances.find(h);
    return it != m_instances.end() && it->second.active && ma_sound_is_playing(&it->second.maSound);
}

const AudioLabMeta* AudioSystem::getMeta(AudioHandle h) const {
    auto it = m_assets.find(h); return it == m_assets.end() ? nullptr : &it->second.meta;
}

std::string AudioSystem::getFilePath(AudioHandle h) const {
    auto it = m_assets.find(h); return it == m_assets.end() ? "" : it->second.filePath;
}

float AudioSystem::getDurationSeconds(AudioHandle h) const {
    auto it = m_assets.find(h);
    if (it == m_assets.end() || it->second.sampleRate == 0) return 0.f;
    return (float)it->second.frameCount / (float)it->second.sampleRate;
}

float AudioSystem::getPlaybackPosition(AudioHandle instH) const {
    std::lock_guard<std::mutex> lk(m_mutex);
    auto it = m_instances.find(instH);
    if (it == m_instances.end() || !it->second.active) return 0.f;
    ma_uint64 pos = 0;
    ma_sound_get_cursor_in_pcm_frames(const_cast<ma_sound*>(&it->second.maSound), &pos);
    auto assetIt = m_assets.find(it->second.assetHandle);
    if (assetIt == m_assets.end() || assetIt->second.sampleRate == 0) return 0.f;
    return (float)pos / (float)assetIt->second.sampleRate;
}

int AudioSystem::getActiveInstanceCount() const {
    int n = 0;
    for (auto& [h, inst] : m_instances) if (inst.active) ++n;
    return n;
}

void AudioSystem::setListenerPosition(float x, float y, float z) {
    if (m_initialized) ma_engine_listener_set_position(&m_engine, 0, x, y, z);
}
void AudioSystem::setListenerDirection(float x, float y, float z) {
    if (m_initialized) ma_engine_listener_set_direction(&m_engine, 0, x, y, z);
}

//internal helpers

AudioLabMeta AudioSystem::loadSidecarJSON(const std::string& audioPath) {
    AudioLabMeta meta;
    std::string jsonPath = audioPath + ".json";
    if (!std::filesystem::exists(jsonPath)) {
        std::filesystem::path p(audioPath);
        jsonPath = p.replace_extension(".json").string();
    }
    if (!std::filesystem::exists(jsonPath)) return meta;
    std::string json = readFile(jsonPath);
    if (json.empty()) return meta;
    meta.loopStart         = (uint64_t)jsonGetNumber(json,"loopStart").value_or(0);
    meta.loopEnd           = (uint64_t)jsonGetNumber(json,"loopEnd").value_or(0);
    meta.defaultVolume     = (float)jsonGetNumber(json,"defaultVolume").value_or(1.0);
    meta.randomPitchRange  = (float)jsonGetNumber(json,"randomPitchRange").value_or(0);
    meta.randomVolumeRange = (float)jsonGetNumber(json,"randomVolumeRange").value_or(0);
    meta.sampleRate        = (uint32_t)jsonGetNumber(json,"sampleRate").value_or(0);
    meta.channels          = (uint32_t)jsonGetNumber(json,"channels").value_or(1);
    meta.durationSeconds   = jsonGetNumber(json,"durationSeconds").value_or(0);
    return meta;
}

bool AudioSystem::loadPCMIntoAsset(SoundAsset& asset) {
    ma_decoder_config decCfg = ma_decoder_config_init(ma_format_f32, 0, 0);
    ma_decoder decoder;
    ma_result r = ma_decoder_init_file(asset.filePath.c_str(), &decCfg, &decoder);
    if (r != MA_SUCCESS) return false;

    ma_uint64 frameCount;
    ma_decoder_get_length_in_pcm_frames(&decoder, &frameCount);
    asset.sampleRate = decoder.outputSampleRate;
    asset.channels   = decoder.outputChannels;
    asset.frameCount = frameCount;
    asset.pcmData.resize(frameCount * asset.channels);

    ma_uint64 framesRead;
    ma_decoder_read_pcm_frames(&decoder, asset.pcmData.data(), frameCount, &framesRead);
    asset.pcmData.resize(framesRead * asset.channels);
    asset.frameCount = framesRead;
    ma_decoder_uninit(&decoder);

    asset.bufferConfig = ma_audio_buffer_config_init(ma_format_f32, asset.channels, asset.frameCount, asset.pcmData.data(), nullptr);
    asset.bufferConfig.sampleRate = asset.sampleRate;

    r = ma_audio_buffer_init(&asset.bufferConfig, &asset.maBuffer);
    if (r != MA_SUCCESS) return false;

    asset.loaded = true;
    return true;
}

AudioHandle AudioSystem::nextHandle() { return m_nextHandle++; }

void AudioSystem::releaseStaleInstances() {
    for (auto it = m_instances.begin(); it != m_instances.end(); ) {
        auto& inst = it->second;
        if (inst.active && !ma_sound_is_playing(&inst.maSound)) {
            ma_sound_uninit(&inst.maSound);
            inst.active = false;
            it = m_instances.erase(it);
        } else ++it;
    }
}

} //namespace