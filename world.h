#ifndef PESTINHA_WORLD_H
#define PESTINHA_WORLD_H

#include "runtime_types.h"

WorldSnapshot world_snapshot(double now, const Drives *drives, const Emotion *emotion, const Behavior *behavior, int current_goal);
double event_attention(const Event *event, const WorldSnapshot *snapshot, const WorldModel *model);
void world_model_observe(WorldModel *model, int from_context, EventType event, int to_context);
double world_model_confidence(const WorldModel *model, int context, EventType event);
int world_model_predict(const WorldModel *model, int context, EventType event, double *confidence);

#endif
