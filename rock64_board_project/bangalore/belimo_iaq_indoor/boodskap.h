    #ifndef _BOODSKAP_H
    #define _BOODSKAP_H

    #include "config.h"
    #include "cjson/cJSON.h"
    #include <time.h>
    #include <stdio.h>


    void B_sensor(cJSON *root, uint8_t id, BelimoIAQ_Data *iaq_sen, time_t timestamp, char *id_str);

    #endif
