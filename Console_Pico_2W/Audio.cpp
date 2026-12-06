#include "Audio.h"
#include <Arduino.h>

#define AUDIO_PIN 6

struct Note
{
    uint16_t frequency;
    uint16_t duration;
};

// ==================================================
// Geluiden
// ==================================================

const Note startupSound[] =
{
    {350, 80},
    {500, 80},
    {700, 120},
    {1000, 180}
};

const Note menuMoveSound[] =
{
    {700, 35}
};

const Note selectSound[] =
{
    {700, 80},
    {900, 120}
};

const Note backSound[] =
{
    {900, 70},
    {600, 110}
};

const Note pongBounceSound[] =
{
    {1100, 25}
};

const Note scoreSound[] =
{
    {600, 60},
    {800, 60},
    {1000, 150}
};

// ==================================================
// Huidige afspeelstatus
// ==================================================

const Note* currentSound = nullptr;

uint8_t currentNoteIndex = 0;
uint8_t currentSoundLength = 0;

unsigned long noteStartTime = 0;

bool soundPlaying = false;

// ==================================================
// Interne functie
// ==================================================

void playSound(
    const Note* sound,
    uint8_t soundLength
)
{
    if (sound == nullptr || soundLength == 0)
    {
        return;
    }

    noTone(AUDIO_PIN);

    currentSound = sound;
    currentSoundLength = soundLength;
    currentNoteIndex = 0;
    soundPlaying = true;

    noteStartTime = millis();

    tone(
        AUDIO_PIN,
        currentSound[0].frequency,
        currentSound[0].duration
    );
}

void updateAudio()
{
    if (!soundPlaying || currentSound == nullptr)
    {
        return;
    }

    unsigned long currentTime = millis();

    if (
        currentTime - noteStartTime
        < currentSound[currentNoteIndex].duration
    )
    {
        return;
    }

    noTone(AUDIO_PIN);

    currentNoteIndex++;

    if (currentNoteIndex >= currentSoundLength)
    {
        soundPlaying = false;
        currentSound = nullptr;
        currentSoundLength = 0;
        currentNoteIndex = 0;

        noTone(AUDIO_PIN);
        return;
    }

    noteStartTime = currentTime;

    tone(
        AUDIO_PIN,
        currentSound[currentNoteIndex].frequency,
        currentSound[currentNoteIndex].duration
    );
}

// ==================================================
// Publieke functies
// ==================================================

void initializeAudio()
{
    pinMode(AUDIO_PIN, OUTPUT);
    noTone(AUDIO_PIN);
}

void playStartupSound()
{
    playSound(
        startupSound,
        sizeof(startupSound) / sizeof(startupSound[0])
    );
}

void playMenuMoveSound()
{
    playSound(
        menuMoveSound,
        sizeof(menuMoveSound) / sizeof(menuMoveSound[0])
    );
}

void playSelectSound()
{
    playSound(
        selectSound,
        sizeof(selectSound) / sizeof(selectSound[0])
    );
}

void playBackSound()
{
    playSound(
        backSound,
        sizeof(backSound) / sizeof(backSound[0])
    );
}

void playPongBounceSound()
{
    playSound(
        pongBounceSound,
        sizeof(pongBounceSound) / sizeof(pongBounceSound[0])
    );
}

void playScoreSound()
{
    playSound(
        scoreSound,
        sizeof(scoreSound) / sizeof(scoreSound[0])
    );
}