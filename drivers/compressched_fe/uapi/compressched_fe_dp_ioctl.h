/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * compressched_fe_dp_ioctl.h - UAPI ioctl interface for the Dynamic Partition
 * (DP) "acquire available resource" API on /dev/compressched_fe.
 *
 * This header is shared between the kernel driver (compressched_fe.ko) and
 * the userspace library (libcompressched).  Both sides include this file so
 * the ioctl magic byte, command numbers, and argument struct layouts are
 * guaranteed to be identical — no manual sync required.
 *
 * Kernel:    #include "uapi/compressched_fe_dp_ioctl.h"
 * Userspace: #include <compressched_fe_dp_ioctl.h>   (or via sysroot)
 *
 * The DP structs defined here mirror the PVM-side types from
 * compressched_client_dp_min.h and the PVM vhost wire-format structs
 * (compressched_avail_res_acquire_rx / compressched_avail_res_release_rx in
 * vhu_compressched_msg.h) using fixed-width kernel types so the layout is
 * unambiguous on all architectures.
 *
 * Layout MUST remain byte-for-byte identical to the PVM-side structs.
 */

#ifndef _UAPI_COMPRESSCHED_FE_DP_IOCTL_H
#define _UAPI_COMPRESSCHED_FE_DP_IOCTL_H

#include <linux/ioctl.h>
#include <linux/types.h>

/*
 * Re-use the same magic byte as the base ioctl header.
 * COMPRESSCHED_IOC_MAGIC is defined in compressched_fe_ioctl.h; include that
 * header before this one, or define it here if used standalone.
 */
#ifndef COMPRESSCHED_IOC_MAGIC
#define COMPRESSCHED_IOC_MAGIC  0xC5
#endif

/* ------------------------------------------------------------------ */
/* Constants (must match compressched_client_dp_min.h on the PVM side) */
/* ------------------------------------------------------------------ */

/** Maximum number of NSP DP group resources.
 *  Mirrors NUM_NSP_DP_GROUP_RESOURCE_MAX in compressched_client_dp_min.h. */
#define COMPRESSCHED_FE_DP_MAX_DOMAIN_IDS   64U

/** Trailing reserved[] size in every DP struct.
 *  Mirrors COMPRESSCHED_RESERVED_BYTES_DP in compressched_client_dp_min.h. */
#define COMPRESSCHED_FE_DP_RESERVED_BYTES   128U

/* ------------------------------------------------------------------ */
/* Acquire parameters                                                   */
/*                                                                      */
/* Flat, fixed-width representation of compressched_avail_res_param_t  */
/* (compressched_client_dp_min.h).                                      */
/*                                                                      */
/* Layout:                                                              */
/*   offset   0: priority              (__s32, 4 bytes)                 */
/*   offset   4: pad0                  (4 bytes, 8-byte align timeout)  */
/*   offset   8: timeout_us            (__s64, 8 bytes)                 */
/*   offset  16: requested_domain_id[] (__u32 × 64 = 256 bytes)        */
/*   offset 272: resource_count_mask   (__u64, 8 bytes)                 */
/*   offset 280: reserved[128]                                          */
/*   sizeof: 408                                                        */
/* ------------------------------------------------------------------ */

/**
 * struct compressched_ioctl_dp_param - DP acquire parameters
 * @priority:            [in] compressched_queue_priority enum value
 * @pad0:                explicit padding to 8-byte-align timeout_us
 * @timeout_us:          [in] acquire-wait timeout in microseconds
 *                            (0 = return immediately if nothing free)
 * @requested_domain_id: [in] candidate domain list; zero-terminated list for
 *                            specific domains, or all-zero for any domain
 * @resource_count_mask: [in] bitmap of acceptable core counts
 *                            (COMPRESSCHED_CORE_COUNT_MASK(n) = 1ULL << (n-1))
 * @reserved:            must be zero; forward-compatible growth
 */
struct compressched_ioctl_dp_param {
	__s32 priority;                                                /* offset   0 */
	__u32 pad0;                                                    /* offset   4 */
	__s64 timeout_us;                                              /* offset   8 */
	__u32 requested_domain_id[COMPRESSCHED_FE_DP_MAX_DOMAIN_IDS]; /* offset  16 */
	__u64 resource_count_mask;                                     /* offset 272 */
	__u8  reserved[COMPRESSCHED_FE_DP_RESERVED_BYTES];            /* offset 280 */
};                                                                 /* total: 408 */

/* ------------------------------------------------------------------ */
/* Acquire result                                                       */
/*                                                                      */
/* Flat, fixed-width representation of compressched_avail_res_result_t.*/
/*                                                                      */
/* Layout:                                                              */
/*   offset   0: token                 (__u32, 4 bytes)                 */
/*   offset   4: available_count       (__u32, 4 bytes)                 */
/*   offset   8: available_domain_id[] (__u32 × 64 = 256 bytes)        */
/*   offset 264: granted_duration_us   (__u64, 8 bytes)                 */
/*   offset 272: reserved[128]                                          */
/*   sizeof: 400                                                        */
/* ------------------------------------------------------------------ */

/**
 * struct compressched_ioctl_dp_result - DP acquire result
 * @token:               [out] reservation token; 0 on failure
 * @available_count:     [out] number of base resources actually reserved
 * @available_domain_id: [out] logical domain IDs of the reserved resources;
 *                             first available_count entries are valid
 * @granted_duration_us: [out] server-granted hold-duration window in
 *                             microseconds; 0 = watchdog disabled
 * @reserved:            reserved; forward-compatible growth
 */
struct compressched_ioctl_dp_result {
	__u32 token;                                                   /* offset   0 */
	__u32 available_count;                                         /* offset   4 */
	__u32 available_domain_id[COMPRESSCHED_FE_DP_MAX_DOMAIN_IDS]; /* offset   8 */
	__u64 granted_duration_us;                                     /* offset 264 */
	__u8  reserved[COMPRESSCHED_FE_DP_RESERVED_BYTES];            /* offset 272 */
};                                                                 /* total: 400 */

/* ------------------------------------------------------------------ */
/* ioctl argument structures                                           */
/* ------------------------------------------------------------------ */

/**
 * struct compressched_ioctl_avail_res_acquire_args
 *   - COMPRESSCHED_IOCTL_AVAIL_RES_ACQUIRE
 *
 * @handle:    [in]  registered client handle
 * @pad0:      explicit padding to 8-byte-align param
 * @param:     [in]  DP acquire parameters
 * @has_param: [in]  1 = param is valid and should be applied;
 *                   0 = use service defaults (param is ignored)
 * @pad:       explicit padding to 4-byte boundary; must be zero
 * @result:    [out] filled on success with token, available_count,
 *                   available_domain_id[], and granted_duration_us
 */
struct compressched_ioctl_avail_res_acquire_args {
	__u32                               handle;    /* [in]    4 bytes */
	__u32                               pad0;      /*         4 bytes */
	struct compressched_ioctl_dp_param  param;     /* [in]  408 bytes */
	__u8                                has_param; /* [in]    1 byte  */
	__u8                                pad[3];    /*         3 bytes */
	struct compressched_ioctl_dp_result result;    /* [out] 400 bytes */
};                                                 /* total: 820 bytes */

/**
 * struct compressched_ioctl_avail_res_release_args
 *   - COMPRESSCHED_IOCTL_AVAIL_RES_RELEASE
 *
 * @handle: [in] registered client handle (same as used for matching acquire)
 * @token:  [in] reservation token from the prior acquire result
 */
struct compressched_ioctl_avail_res_release_args {
	__u32 handle; /* [in] 4 bytes */
	__u32 token;  /* [in] 4 bytes */
};                /* total: 8 bytes */

/* ------------------------------------------------------------------ */
/* ioctl command numbers                                               */
/*                                                                      */
/* Numbers 14 and 15 are the next available slots after the base       */
/* ioctl header (compressched_fe_ioctl.h) which uses 1–13.             */
/* ------------------------------------------------------------------ */

/** Acquire available resources via the DP minimal API. */
#define COMPRESSCHED_IOCTL_AVAIL_RES_ACQUIRE \
	_IOWR(COMPRESSCHED_IOC_MAGIC, 14, \
	      struct compressched_ioctl_avail_res_acquire_args)

/** Release a DP reservation. */
#define COMPRESSCHED_IOCTL_AVAIL_RES_RELEASE \
	_IOW(COMPRESSCHED_IOC_MAGIC, 15, \
	     struct compressched_ioctl_avail_res_release_args)

#endif /* _UAPI_COMPRESSCHED_FE_DP_IOCTL_H */