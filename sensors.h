#ifndef PESTINHA_SENSORS_H
#define PESTINHA_SENSORS_H

typedef struct Sensors Sensors;

typedef struct {
    double work;
    double web;
    double novelty;
    double idle_seconds;
    double motion;
    double pointer_x;
    double pointer_y;
    double typing;
    double sound;
} SensorReading;

Sensors *sensors_open(void);
void sensors_close(Sensors *s);
void sensors_poll(Sensors *s, double now, SensorReading *out);

#endif
