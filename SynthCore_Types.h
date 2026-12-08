#ifndef CORE_T_H
    #define CORE_T_H
    #include <stdint.h>
    
    #ifndef Q_BIT_TYPE
        #define Q_BIT_TYPE int32_t
        #endif
    #ifndef Q_FRAC_SIZE
        #define Q_FRAC_SIZE 16
        #endif
    
    #define QTYPE SQType<Q_BIT_TYPE, Q_FRAC_SIZE>
    #define QTIME_T SQType<uint32_t, 8>
    #define AudioType int16_t
    #define LFO_LUT_SIZE 4096 

    static s16_q12_t lfo_lut [LFO_LUT_SIZE];

    struct ADSR{
        QTIME_T attack_ms;
        QTIME_T decay_ms;
        QTIME_T sustain_level;
        QTIME_T release_ms;
    };

#endif