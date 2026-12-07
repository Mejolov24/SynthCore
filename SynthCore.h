#ifndef SynthCoreAFO_H
    #define SynthCoreAFO_H

#include <cmath>
#include "SQType.h"
#include "SynthCore_Types.h"

#define CLAMP(value, low, high) ((value) < (low) ? (low) : ((value) > (high) ? (high) : (value)))


class SynthCore{
    protected:
    uint16_t _sampling_rate;
    uint32_t rendered_samples = 0;

    void _setup(uint16_t sampling_rate){
        _sampling_rate = sampling_rate;
        init_oscillator_LUT();
    }

    class Oscillator {
        QTYPE _volume = 1;
        uint32_t phase = 0;
        uint32_t step_size = 0;
        QTYPE frecuency;

        public:

        void setVolume(QTYPE volume){_volume = volume;}
        QTYPE getFrequency() const{return frecuency;}

        void setFrequency(uint32_t hz, uint32_t sampling_rate) {
            step_size = (static_cast<uint64_t>(hz) << 32) / sampling_rate;
            frecuency = hz;
        }
        QTYPE getSample() const {
            uint32_t index = phase >> 20;
            int32_t lut_q16_raw = static_cast<int32_t>(lfo_lut[index].raw) << 4;
            QTYPE lut_sample = QTYPE::from_raw(lut_q16_raw);
            return lut_sample * _volume;
        }
        void tick(){phase += step_size;}
    };

    void init_oscillator_LUT(){
        const float scale = static_cast<float>(1 << 12);
        for (size_t i = 0; i < LFO_LUT_SIZE; i++){
            float angle = (static_cast<float>(i) / LFO_LUT_SIZE) * (M_PI * 2);

            Q_BIT_TYPE raw = static_cast<int16_t>(sin(angle) * scale);
            lfo_lut[i] = s16_q12_t::from_raw(raw);
        }
    }

    QTYPE calculateADSR(const ADSR& adsr, QTIME_T time_ms, QTIME_T duration_ms) {
        QTIME_T time = time_ms;
        QTIME_T duration = duration_ms;

        if (time >= duration){return QTYPE(0);}
        QTIME_T release_start = duration - adsr.release_ms;

        if (adsr.release_ms > QTIME_T(0) && time >= release_start) {
            QTIME_T progress = (time - release_start) / adsr.release_ms;
            progress = CLAMP(progress, QTIME_T(0), QTIME_T(1));

            return adsr.sustain_level * (QTIME_T(1) - progress);
        }
        // Attack
        if (adsr.attack_ms > QTIME_T(0) && time < adsr.attack_ms) {return time / adsr.attack_ms;}
        // Decay
        if (adsr.decay_ms > QTIME_T(0) && time < adsr.attack_ms + adsr.decay_ms) {
            QTIME_T progress = (time - adsr.attack_ms) / adsr.decay_ms;
            return QTYPE(1) + (adsr.sustain_level - QTYPE(1)) * progress;
        }
        return adsr.sustain_level;
    }

    uint32_t fast_noise() {
        static uint32_t state = 0xAD; // Seed, 0xAD for ADachi rei :>
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    class BiQuadFilter{
        QTYPE input_previous_0 = 0;  // x[n-1]
        QTYPE input_previous_1 = 0;  // x[n-2]
        QTYPE output_previous_0 = 0; // y[n-1]
        QTYPE output_previous_1 = 0; // y[n-2]

        // Coefficients
        QTYPE b0; // current input multiplier
        QTYPE b1; // previous input multiplier
        QTYPE b2; // previous input multiplier for 2 samples
        QTYPE a1; // previous output multiplier
        QTYPE a2; // previous output multiplier for 2 samples

        float w0;
        float a;


        QTYPE ApplyCoefficients(QTYPE input_current){
            QTYPE result = b0 * input_current + b1 * input_previous_0 + b2 * input_previous_1 - a1 * output_previous_0 - a2 * output_previous_1;
      
            input_previous_1 = input_previous_0;
            input_previous_0 = input_current;

            output_previous_1 = output_previous_0;
            output_previous_0 = result;

            return result;
        }

        void setupValues(float frequency, float sampling_rate, float quality){
            input_previous_0 = 0;
            input_previous_1 = 0;
            output_previous_0 = 0;
            output_previous_1 = 0;

            w0 = (M_PIf * 2) * (frequency / sampling_rate);
            a = sin(w0) / (2 * quality);
        }

        void SetLowpass(float frequency, float sampling_rate, float quality){
            setupValues(frequency,sampling_rate,quality);

            float a0 = 1.0 + a;
            a1 = (-2.0 * (cos(w0))) / a0;
            a2 = (1.0 - a) / a0;

            b0 = ((1.0 - cos(w0))/2.0) / a0;
            b1 = (1.0 - cos(w0)) / a0;
            b2 = b0;
        }

        void SetHighpass(float frequency, float sampling_rate, float quality){
            setupValues(frequency,sampling_rate,quality);

            float a0 = 1.0 + a;
            a1 = (-2.0 * (cos(w0))) / a0;
            a2 = (1.0 - a) / a0;

            b0 = ((1.0 + cos(w0))/2.0) / a0;
            b1 = -(1.0 + cos(w0)) / a0;
            b2 = b0;
        }

        void SetBandpass(float frequency, float sampling_rate, float quality){
            setupValues(frequency,sampling_rate,quality);

            float a0 = 1.0 + a;
            a1 = (-2.0 * (cos(w0))) / a0;
            a2 = (1.0 - a) / a0;

            b0 = a / a0;
            b1 = 0;
            b2 = -a / a0;
        }

    };

    public:

    float CentsToMult(float cents){return powf(2.0f, cents / 1200.0f);}
    float MidiToHz(uint8_t midi, uint8_t base_note, uint8_t EDO){return 440.0f * powf(2.0f, (float(midi) - float(base_note)) / float(EDO));}

    //please define a setup() and tick() function on the derived class!
};
#endif