/* SPDX-License-Identifier: GPL-3.0-only
 * Compile-only target context and reachable record API size. Not a complete
 * device TLS implementation; no executable or certificate bundle produced. */
#include "tls_profile.h"
#ifndef MDMA_TLS_BUFFER_SIZE
#define MDMA_TLS_BUFFER_SIZE BR_SSL_BUFSIZE_MONO
#endif
#define TLS_POOL __attribute__((section(".pool"),aligned(4)))
br_ssl_client_context tls_client TLS_POOL;
br_x509_minimal_context tls_x509 TLS_POOL;
uint8_t tls_buffer[MDMA_TLS_BUFFER_SIZE] TLS_POOL;
int tls_start(const br_x509_trust_anchor *a,size_t n,const char *h,uint32_t days,uint32_t seconds,const uint8_t *seed)
{return radio_tls_begin(&tls_client,&tls_x509,a,n,tls_buffer,sizeof tls_buffer,h,1,days,seconds,1,seed,32);}
unsigned tls_state(void){return br_ssl_engine_current_state(&tls_client.eng);}
uint8_t *tls_receive_record(size_t *n){return br_ssl_engine_recvrec_buf(&tls_client.eng,n);}
void tls_receive_record_ack(size_t n){br_ssl_engine_recvrec_ack(&tls_client.eng,n);}
uint8_t *tls_send_record(size_t *n){return br_ssl_engine_sendrec_buf(&tls_client.eng,n);}
void tls_send_record_ack(size_t n){br_ssl_engine_sendrec_ack(&tls_client.eng,n);}
uint8_t *tls_receive_app(size_t *n){return br_ssl_engine_recvapp_buf(&tls_client.eng,n);}
void tls_receive_app_ack(size_t n){br_ssl_engine_recvapp_ack(&tls_client.eng,n);}
uint8_t *tls_send_app(size_t *n){return br_ssl_engine_sendapp_buf(&tls_client.eng,n);}
void tls_send_app_ack(size_t n){br_ssl_engine_sendapp_ack(&tls_client.eng,n);}
void tls_flush(void){br_ssl_engine_flush(&tls_client.eng,0);}
