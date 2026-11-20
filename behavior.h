#ifndef PESTINHA_BEHAVIOR_H
#define PESTINHA_BEHAVIOR_H

#include "conditioning.h"
#include "neuro.h"
#include "runtime_types.h"

#define ACCEPT_FORGIVE_HZ    12.0
#define CANTO_ENTER_HZ        3.0
#define CANTO_LEAVE_HZ        1.5
#define CARTAZ_PROTEST_HZ     3.0
#define CARTAZ_PROTEST_AFTER  8.0
#define PROTEST_REST_SECONDS 60.0

void face_force(FaceState *face, double now, int index, double seconds);
void behavior_update_emotion(Emotion *emotion, Behavior *behavior, FaceState *face, const Brain *brain, double now, double dt);
void behavior_update(Behavior *behavior, Drives *drives, ConditioningState *conditioning, const Brain *brain, double inputs[PESTINHA_CHANNELS], double now, double dt);

#endif
