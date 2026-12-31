/* SPDX-License-Identifier: GPL-3.0-only
 * Minimal actual freestanding helpers for diagnostic target link only.
 * No allocation, no fake success, no external runtime calls. */
#include <stddef.h>
#include <stdint.h>
void *memmove(void *d,const void *s,size_t n)
{
    unsigned char *a=d;const unsigned char *b=s;
    if((uintptr_t)a<=(uintptr_t)b){for(size_t i=0;i<n;i++)a[i]=b[i];}
    else{while(n){--n;a[n]=b[n];}}
    return d;
}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}
int strncmp(const char *a,const char *b,size_t n)
{while(n--){unsigned x=(unsigned char)*a++,y=(unsigned char)*b++;if(x!=y)return (int)x-(int)y;if(!x)return 0;}return 0;}
