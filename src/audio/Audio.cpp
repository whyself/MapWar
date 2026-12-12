#include "Audio.h"
#include <algorithm>
#include <cmath>
#ifdef _WIN32
#include <qt_windows.h>
#include <mmsystem.h>
#endif

namespace
{
constexpr double tau = 6.283185307179586;
double note(int midi)
{
    return 440 * std::exp2((midi - 69) / 12.0);
}
} // namespace

void Synth::play(VoiceType type, double hz, double gain, double life, double pan, double slide, double delay)
{
    // Keep the score audible even during simultaneous takedowns and phase changes.
    const auto used =
        std::count_if(voices.begin(), voices.end(), [this](const Voice &v) { return scoring == v.music; });
    if (used < (scoring ? 40 : 48))
        voices.push_back({type, hz, gain, life, pan, slide, -delay, 0, scoring});
}

// Eight bars in D minor pentatonic. Layers enter on the next eighth note.
void Synth::sequence(int scene)
{
    static constexpr int bass[] = {38, 34, 41, 36, 38, 34, 36, 33};
    static constexpr int melody[] = {74, 0,  81, 77, 0,  72, 69, 0,  70, 0, 0,  74, 77, 0,  81, 0,
                                     84, 0,  81, 0,  77, 74, 0,  72, 67, 0, 69, 72, 0,  0,  0,  0,
                                     62, 69, 74, 0,  77, 0,  81, 84, 86, 0, 0,  81, 77, 0,  74, 0,
                                     79, 0,  76, 72, 0,  67, 72, 0,  69, 0, 0,  76, 0,  73, 0,  0};
    const int i = beat++ % 64, step = i % 8, root = bass[i / 8];
    const bool combat = scene == 1 || scene == 2;
    const double eighth = scene == 2 ? .225 : combat ? .275 : .39;
    remaining = int(rate * eighth);
    scoring = true;
    if (!step)
    {
        for (int n : {0, 7, 12, 19})
            play(Pad, note(root + n), .092, 10 * eighth, n / 19.0 - .5);
        play(String, note(root + 12), .19, 1.8, -.4);
    }
    if (melody[i])
    {
        play(String, note(melody[i]), .145, 1.55, .24);
        if (step == 0)
            play(Bell, note(melody[i] + 12), .053, 2.4, -.4);
    }
    if (combat)
    {
        if (step == 0 || step == 4 || step == 3 || (scene == 2 && step == 7))
            play(Drum, step == 3 ? 85 : 51, step == 3 ? .16 : .34, .51, 0, 110);
        if (step % 2 || scene == 2)
            play(Wind, 0, .026, .065, -.3);
        play(String, note(root + (step % 3 == 0 ? 19 : 12)), .09, .29, -.2);
    }
    scoring = false;
}

void Synth::trigger(unsigned cues)
{
    auto has = [&](Cue c) { return cues & (1u << c); };
    if (has(Hover))
        play(String, 880, .075, .14);
    if (has(Choose))
    {
        play(String, 587, .27, .5);
        play(Bell, 880, .14, .7, .15, 0, .06);
    }
    if (has(Start) || has(Boss))
    {
        play(Drum, 42, .53, 1.55, 0, 124);
        play(Wind, 0, .26, 1.1);
    }
    if (has(Cut))
    {
        play(Wind, 0, .26, .13, .23);
        play(Drum, 151, .19, .14, -.08, 540);
    }
    if (has(Break) || has(Finish))
    {
        play(Drum, 38, .61, .95, 0, 260);
        play(Wind, 0, .38, .37);
        for (int j = 0; j < 5; ++j)
            play(Bell, 1810 - j * 282, .085, .41, -.65 + j * .3, 0, j * .021);
    }
    if (has(Streak) || has(Finish))
    {
        for (int j = 0; j < 4; ++j)
            play(String, note(74 + j * 5), .16, .68, -.33 + j * .22, 0, .064 * j);
    }
    if (has(Hit))
    {
        play(Wind, 0, .39, .175);
        play(Drum, 128, .35, .13, 0, 280);
        play(Bell, 1244, .08, .23);
    }
    if (has(Hurt))
    {
        play(Drum, 59, .42, .27, 0, 224);
        play(Wind, 0, .23, .19);
    }
    if (has(Dash))
    {
        play(Wind, 0, .42, .44, -.25);
        play(String, 290, .13, .32, .2, 1200);
    }
    if (has(Fuse))
    {
        for (int j = 0; j < 3; ++j)
            play(Bell, 640 + j * 160, .14, .14, 0, 0, j * .16);
    }
    if (has(Burst))
    {
        play(Drum, 45, .62, .78, 0, 180);
        play(Wind, 0, .55, .75);
    }
    if (has(Parry))
    {
        play(Bell, 1060, .26, .65);
        play(Bell, 1590, .17, .58);
    }
    if (has(Moon))
    {
        play(Drum, 39, .59, 1.2, 0, 200);
        play(Wind, 0, .26, .9);
        for (int j = 0; j < 5; ++j)
            play(Bell, note(62 + j * 7), .13, 1.3, .12 * j - .24, 0, j * .035);
    }
    if (has(Sweep))
    {
        play(Wind, 0, .35, .27, .15);
        play(String, 329, .18, .24, 0, 660);
    }
    if (has(Pierce))
    {
        play(Wind, 0, .26, .34);
        play(Bell, 1318, .07, .33, .3);
        play(String, 185, .22, .56, -.35, 1750);
    }
    if (has(Spirit))
    {
        play(Pad, 440, .08, .64, -.25, 200);
        play(Bell, 660, .067, .56);
    }
    if (has(Ready))
    {
        play(Bell, 880, .12, .75);
        play(Bell, 1320, .1, .68, .2, 0, .14);
    }
    if (has(Pickup))
        play(String, 1174, .11, .22, .12);
    if (has(Chain))
    {
        play(Bell, 1175, .145, .55, -.15);
        play(Bell, 1760, .105, .49, .15, 0, .085);
    }
    if (has(Death))
    {
        play(Pad, 73, .31, 2.5);
        play(Bell, 294, .25, 2, 0, 74);
    }
    if (has(Win) || has(Level))
    {
        const int notes[] = {74, 77, 81, 86, 89, 93, 98};
        for (int j = 0; j < (has(Win) ? 7 : 3); ++j)
            play(Bell, note(notes[j]), .18, 1.5, j * .1 - .3, 0, j * .105);
    }
}

void Synth::render(short *out, int frames, int scene, float music, float sfx, unsigned cues)
{
    if (sfx > 0)
        trigger(cues);
    for (int i = 0; i < frames; ++i)
    {
        if (remaining <= 0)
            sequence(scene);
        --remaining;
        envelope += (music - envelope) * .001;
        random = random * 1664525u + 1013904223u;
        noise += ((double(random) / 2147483648. - 1) - noise) * .4;
        double left = 0, right = 0, send = 0;
        for (auto &v : voices)
        {
            const double t = v.t;
            v.t += 1. / rate;
            if (t < 0 || t >= v.life)
                continue;
            const double f = t / v.life;
            v.phase += tau * (v.hz + (v.slide ? v.slide * std::exp(-32 * t) : 0)) / rate;
            const double p = v.phase;
            double x = 0;
            switch (v.type)
            {
            case Pad:
                x = (std::sin(p) + .6 * std::sin(p * 1.005)) * std::sin(f * 3.14159265);
                break;
            case String:
                x = (std::sin(p) + .43 * std::sin(2.002 * p) + .23 * std::sin(3.01 * p)) * std::exp(-5 * f);
                break;
            case Bell:
                x = (std::sin(p) + .28 * std::sin(2.72 * p) + .16 * std::sin(4.13 * p)) * std::exp(-5 * f);
                break;
            case Drum:
                x = (std::sin(p) + .24 * std::sin(1.56 * p) + noise * .3) * std::exp(-6 * f);
                break;
            case Wind:
                x = noise * std::min(1., f * 9) * (1 - f) * (1 - f);
                break;
            }
            x *= v.gain * std::min(1., t * 480) * std::min(1., (v.life - t) * 200);
            if (v.music)
                send += x;
            x *= v.music ? envelope : sfx;
            left += x * (1 - v.pan);
            right += x * (1 + v.pan);
        }
        auto &tail = echo[cursor];
        left += tail * envelope * .24;
        right += echo[(cursor + 1741) % echo.size()] * envelope * .23;
        tail = send + tail * .32;
        cursor = (cursor + 1) % echo.size();
        *out++ = short(29000 * std::tanh(left));
        *out++ = short(29000 * std::tanh(right));
    }
    voices.erase(std::remove_if(voices.begin(), voices.end(), [](auto &v) { return v.t >= v.life; }),
                 voices.end());
}

Audio::Audio(bool enable)
{
    if (enable)
        worker = std::thread(&Audio::output, this);
}
Audio::~Audio()
{
    quit = true;
    if (worker.joinable())
        worker.join();
}
void Audio::cue(const QString &name)
{
    static const QStringList names{"hover", "choose", "start", "hit",   "hurt",   "dash",
                                   "fuse",  "burst",  "parry", "level", "death",  "win",
                                   "boss",  "chain",  "moon",  "sweep", "spirit", "pierce",
                                   "ready", "pickup", "cut",   "break", "streak", "finish"};
    int index = names.indexOf(name);
    if (index >= 0 && effects > 0)
        pending.fetch_or(1u << index);
}
void Audio::mix(int mode, double bg, double fx)
{
    scene = mode;
    music = float(bg);
    effects = float(fx);
}

void Audio::render(Synth &synth, short *stereo, int frames)
{
    synth.render(stereo, frames, scene, music, effects, pending.exchange(0));
}

void Audio::output()
{
#ifdef _WIN32
    constexpr int frames = 512;
    WAVEFORMATEX fmt{WAVE_FORMAT_PCM, 2, Synth::rate, Synth::rate * 4, 4, 16, 0};
    HWAVEOUT device{};
    HANDLE ready = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    if (!ready)
        return;
    if (waveOutOpen(&device, WAVE_MAPPER, &fmt, DWORD_PTR(ready), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR)
    {
        CloseHandle(ready);
        return;
    }
    Synth synth;
    short data[4][frames * 2]{};
    WAVEHDR buffers[4]{};
    for (int i = 0; i < 4; ++i)
    {
        buffers[i].lpData = reinterpret_cast<char *>(data[i]);
        buffers[i].dwBufferLength = sizeof(data[i]);
        if (waveOutPrepareHeader(device, &buffers[i], sizeof(WAVEHDR)))
            quit = true;
    }
    for (unsigned i = 0; !quit; i = (i + 1) % 4)
    {
        auto &buf = buffers[i];
        while (!quit && (buf.dwFlags & WHDR_INQUEUE))
            WaitForSingleObject(ready, 25);
        if (quit)
            break;
        render(synth, data[i], frames);
        if (waveOutWrite(device, &buf, sizeof(buf)))
            break;
    }
    waveOutReset(device);
    for (auto &buf : buffers)
        waveOutUnprepareHeader(device, &buf, sizeof(buf));
    waveOutClose(device);
    CloseHandle(ready);
#endif
}
