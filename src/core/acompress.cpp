#include "acompress.h"
#include "lz4.h"

#include <limits>

using namespace alx;

bool compress::encoder_lz4::sexec(const uint_8* _src, int_32 _size, bytes& _out, uint_16 _speed) {
    if (!_src || _size <= 0 || _size > LZ4_MAX_INPUT_SIZE) return false;
    const int bound = LZ4_compressBound(static_cast<int>(_size));
    if (bound <= 0) return false;
    _out.resize(static_cast<size_t>(bound));
    const int written = LZ4_compress_fast(reinterpret_cast<const char*>(_src),
                                          reinterpret_cast<char*>(_out.data()),
                                          static_cast<int>(_size), bound,
                                          _speed ? static_cast<int>(_speed) : 1);
    if (written <= 0) {
        _out.clear();
        return false;
    }
    _out.resize(static_cast<size_t>(written));
    return true;
}

bytes compress::encoder_lz4::sexec(const bytes_view& _src, uint_16 _speed) {
    bytes out;
    if (_src.size() > static_cast<size_t>(std::numeric_limits<int_32>::max())) return out;
    sexec(_src.data(), static_cast<int_32>(_src.size()), out, _speed);
    return out;
}

bool compress::decoder_lz4::sexec(const uint_8* _src, int_32 _size, int_32 _org_size, bytes& _out) {
    if (!_src || _size <= 0 || _org_size <= 0) return false;
    _out.resize(static_cast<size_t>(_org_size));
    const int got = LZ4_decompress_safe(reinterpret_cast<const char*>(_src),
                                        reinterpret_cast<char*>(_out.data()),
                                        static_cast<int>(_size), static_cast<int>(_org_size));
    if (got < 0) {
        _out.clear();
        return false;
    }
    _out.resize(static_cast<size_t>(got));
    return true;
}

bytes compress::decoder_lz4::sexec(const bytes_view& _src, int_32 _org_size) {
    bytes out;
    if (_src.size() > static_cast<size_t>(std::numeric_limits<int_32>::max())) return out;
    sexec(_src.data(), static_cast<int_32>(_src.size()), _org_size, out);
    return out;
}
