#pragma once
#include <QObject>
#include <atomic>
#include <thread>
#include <array>
#include <vector>

// The synth is independent of the output device so the exact mix can be tested offline.
class Synth
{
  public:
    static constexpr int rate = 44100;
    enum Cue
    {
        Hover,
        Choose,
        Start,
        Hit,
        Hurt,
        Dash,
        Fuse,
        Burst,
        Parry,
        Level,
        Death,
        Win,
        Boss,
        Chain,
        Moon,
        Sweep,
        Spirit,
        Pierce,
        Ready,
        Pickup,
        Cut,
        Break,
        Streak,
        Finish,
        Count
    };
    void render(short *stereo, int frames, int scene, float music, float sfx, unsigned cues);

  private:
    enum VoiceType
    {
        String,
        Pad,
        Bell,
        Drum,
        Wind
    };
    struct Voice
    {
        VoiceType type;
        double hz, gain, life, pan, slide, t = 0, phase = 0;
        bool music;
    };
    void play(VoiceType type, double hz, double gain, double life, double pan = 0, double slide = 0,
              double delay = 0);
    void sequence(int scene);
    void trigger(unsigned cues);
    std::vector<Voice> voices;
    std::array<double, 15811> echo{};
    unsigned random = 72581, beat = 0, cursor = 0;
    int remaining = 0;
    bool scoring = false;
    double envelope = 0, noise = 0;
};

class Audio : public QObject
{
    Q_OBJECT
  public:
    explicit Audio(bool enable = true);
    ~Audio() override;
    void render(Synth &synth, short *stereo, int frames);
    Q_INVOKABLE void cue(const QString &name);
    Q_INVOKABLE void mix(int mode, double bg, double fx);

  private:
    void output();
    std::atomic<bool> quit{false};
    std::atomic<int> scene{0};
    std::atomic<float> music{0}, effects{0};
    std::atomic<unsigned> pending{0};
    std::thread worker;
};
