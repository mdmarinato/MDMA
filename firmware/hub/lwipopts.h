/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
/* IPv4/TCP only, foreground callbacks. The existing station still owns
 * association, DHCP, ARP and the optional UDP audio socket. */
#define NO_SYS 1
#define SYS_LIGHTWEIGHT_PROT 0
#define LWIP_SOCKET 0
#define LWIP_NETCONN 0
#define LWIP_DNS 0
#define LWIP_ETHERNET 0
#define LWIP_ARP 0
#define LWIP_UDP 0
#define LWIP_RAW 0
#define LWIP_ICMP 0
#define LWIP_IPV6 0
#define LWIP_STATS 0
#define LWIP_NOASSERT 1
#define LWIP_SINGLE_NETIF 1
#define LWIP_NETIF_LOOPBACK 0
#define LWIP_TIMERS 0
#define IP_REASSEMBLY 0
#define IP_FRAG 0
#define LWIP_TCP_TIMESTAMPS 0
#if __SIZEOF_POINTER__ == 8
#define MEM_ALIGNMENT 8
#else
#define MEM_ALIGNMENT 4
#endif
#define MEM_SIZE (24*1024)
#define MEMP_NUM_TCP_PCB 5
#define MEMP_NUM_TCP_PCB_LISTEN 1
#define MEMP_NUM_TCP_SEG 96
#define MEMP_NUM_PBUF 48
#define PBUF_POOL_SIZE 22
/* The radio transmit buffer holds 576 bytes including the 32 byte MAC
 * header. Keep SYN options and the standard TCP/IP headers within it. */
#define TCP_MSS 480
#define TCP_WND (20*TCP_MSS)
#define TCP_SND_BUF (30*TCP_MSS)
#define TCP_SND_QUEUELEN 96
#define TCP_OVERSIZE 0
#define TCP_QUEUE_OOSEQ 1
#define TCP_OOSEQ_MAX_PBUFS 10
#define LWIP_TCP_KEEPALIVE 0
