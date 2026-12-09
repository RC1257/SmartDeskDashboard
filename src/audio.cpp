#include <Arduino.h>
#include "audio.h"
#include <driver/i2s.h>
#include <math.h>

// MAX98357A amplifier connections
#define I2S_DIN   38
#define I2S_BCLK  39
#define I2S_LRC   40

#define SAMPLE_RATE 16000
#define AMPLITUDE   12000

static bool audioInitialized = false;
static uint8_t audioVolume = 100;

struct Note
{
    uint16_t frequency;
    uint16_t duration;
};

static const Note startupSound[] = {
    {523, 140},
    {0, 30},
    {659, 140},
    {0, 30},
    {784, 240}
};

static const Note notificationSound[] = {
    {659, 100},
    {0, 40},
    {880, 180}
};

static const Note alarmSound[] = {
    {698, 200},
    {0, 100},
    {698, 200},
    {0, 500}
};

static const Note* currentSound = nullptr;
static size_t noteCount = 0;
static size_t currentNote = 0;
static uint32_t samplesPlayed = 0;
static bool repeatSound = false;

void initAudio()
{
    Serial.println("Starting audio initialization...");

    i2s_config_t i2s_config = {};

    i2s_config.mode =
        (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);

    i2s_config.sample_rate = SAMPLE_RATE;
    i2s_config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    i2s_config.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    i2s_config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    i2s_config.intr_alloc_flags = 0;
    i2s_config.dma_buf_count = 8;
    i2s_config.dma_buf_len = 64;
    i2s_config.use_apll = false;
    i2s_config.tx_desc_auto_clear = true;

    Serial.println("Installing I2S driver...");

    esp_err_t result = i2s_driver_install(
        I2S_NUM_1,
        &i2s_config,
        0,
        NULL
    );

    Serial.printf("I2S driver installation result: %d\n", result);

if (result != ESP_OK)
{
    return;
}

i2s_pin_config_t pin_config = {};

pin_config.mck_io_num = I2S_PIN_NO_CHANGE;
pin_config.bck_io_num = I2S_BCLK;
pin_config.ws_io_num = I2S_LRC;
pin_config.data_out_num = I2S_DIN;
pin_config.data_in_num = I2S_PIN_NO_CHANGE;

Serial.printf(
    "I2S pins: BCLK=%d, WS=%d, DIN=%d\n",
    pin_config.bck_io_num,
    pin_config.ws_io_num,
    pin_config.data_out_num
);

Serial.println("Configuring I2S pins...");

result = i2s_set_pin(I2S_NUM_1, &pin_config);

Serial.printf("I2S pin configuration result: %d\n", result);

if (result != ESP_OK)
{
    return;
}

Serial.println("Setting audio initialization flag...");

audioInitialized = true;

Serial.println("Audio initialization flag set successfully.");
Serial.println("Audio initialization test complete.");

}
static void startSound(
    const Note* sound,
    size_t count,
    bool repeat)
{

    if (!audioInitialized || audioVolume == 0)
    {
        return;
    }

    stopAudio();

    currentSound = sound;
    noteCount = count;
    currentNote = 0;
    samplesPlayed = 0;
    repeatSound = repeat;
}

void playStartupSound()
{
    startSound(
        startupSound,
        sizeof(startupSound) / sizeof(Note),
        false
    );
}

void playNotificationSound()
{
    startSound(
        notificationSound,
        sizeof(notificationSound) / sizeof(Note),
        false
    );
}

void playAlarmSound()
{
    startSound(
        alarmSound,
        sizeof(alarmSound) / sizeof(Note),
        true
    );
}

void updateAudio()
{
    if (!audioInitialized || currentSound == nullptr)
    {
        return;
    }

    const Note& note = currentSound[currentNote];

    uint32_t totalSamples =
        SAMPLE_RATE * note.duration / 1000;

    const int bufferSamples = 256;
    int16_t audioBuffer[bufferSamples * 2];

    uint32_t remaining = totalSamples - samplesPlayed;

    uint32_t count = remaining < bufferSamples
        ? remaining
        : bufferSamples;

    for (uint32_t i = 0; i < count; i++)
    {
        uint32_t position = samplesPlayed + i;

        float t = (float)position / SAMPLE_RATE;

        // Smooth the beginning and end of each note
        float envelope = 1.0f;
        const uint32_t fadeSamples = 80;

        if (position < fadeSamples)
        {
            envelope = (float)position / fadeSamples;
        }

        uint32_t endDistance =
            totalSamples - 1 - position;

        if (endDistance < fadeSamples)
        {
            float fade =
                (float)endDistance / fadeSamples;

            if (fade < envelope)
            {
                envelope = fade;
            }
        }

        int16_t sample = 0;

        if (note.frequency > 0)
        {
            sample = (int16_t)(
                AMPLITUDE *
                (audioVolume / 100.0f) *
                envelope *
                sinf(2.0f * PI * note.frequency * t)
            );
        }

        audioBuffer[i * 2] = sample;
        audioBuffer[i * 2 + 1] = sample;
    }

    size_t bytesWritten = 0;

    esp_err_t result = i2s_write(
        I2S_NUM_1,
        audioBuffer,
        count * 2 * sizeof(int16_t),
        &bytesWritten,
        0
    );

    samplesPlayed += bytesWritten /
        (2 * sizeof(int16_t));

    if (result != ESP_OK && result != ESP_ERR_TIMEOUT)
    {
        stopAudio();
        return;
    }

    if (samplesPlayed >= totalSamples)
    {
        samplesPlayed = 0;
        currentNote++;

        if (currentNote >= noteCount)
        {
            if (repeatSound)
            {
                currentNote = 0;
            }
            else
            {
                currentSound = nullptr;
            }
        }
    }
}

void setAudioVolume(uint8_t volume)
{
    audioVolume = (volume > 100) ? 100 : volume;

    if (audioVolume == 0)
    {
        stopAudio();
    }
}

void stopAudio()
{
    currentSound = nullptr;
    currentNote = 0;
    samplesPlayed = 0;
    repeatSound = false;

    if (audioInitialized)
    {
        i2s_zero_dma_buffer(I2S_NUM_1);
    }
}