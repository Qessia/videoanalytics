#pragma once

#include <cstdint>
#include <string>

#include <zmq.hpp>

namespace va {

// Address encoding mirrors the original Python implementation, where a source
// id is serialised as a 2-byte big-endian integer (id.to_bytes(2, 'big')) and
// decoded with int.from_bytes(address, 'big').
inline std::string encode_address(int id) {
    std::string s(2, '\0');
    s[0] = static_cast<char>((id >> 8) & 0xFF);
    s[1] = static_cast<char>(id & 0xFF);
    return s;
}

inline int decode_address(const std::string& s) {
    int value = 0;
    for (unsigned char c : s) {
        value = (value << 8) | c;
    }
    return value;
}

inline std::string to_string(const zmq::message_t& msg) {
    return std::string(static_cast<const char*>(msg.data()), msg.size());
}

}  // namespace va
