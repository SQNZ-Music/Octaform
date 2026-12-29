#include "SysexCodec.h"
#include <algorithm>
#include <cmath>
#include <cstring>
namespace okta::sysex {
const bool kMatrixEnumsVerified = false;
uint32_t crc32(const uint8_t* d, size_t n) { uint32_t c = 0xFFFFFFFFu; while (n--) { c ^= *d++; for (int i = 0; i < 8; ++i) c = c & 1 ? (c >> 1) ^ 0xEDB88320u : c >> 1; } return c; }
uint16_t crc16(const uint8_t* d, size_t n) { uint32_t c = 0; while (n--) { c ^= uint32_t(*d++) << 8; for (int i = 0; i < 8; ++i) c = c & 0x8000 ? ((c << 1) ^ 0x1021) & 0xFFFF : (c << 1) & 0xFFFF; } return uint16_t(c & 0x7F7F); }
Bytes pack7(const Bytes& in) { Bytes o; for (size_t i = 0; i < in.size(); i += 7) { size_t n = std::min<size_t>(7, in.size() - i); uint8_t c = 0; for (size_t k = 0; k < n; ++k) if (in[i + k] & 0x80) c |= uint8_t(1 << (6 - k)); o.push_back(c); for (size_t k = 0; k < n; ++k) o.push_back(in[i + k] & 0x7F); } return o; }
Bytes unpack7(const uint8_t* d, size_t n) { Bytes o; for (size_t i = 0; i < n; i += 8) for (size_t k = 1; k < 8 && i + k < n; ++k) o.push_back(uint8_t(d[i + k] | ((d[i] >> (7 - k)) & 1) << 7)); return o; }
static const char* B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
Bytes managerFrame(const Bytes& body) {
  uint32_t c = crc32(body.data(), body.size()); Bytes in{uint8_t(c), uint8_t(c >> 8), uint8_t(c >> 16), uint8_t(c >> 24)}; in.insert(in.end(), body.begin(), body.end());
  Bytes o{0xF0, 0, 0x20, 0x2B, 0, 0x6F};
  for (size_t i = 0; i < in.size(); i += 3) { uint32_t v = uint32_t(in[i]) << 16 | (i + 1 < in.size() ? in[i + 1] << 8 : 0) | (i + 2 < in.size() ? in[i + 2] : 0);
    o.push_back(uint8_t(B64[v >> 18])); o.push_back(uint8_t(B64[v >> 12 & 63])); o.push_back(i + 1 < in.size() ? uint8_t(B64[v >> 6 & 63]) : '='); o.push_back(i + 2 < in.size() ? uint8_t(B64[v & 63]) : '='); }
  o.push_back(0xF7); return o;
}
bool parseManagerFrame(const Bytes& f, Bytes& body) {
  static const uint8_t h[] = {0xF0, 0, 0x20, 0x2B, 0, 0x6F}; if (f.size() < 15 || std::memcmp(f.data(), h, 6) || f.back() != 0xF7 || (f.size() - 7) % 4) return false;
  Bytes r; for (size_t i = 6; i + 4 < f.size(); i += 4) { uint32_t v = 0; int pad = 0; for (int k = 0; k < 4; ++k) { char c = char(f[i + size_t(k)]); if (c == '=') { ++pad; v <<= 6; continue; } auto* p = std::strchr(B64, c); if (!p || !c || pad) return false; v = v << 6 | uint32_t(p - B64); }
    if (pad > 2) return false; r.push_back(uint8_t(v >> 16)); if (pad < 2) r.push_back(uint8_t(v >> 8)); if (pad < 1) r.push_back(uint8_t(v)); }
  if (r.size() < 6) return false; uint32_t c = r[0] | r[1] << 8 | r[2] << 16 | uint32_t(r[3]) << 24; if (c != crc32(r.data() + 4, r.size() - 4)) return false;
  body.assign(r.begin() + 4, r.end()); return true;
}
DumpReader::Result DumpReader::feed(const uint8_t* m, size_t n) {
  auto fail = [&](const char* e) { error = e; reset(); return Result::Error; };
  if (n < 23 || m[0] != 0xF0 || m[1] != 0 || m[2] != 0x20 || m[3] != 0x2B || m[4] != 0x31 || (m[8] != 4 && m[8] != 5)) return Result::Ignored;
  if (m[n - 1] != 0xF7) return fail("Unvollständige SysEx-Nachricht");
  size_t e = n - 12; uint16_t c = crc16(m + 9, e);
  if (m[9 + e] != (c & 0xFF) || m[10 + e] != (c >> 8)) return fail("Prüfsumme (CRC16) stimmt nicht");
  Bytes d = unpack7(m + 9, e); if (d.size() < 10) return fail("Paket zu kurz");
  int pc = d[4] | d[5] << 8, pi = d[6] | d[7] << 8; size_t len = size_t(d[8] | d[9] << 8);
  if (len != d.size() - 10 || pc < 1 || pi >= pc) return fail("Ungültiger Paketkopf");
  if (pi == 0) { buf.clear(); expected = 0; count = pc; }
  if (pi != expected || pc != count) return fail("Paketreihenfolge gestört");
  if (buf.size() + len > 10496 + 1048576) return fail("Dump zu groß");
  buf.insert(buf.end(), d.begin() + 10, d.end()); ++expected;
  if (expected < pc) return Result::Partial;
  bool multi = d[2] >= 8; if (!finish(d[2], d[3], multi)) return fail("Unerwartete Datenlänge");
  reset(); return Result::Complete;
}
bool DumpReader::finish(int bank, int prog, bool multi) {
  size_t s = multi ? 10496 : 5120; if (buf.size() < s) return false;
  Bytes seq(buf.begin() + long(s), buf.end());
  if (!seq.empty() && (seq.size() < 12 || (seq[0] | seq[1] << 8 | seq[2] << 16 | uint32_t(seq[3]) << 24) != seq.size())) return false;
  if (!multi) { out.push_back({Bytes(buf.begin(), buf.begin() + 5120), seq, bank, prog, 'S'}); return true; }
  out.push_back({Bytes(buf.begin() + 5376, buf.begin() + 10496), seq, bank, prog, 'U'}); out.push_back({Bytes(buf.begin() + 256, buf.begin() + 5376), {}, bank, prog, 'L'}); return true;
}
std::vector<Bytes> splitMessages(const Bytes& f) { std::vector<Bytes> r; for (size_t i = 0; i < f.size(); ++i) if (f[i] == 0xF0) { auto e = std::find(f.begin() + long(i), f.end(), 0xF7); if (e == f.end()) break; r.emplace_back(f.begin() + long(i), e + 1); i = size_t(e - f.begin()); } return r; }
std::vector<Bytes> writePatchDump(const Bytes& voice, const Bytes& seq, int bank, int prog, int product, size_t frag) {
  Bytes all = voice; all.insert(all.end(), seq.begin(), seq.end()); std::vector<Bytes> r; if (voice.size() != 5120 || all.size() % frag == 0) return r;
  size_t C = (all.size() + frag - 1) / frag;
  for (size_t i = 0; i < C; ++i) { size_t a = i * frag, l = std::min(frag, all.size() - a);
    Bytes d{uint8_t(seq.empty() ? 0 : 0x0E), 1, uint8_t(bank), uint8_t(prog), uint8_t(C), uint8_t(C >> 8), uint8_t(i), uint8_t(i >> 8), uint8_t(l), uint8_t(l >> 8)}; d.insert(d.end(), all.begin() + long(a), all.begin() + long(a + l));
    Bytes e = pack7(d); uint16_t c = crc16(e.data(), e.size()); Bytes m{0xF0, 0, 0x20, 0x2B, 0x31, uint8_t(product), uint8_t(i & 0x7F), 0, 4}; m.insert(m.end(), e.begin(), e.end()); m.push_back(uint8_t(c)); m.push_back(uint8_t(c >> 8)); m.push_back(0xF7); r.push_back(m); }
  return r;
}
static int16_t rd(const Bytes& b, int i) { return int16_t(uint16_t(b[size_t(i) * 2] | b[size_t(i) * 2 + 1] << 8)); }
static void wr(Bytes& b, int i, int v) { v = std::clamp(v, -32768, 32767); b[size_t(i) * 2] = uint8_t(v); b[size_t(i) * 2 + 1] = uint8_t(v >> 8); }
float estimateScale(const std::vector<Voice>& vs) {
  int mx = 0; for (auto& v : vs) for (auto& p : paramDefs()) if (p.index < kStructParams && p.unit == Unit::U128) mx = std::max(mx, std::abs(int(rd(v.data, p.index))));
  for (float s : {1.f, 8.f, 10.f, 64.f, 100.f}) if (mx <= int(128 * s)) return s;
  return mx / 128.f;
}
static float mulOf(const ParamDef& p, float scale) { return p.rawMul > 0 ? p.rawMul : scale; }
static bool isRouting(int i) { return (i >= OKTA_IX(Mod_Source_Num) && i < OKTA_IX(Macro_Depth)) || (i >= OKTA_IX(Macro_Target_Num) && i < OKTA_IX(Macro_Direct_Value)); }
void toPatch(const Voice& v, Patch& p, float scale) {
  p.init(); p.raw = v.data; p.rawSeq = v.seq; p.rawScale = scale;
  auto str = [&](size_t o, size_t n) { std::string s; for (size_t i = 0; i < n; ++i) { char c = char(v.data[o + i]); if (!c) break; s += (c >= 32 && c < 127) ? c : '?'; } while (!s.empty() && s.back() == ' ') s.pop_back(); return s; };
  p.name = str(offsetof(VoiceDump, Name), 20); p.author = str(offsetof(VoiceDump, Author), 20); p.category = str(offsetof(VoiceDump, Category), 20);
  for (size_t i = 0; i < 8; ++i) { auto s = str(offsetof(VoiceDump, macro_rename_patch_buffer) + i * 10, 10); if (!s.empty()) p.macroName[i] = s; }
  for (auto& d : paramDefs()) if (d.index < kStructParams) { if (isRouting(d.index) && !kMatrixEnumsVerified) continue; p.set(d.index, float(rd(v.data, d.index)) / mulOf(d, scale)); }
  p.rawValues.resize(kNumParams); for (int i = 0; i < kNumParams; ++i) p.rawValues[(size_t)i] = p.get(i);
}
bool fromPatch(const Patch& p, Bytes& out) {
  if (p.raw.size() != 5120 || p.rawValues.size() != size_t(kNumParams) || p.rawScale <= 0) return false;
  out = p.raw;
  for (auto& d : paramDefs()) if (d.index < kStructParams && p.get(d.index) != p.rawValues[(size_t)d.index]) { if (isRouting(d.index) && !kMatrixEnumsVerified) continue; wr(out, d.index, int(std::lround(p.get(d.index) * mulOf(d, p.rawScale)))); }
  return true;
}
}
