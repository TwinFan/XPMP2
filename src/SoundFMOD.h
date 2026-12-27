/// @file       Sound.h
/// @brief      Sound for aircraft, based on the FMOD library
///
/// @note       If built with `INCLUDE_FMOD_SOUND=1` then
///             Audio Engine is FMOD Core API by Firelight Technologies Pty Ltd.
///             Understand FMOD [licensing](https://www.fmod.com/licensing) and
///             [attribution requirements](https://www.fmod.com/attribution) first!
///
/// @author     Birger Hoppe
/// @copyright  (c) 2022 Birger Hoppe
/// @copyright  Permission is hereby granted, free of charge, to any person obtaining a
///             copy of this software and associated documentation files (the "Software"),
///             to deal in the Software without restriction, including without limitation
///             the rights to use, copy, modify, merge, publish, distribute, sublicense,
///             and/or sell copies of the Software, and to permit persons to whom the
///             Software is furnished to do so, subject to the following conditions:\n
///             The above copyright notice and this permission notice shall be included in
///             all copies or substantial portions of the Software.\n
///             THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
///             IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
///             FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
///             AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
///             LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
///             OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
///             THE SOFTWARE.

#pragma once

// Only included if specified. Understand FMOD licensing and attribution first!
#if INCLUDE_FMOD_SOUND + 0 >= 1

namespace XPMP2 {

class SoundSystemFMOD;

/// Represents a sound file to be passed on to FMOD to be played
class SoundFMOD : public SoundFile {
protected:
    FMOD_SOUND* pSound = nullptr;   ///< FMOD sound object
    bool bLoaded = false;           ///< cached version of the sound's `openstate`
    
public:
    /// Constructor creates the FMOD sound object and initiates loading of the file
    SoundFMOD (SoundSystemFMOD* _pSndSys,
               const std::string& _filePath, bool _bLoop,
               float _coneDir, float _conePitch,
               float _coneInAngle, float _coneOutAngle, float _coneOutVol);
    /// Destructor removes the sound object
    ~SoundFMOD() override;
    
    /// Finished loading, ready to play?
    bool isReady () override;
    
    /// Return the FMOD sound
    FMOD_SOUND* GetSnd() const { return pSound; }
};


/// @brief Encapsulates direct access to the FMOD Sound System
class SoundSystemFMOD : public SoundSystem {
protected:
    static SoundSystemFMOD* me;                         ///< static pointer to myself
    FMOD_SYSTEM*            pFmodSystem = nullptr;      ///< FMOD system
    unsigned int            fmodVer = 0;                ///< FMOD version
    FMOD_CHANNELGROUP*      pChnGrp = nullptr;          ///< Our channel group that we place everything under
    bool                    bLowPass = false;           ///< Low Pass filter currently active?
public:
    /// @brief Constructor
    SoundSystemFMOD ();
    /// Destructor
    ~SoundSystemFMOD() override;
    
    /// @brief Loads a sound file so it becomes ready to play
    bool LoadSoundFile (const std::string& _sndName,
                        const std::string& _filePath, bool _bLoop,
                        float _coneDir, float _conePitch,
                        float _coneInAngle, float _coneOutAngle, float _coneOutVol) override;
    
    /// Use pre-v2 FMOD version structures?
    bool UsePreV2Fmod() { return fmodVer < 0x00020000; }
    /// Return the FMOD sound system
    FMOD_SYSTEM* GetSys() const { return pFmodSystem; }
    /// Return the FMOD version
    unsigned int GetVer() const { return fmodVer; }
    
    /// @brief Enables/disables FMOD logging
    /// @note FMOD Logging only works if linked to the `L` versions of the FMOD library
    void SoundLogEnable (bool bEnable = true);
    
    /// Play a new sound, returns an id for that sound
    uint64_t Play (const std::string& sndName, float vol, const Aircraft& ac) override;
    /// Stop the sound
    void Stop (uint64_t sndId) override;
    /// Update sound's position and orientation
    void SetPosOrientation (uint64_t sndId, const Aircraft& ac, bool bDoOrientation) override;
    
    /// Is the sound id available?
    bool IsValid (uint64_t sndId) override;
    
protected:
    /// Set low pass gain on all active sounds
    void SetLowPassGain (bool bOn);
    
    /// @brief Callback function for when sound ends, allows for internal bookkeeping
    static FMOD_RESULT F_CALLBACK ChnCB(FMOD_CHANNELCONTROL *channelcontrol,
                                        FMOD_CHANNELCONTROL_TYPE controltype,
                                        FMOD_CHANNELCONTROL_CALLBACK_TYPE callbacktype,
                                        void *commanddata1,
                                        void *commanddata2);
    
    /// @brief Callback function called by FMOD for logging purposes
    /// @note FMOD warns this can be called from any thread,
    ///       so strictly speaking we must not call `XPLMDebugString()`,
    ///       but so far it didn't hurt, and it should be debug builds only anyway.
    static FMOD_RESULT F_CALLBACK SoundLogCB(FMOD_DEBUG_FLAGS flags,
                                             const char * file,
                                             int line,
                                             const char * func,
                                             const char *message);
    
    /// Read SoundChannel from FMOD Channel's user data
    static uint64_t GetSndId (FMOD_CHANNEL* pFmodChn);
};

// In SDK400, these are defined in XPLMSound.h:
typedef XPLM_API FMOD_CHANNELGROUP* (f_XPLMGetFMODChannelGroup)(XPLMAudioBus audioType);

/// @brief Direct access to X-Plane's FMOD System
class SoundSystemFMOD_XP : public SoundSystemFMOD {
public:
    /// @brief Constructor, throws exception if X-Plane's FMOD sound system cannot be found
    SoundSystemFMOD_XP (f_XPLMGetFMODChannelGroup* pXPLMGetFMODChannelGroup);
    /// Destructor
    ~SoundSystemFMOD_XP() override;

    /// Set sound's volume
    void SetVolume (uint64_t sndId, float vol) override;
    /// Mute the sound (temporarily)
    void SetMute (uint64_t sndId, bool bMute) override;

    /// Any updates to be done at the end of the frame
    void Update () override;

    /// Set Master Volume, effectively a multiplicator to SetVolume()
    void SetMasterVolume () override;
    /// Mute all sounds (temporarily)
    void SetAllMute (bool bMute) override;
    
    /// Return possible audio devices: For X-Plane device, we don't interfere and only return "X-Plane"
    bool GetAudioDeviceName (int i, std::string& devName) const override;
    /// Set a specific audio device as the output device: For X-Plane, we only support "X-Plane" and don't actually interfere with X-Plane's output control
    bool SetAudioDevice (int i) override;
    /// Get currently active audio device index
    int GetActiveAudioDevice () const override;

protected:
    /// Update an individual channel's volume, taking mute status and master volume into account
    void ChnSetVol (const SoundChannel& chn);
    /// Update all channels' volume
    void AllChnSetVol ();
};

/// @brief Create a separate FMOD Instance
class SoundSystemFMODInstance : public SoundSystemFMOD {
public:
    /// @brief Constructor, throws exception if FMOD sound system cannot be initialized
    SoundSystemFMODInstance ();
    /// Destructor releases the FMOD instance
    ~SoundSystemFMODInstance() override;

    /// Set Master Volume on our channel group
    void SetMasterVolume () override;
    /// Mute all sounds (temporarily)
    void SetAllMute (bool bMute) override;
    
    /// Set sound's volume
    void SetVolume (uint64_t sndId, float vol) override;
    /// Mute the sound (temporarily)
    void SetMute (uint64_t sndId, bool bMute) override;
    
    /// Any updates to be done at the end of the frame
    void Update () override;
    
    /// Return list of possible audio devices
    bool GetAudioDeviceName (int i, std::string& devName) const override;
    /// Set a specific audio device as the output device, returns if it was found
    bool SetAudioDevice (int i) override;
    /// Get currently active audio device index
    int GetActiveAudioDevice () const override;
    
protected:
    /// @brief Helper functon to set FMOD settings
    /// @details Implemented as template function so it works with both
    ///          `FMOD_ADVANCEDSETTINGS` and `FMOD_10830_ADVANCEDSETTINGS`
    ///          for backwards compatibility with v1.8 of FMOD as used in XP11.
    template<class T_ADVSET>
    void SoundSetFmodSettings(T_ADVSET& advSet);
    
};

};  // namespace

#endif // INCLUDE_FMOD_SOUND
