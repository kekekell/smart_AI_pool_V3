#ifndef __KALMAN_FILTER_H
#define __KALMAN_FILTER_H

#include <stdint.h>

typedef struct {
    float Q;
    float R;
    float P;
    float K;
    float x;
} KalmanFilter1D_t;

void KalmanFilter_Init(KalmanFilter1D_t *kf, float q, float r, float p, float init_x);
float KalmanFilter_Update(KalmanFilter1D_t *kf, float measurement);

#endif
