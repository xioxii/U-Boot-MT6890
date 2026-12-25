#ifndef _AES_EXPORT_H_
#define _AES_EXPORT_H_

#include <stdint.h>

uint32_t aes128ctr(uint64_t aes_key_addr, uint64_t aes_iv_addr,
		   const uint8_t *in, uint32_t inlen, uint8_t *out);

#endif /* _AES_EXPORT_H_ */

