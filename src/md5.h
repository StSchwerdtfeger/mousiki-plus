// MD5 (RFC 1321) as 32 lower-case hex digits. Only for the request signature Last.fm asks for (api_sig, scrobble.h): MD5 is not a
// safe hash for anything that has to resist an attacker, and nothing else in Mousiki uses it. (tests: tests/test_scrobble.cpp, with
// the test vectors of the RFC)
#pragma once
#include <string>

namespace mousiki {

std::string md5_hex(const std::string& data);

}  // namespace mousiki
