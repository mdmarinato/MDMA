/* SPDX-License-Identifier: GPL-3.0-only
 * Explicit BearSSL 0.6 TLS 1.2 profile for a lab station. Only ephemeral
 * ECDHE + AES-128-GCM, RSA/ECDSA certificate signatures. No fallback,
 * unverified certificates, TLS 1.0, or application data before handshake.
 * Caller must provision authentic trust anchors, verified UTC time and
 * high-entropy seed from a qualified platform source. No FM-1 source yet. */
#ifndef MDMA_NATIVE_TLS_PROFILE_H
#define MDMA_NATIVE_TLS_PROFILE_H
#include "bearssl.h"
enum { RADIO_TLS_SMALL=4096+325 };
#ifdef MDMA_NATIVE_FULL_RECORD_LAB
enum { RADIO_TLS_SESSION_CAP=BR_SSL_BUFSIZE_MONO };
#else
enum { RADIO_TLS_SESSION_CAP=RADIO_TLS_SMALL };
#endif
static inline int radio_tls_anchors_valid(const br_x509_trust_anchor *anchors,size_t count)
{
#ifdef MDMA_TLS_P256_ONLY
    if(!anchors||!count||count>8)return 0;
#else
    if(!anchors||!count||count>8)return 0;
#endif
    for(size_t i=0;i<count;i++){
        const br_x509_trust_anchor *a=&anchors[i];
        if(!(a->flags&BR_X509_TA_CA)||!a->dn.data||!a->dn.len)return 0;
#ifdef MDMA_TLS_P256_ONLY
        if(a->pkey.key_type!=BR_KEYTYPE_EC||a->pkey.key.ec.curve!=BR_EC_secp256r1||
           !a->pkey.key.ec.q||a->pkey.key.ec.qlen!=65||a->pkey.key.ec.q[0]!=4)return 0;
#else
        if(a->pkey.key_type==BR_KEYTYPE_EC){
            const br_ec_public_key *k=&a->pkey.key.ec;
            size_t qlen=k->curve==BR_EC_secp256r1?65:k->curve==BR_EC_secp384r1?97:k->curve==BR_EC_secp521r1?133:0;
            if(!qlen||!k->q||k->qlen!=qlen||k->q[0]!=4)return 0;
        }else if(a->pkey.key_type==BR_KEYTYPE_RSA){
            const br_rsa_public_key *k=&a->pkey.key.rsa;
            if(!k->n||k->nlen<256||k->nlen>512||!k->n[0]||(k->nlen==256&&k->n[0]<128)||
                !k->e||!k->elen||k->elen>4)return 0;
            uint32_t e=0;for(size_t j=0;j<k->elen;j++)e=(e<<8)|k->e[j];
            if(e<3||!(e&1u))return 0;
        }else return 0;
#endif
    }
    return 1;
}
static inline int radio_tls_begin(br_ssl_client_context *cc,br_x509_minimal_context *xc,
        const br_x509_trust_anchor *anchors,size_t count,
        uint8_t *iobuf,size_t capacity,const char *host,
        int trusted_time,uint32_t days,uint32_t seconds,
        int trusted_entropy,const uint8_t *seed,size_t entropy_bytes)
{
    /* Narrow profile is restricted to P-256 ECDSA/SHA-256 chains and peers.
     * It is an explicit compatibility tradeoff, never a fallback. */
#ifdef MDMA_TLS_P256_ONLY
    static const uint16_t suites[]={BR_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256};
    const br_ec_impl *ec=&br_ec_p256_m15;
#else
    static const uint16_t suites[]={BR_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256,
                                    BR_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256};
    const br_ec_impl *ec=&br_ec_all_m15;
#endif
    if(!cc||!xc||!anchors||!count||count>32||!iobuf||capacity<RADIO_TLS_SMALL||
       capacity>BR_SSL_BUFSIZE_MONO||!host||!*host||!trusted_time||
       days<719528u||seconds>86400u||!trusted_entropy||!seed||entropy_bytes<32)return 0;
    if(!radio_tls_anchors_valid(anchors,count))return 0;
    size_t len=0;
    for(const unsigned char *p=(const unsigned char *)host;*p;p++){
        unsigned c=*p;
        if(++len>253||!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'))return 0;
    }
    br_ssl_client_zero(cc);
    br_ssl_engine_set_versions(&cc->eng,BR_TLS12,BR_TLS12);
    br_ssl_engine_set_suites(&cc->eng,suites,sizeof suites/sizeof suites[0]);
    br_ssl_engine_set_ec(&cc->eng,ec);
    br_ssl_engine_set_ecdsa(&cc->eng,br_ecdsa_i15_vrfy_asn1);
#ifndef MDMA_TLS_P256_ONLY
    br_ssl_engine_set_rsavrfy(&cc->eng,br_rsa_i15_pkcs1_vrfy);
#endif
    br_ssl_engine_set_hash(&cc->eng,br_sha256_ID,&br_sha256_vtable);
#ifndef MDMA_TLS_P256_ONLY
    br_ssl_engine_set_hash(&cc->eng,br_sha384_ID,&br_sha384_vtable);
    br_ssl_engine_set_hash(&cc->eng,br_sha512_ID,&br_sha512_vtable);
#endif
    br_ssl_engine_set_prf_sha256(&cc->eng,br_tls12_sha256_prf);
    br_ssl_engine_set_aes_ctr(&cc->eng,&br_aes_ct_ctr_vtable);
    br_ssl_engine_set_gcm(&cc->eng,&br_sslrec_in_gcm_vtable,&br_sslrec_out_gcm_vtable);
    br_ssl_engine_set_ghash(&cc->eng,br_ghash_ctmul32);
    br_x509_minimal_init(xc,&br_sha256_vtable,anchors,count);
    br_x509_minimal_set_hash(xc,br_sha256_ID,&br_sha256_vtable);
#ifndef MDMA_TLS_P256_ONLY
    br_x509_minimal_set_hash(xc,br_sha384_ID,&br_sha384_vtable);
    br_x509_minimal_set_hash(xc,br_sha512_ID,&br_sha512_vtable);
#endif
#ifndef MDMA_TLS_P256_ONLY
    br_x509_minimal_set_rsa(xc,br_rsa_i15_pkcs1_vrfy);
#endif
    br_x509_minimal_set_ecdsa(xc,ec,br_ecdsa_i15_vrfy_asn1);
    br_x509_minimal_set_minrsa(xc,256); /* 2048 bits */
    br_x509_minimal_set_time(xc,days,seconds);
    br_ssl_engine_set_x509(&cc->eng,&xc->vtable);
    br_ssl_engine_set_buffer(&cc->eng,iobuf,capacity,0);
    br_ssl_engine_inject_entropy(&cc->eng,seed,entropy_bytes);
    return br_ssl_client_reset(cc,host,0);
}
#endif
