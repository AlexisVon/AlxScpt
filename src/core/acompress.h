#ifndef _ALEXIS_COMPRESS_H_
#define _ALEXIS_COMPRESS_H_

#include "abase.h"
#include "abytes.h"

namespace alx {
    namespace compress {

        class ALXCORE_API encoder_lz4 {
        public:
            static bytes sexec(const bytes_view& _src, uint_16 _speed = 1);
            static bool sexec(const uint_8* _src, int_32 _size, bytes& _out, uint_16 _speed = 1);
        };

        class ALXCORE_API decoder_lz4 {
        public:
            static bytes sexec(const bytes_view& _src, int_32 _org_size);
            static bool sexec(const uint_8* _src, int_32 _size, int_32 _org_size, bytes& _out);
        };

    } // namespace compress
} // namespace alx

#endif
