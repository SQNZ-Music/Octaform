#pragma once
#include "Params.h"
#include <string>
#include <vector>
namespace okta::sysex {
using Bytes = std::vector<uint8_t>;
uint32_t crc32(const uint8_t*, size_t);  // reflected 0xEDB88320, init FFFFFFFF, no final xor
uint16_t crc16(const uint8_t*, size_t);  // 0x1021, init 0, masked 0x7F7F
Bytes pack7(const Bytes&); Bytes unpack7(const uint8_t*, size_t);
// Manager frame (USB CDC). Body starts with the 16 bit command.
Bytes managerFrame(const Bytes& body); bool parseManagerFrame(const Bytes& frame, Bytes& body);

struct Voice { Bytes data, seq; int bank = 0, program = 0; char part = 'S'; };
// Chapter 2: device dumps. Feed complete F0..F7 messages; finished voices are appended to `out`.
class DumpReader {
public:
  enum class Result { Ignored, Partial, Complete, Error };
  Result feed(const uint8_t* msg, size_t n);
  std::vector<Voice> out; std::string error;
  void reset() { buf.clear(); expected = 0; }
private:
  bool finish(int bank, int prog, bool multi);
  Bytes buf; int expected = 0, count = 0;
};
std::vector<Bytes> splitMessages(const Bytes& file);
std::vector<Bytes> writePatchDump(const Bytes& voice, const Bytes& seq, int bank, int prog, int productId = 2, size_t fragment = 3489);

// Raw structure <-> patch. Offsets are exact ; value scaling is estimated.
float estimateScale(const std::vector<Voice>&);
void toPatch(const Voice&, Patch&, float scale);
// Only allowed for patches that came from a dump: untouched parameters keep their original bytes.
bool fromPatch(const Patch&, Bytes& voice);
extern const bool kMatrixEnumsVerified;
}
