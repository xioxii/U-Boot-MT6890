/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <debug.h>
#include <platform_def.h>
#include <mtk_gic_v3_main.h>
#include <secure_dp.h>
#include <secure_dp_custom.h>
#include <sej.h>
#include <xlat_tables_v2.h>

/* Mask of data */
#define MASK_KEY_LABEL              0xF0000
#define MASK_CIPHER_TYPE            0xF00
#define MASK_CIPHER_MODE            0xF0

/* Define of Type and Mode */
#define CIPHER_AES_128              0xA00
#define CIPHER_AES_192              0xB00
#define CIPHER_AES_256              0xC00
#define MODE_CBC                    0xA0
#define MODE_ECB                    0xF0

/* Get action from command */
#define CIPHER_TYPE_OF(cmd)    ((cmd) & MASK_CIPHER_TYPE)
#define CIPHER_MODE_OF(cmd)    ((cmd) & MASK_CIPHER_MODE)
#define KEY_LABEL_OF(cmd)      ((cmd) & MASK_KEY_LABEL)

struct cipher_status {
    bool key_status;
    bool is_first_page;
    uint8_t cipher_type;
    uint8_t cipher_mode;
};

/* cipher_status */
struct cipher_status g_status;
/* magic of header */
static const uint8_t gs_magic[SECDP_MAGIC_NUM] = SECDP_MAGIC;

bool sec_cmp(uint8_t *data1, const uint8_t *data2, uint32_t size) {
    int i = 0;
    for(i = 0; i < size; i++) {
        if (data1[i] != data2[i])
            return false;
    }
    return true;
}

uint32_t sec_data_protect_init(uint64_t flag)
{
    int offset = 0;

    /* Initialize status data */
    g_status.is_first_page = false;
    g_status.key_status = false;
    g_status.cipher_type = 0;
    g_status.cipher_mode = 0;

    switch (CIPHER_TYPE_OF(flag)) {
    case CIPHER_AES_128:
        g_status.cipher_type = SEJ_AES128;
        break;
    case CIPHER_AES_192:
        g_status.cipher_type = SEJ_AES192;
        break;
    case CIPHER_AES_256:
        g_status.cipher_type = SEJ_AES256;
        break;
    default:
        return ERR_SECDP_INVALID_CIPHER_TYPE;
    }

    switch (CIPHER_MODE_OF(flag)) {
    case MODE_CBC:
        g_status.cipher_mode = SEJ_CBC;
        break;
    case MODE_ECB:
        g_status.cipher_mode = SEJ_ECB;
        break;
    default:
        return ERR_SECDP_INVALID_CIPHER_TYPE;
    }

    offset = KEY_LABEL_OF(flag);
    if (offset < 0 || offset > 5)
        return ERR_SECDP_INVALID_LABEL;

    return sej_gen_key(offset);
}

uint32_t sec_data_protect_final()
{
    sej_clear();
    g_status.is_first_page = false;
    g_status.key_status = false;
    g_status.cipher_type = 0;
    g_status.cipher_mode = 0;

    return ERR_OK;
}

uint32_t sec_data_encrypt(uint64_t buffer_pa, uint64_t buffer_size,
            uint64_t data_size, uint64_t *out_size)
{
    uint32_t ret = 0;
    uint32_t err = 0;
    uint32_t page_size = 0;

    /* Compute page size of memory */
    page_size = ((buffer_size / PAGE_SIZE) + 1) * PAGE_SIZE;

    ret = mmap_add_dynamic_region((buffer_pa & ~(PAGE_SIZE_MASK)),
        (buffer_pa & ~(PAGE_SIZE_MASK)), page_size, MT_DEVICE | MT_RW | MT_NS);
    if (ret) {
        ERROR("%s mem map fail, ret = %d\n", __func__, ret);
        return ERR_SECDP_INVALID_STATUS;
    }

    /* flush dcache to make sure the data is correct */
    flush_dcache_range((buffer_pa & ~(PAGE_SIZE_MASK)),
        page_size);

    /* verify magic of packet header */
    if (g_status.is_first_page) {
        g_status.is_first_page = true;
        if (SECDP_MAGIC_NUM > 0) {
            if (data_size < SECDP_MAGIC_NUM) {
                ret = ERR_SECDP_VERIFY_HEADER_ERROR;
                goto end;
            }

            if (!sec_cmp((uint8_t *)buffer_pa, gs_magic, SECDP_MAGIC_NUM)) {
                ret = ERR_SECDP_VERIFY_HEADER_ERROR;
                goto end;
            }
        }
    }

    ret = sej_encrypt((uint8_t *)buffer_pa, data_size,
                g_status.cipher_mode, g_status.cipher_type);
    if (ret)
        goto end;

    /* Setup return length */
    *out_size = data_size;

    /* invert dacacahe to make sure return is correct */
    inv_dcache_range((buffer_pa & ~(PAGE_SIZE_MASK)),
                    page_size);

end:

    err = mmap_remove_dynamic_region((buffer_pa &
                                     ~(PAGE_SIZE_MASK)),
                                     page_size);
    if (err) {
        ERROR("%s mem unmap fail, ret = %d\n", __func__, err);
        return ERR_SECDP_INVALID_STATUS;
    }


    return ret;
}

uint32_t sec_data_decrypt(uint64_t buffer_pa, uint64_t buffer_size,
            uint64_t data_size, uint64_t *out_size)
{
    uint32_t ret = 0;
    uint32_t err = 0;
    uint32_t page_size = 0;

    /* compute page size of memory */
    page_size = ((buffer_size / PAGE_SIZE) + 1) * PAGE_SIZE;

    ret = mmap_add_dynamic_region((buffer_pa & ~(PAGE_SIZE_MASK)),
        (buffer_pa & ~(PAGE_SIZE_MASK)), page_size, MT_DEVICE | MT_RW | MT_NS);
    if (ret) {
        ERROR("%s mem map fail, ret = %d\n", __func__, ret);
        return ERR_SECDP_INVALID_STATUS;
    }

    /* flush dcache to make sure the data is correct */
    flush_dcache_range((buffer_pa & ~(PAGE_SIZE_MASK)),
                    page_size);


    ret = sej_decrypt((uint8_t *)buffer_pa, data_size,
                g_status.cipher_mode, g_status.cipher_type);
    if (ret)
        goto end;

    /* verify magic of packet header */
    if (g_status.is_first_page) {
        g_status.is_first_page = true;
        if (SECDP_MAGIC_NUM > 0) {
            if (data_size < SECDP_MAGIC_NUM) {
                ret = ERR_SECDP_VERIFY_HEADER_ERROR;
                goto end;
            }

            if (!sec_cmp((uint8_t *)buffer_pa, gs_magic, SECDP_MAGIC_NUM)) {
                ret = ERR_SECDP_VERIFY_HEADER_ERROR;
                goto end;
            }
        }
    }

    /* setup return length */
    *out_size = data_size;

    /* invert dacacahe to make sure return is correct */
    inv_dcache_range((buffer_pa & ~(PAGE_SIZE_MASK)),
                    page_size);

end:

    err = mmap_remove_dynamic_region((buffer_pa &
                                     ~(PAGE_SIZE_MASK)),
                                     page_size);
    if (err) {
        ERROR("%s mem unmap fail, ret = %d\n", __func__, err);
        return ERR_SECDP_INVALID_STATUS;
    }


    return ret;
}

