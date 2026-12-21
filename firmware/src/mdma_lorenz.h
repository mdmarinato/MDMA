/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

/* Q9 coordinates, sigma 10, rho 28, beta 8/3. One bounded Euler step
 * per 128 DAC frames. dt ranges from 1/1024 to just under 1/128.
 * With |x|, |y|, |z| <= 32768 the largest product is below 1.55e9. */
typedef struct { int x,y,z; } Lorenz;
static inline int lorenz_bound(int x)
{
    return x>32768?32768:x< -32768?-32768:x;
}
static inline void lorenz_advance(Lorenz *v,unsigned speed)
{
    int x=v->x,y=v->y,z=v->z,dt=128+7*(int)(speed&127);
    int dx=10*(y-x);
    int dy=((x*(28*512-z))>>9)-y;
    int dz=((x*y)>>9)-8*z/3;
    v->x=lorenz_bound(x+((dx*dt)>>17));
    v->y=lorenz_bound(y+((dy*dt)>>17));
    v->z=lorenz_bound(z+((dz*dt)>>17));
}
