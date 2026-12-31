/* SPDX-License-Identifier: GPL-3.0-only
 * Static, bounded user-facing failure labels. Never expose URL, certificate
 * contents, credentials, peer addresses or untrusted HTTP text. */
#ifndef MDMA_NATIVE_STATION_REASON_H
#define MDMA_NATIVE_STATION_REASON_H
#include "station_session.h"
static inline const char *nsr_label(const StationStatus *d)
{
    if(!d||d->phase!=NSD_FAILED)return 0;
    switch(d->error){
    case NSE_TRUST:return "TRUST NOT READY";
    case NSE_LEASE:return "WI-FI LEASE LOST";
    case NSE_IO:return "LOCAL I/O FAILURE";
    case NSE_PCM:return "PCM DECODE FAILURE";
    case NSE_FIRST_AUDIO:return "FIRST AUDIO TIMEOUT";
    case NSE_PREBUFFER:return "PREBUFFER TIMEOUT";
    case NSE_MEDIA_STALL:return "MEDIA STALLED";
    case NSE_ROUTE:
        switch(d->route_error){
        case SRE_LEASE:return "WI-FI LEASE LOST";
        case SRE_ARP:return "ARP TIMEOUT";
        case SRE_DNS_TIMEOUT:return "DNS TIMEOUT";
        case SRE_BUFFER:return "ROUTE BUFFER ERROR";
        case SRE_ISOLATED:return "ISOLATED LAN ONLY";
        default:return "NETWORK ROUTE ERROR";
        }
    case NSE_TLS:
        if(d->transport_error==TLE_TLS){
            switch(d->tls_error){
            case BR_ERR_X509_BAD_SERVER_NAME:return "CERT NAME MISMATCH";
            case BR_ERR_X509_NOT_TRUSTED:return "CERT NOT TRUSTED";
            case BR_ERR_X509_EXPIRED:return "CERT DATE INVALID";
            case BR_ERR_X509_TIME_UNKNOWN:return "CERT TIME UNKNOWN";
            default:return "TLS AUTH/PROTOCOL";
            }
        }
        switch(d->transport_error){
        case TLE_REDIRECT:return "REDIRECT BLOCKED";
        case TLE_RECORD_SIZE:return "TLS RECORD LIMIT";
        case TLE_TIMEOUT:return "NETWORK TIMEOUT";
        case TLE_TCP_RESET:return "CONNECTION RESET";
        case TLE_TRUNCATED:return "STREAM TRUNCATED";
        case TLE_HTTP:return "HTTP/MEDIA INVALID";
        case TLE_IO:return "TRANSPORT I/O ERROR";
        case TLE_STALE:return "STALE CONNECTION";
        default:return "TRANSPORT FAILURE";
        }
    default:return "STATION FAILED";
    }
}
#endif
