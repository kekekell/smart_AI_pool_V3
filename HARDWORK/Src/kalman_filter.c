#include "kalman_filter.h"

void KalmanFilter_Init(KalmanFilter1D_t *kf, float q, float r, float p, float init_x)
{
    kf->Q = q;
    kf->R = r;
    kf->P = p;
    kf->x = init_x;
    kf->K = 0.0f;
}

float KalmanFilter_Update(KalmanFilter1D_t *kf, float measurement)
{
    kf->P = kf->P + kf->Q;

    kf->K = kf->P / (kf->P + kf->R);

    kf->x = kf->x + kf->K * (measurement - kf->x);

    kf->P = (1.0f - kf->K) * kf->P;

    return kf->x;
}
