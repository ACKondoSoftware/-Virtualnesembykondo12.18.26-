// VirtualNES 0.1.1 | A.C Kondo Solutions | C++17 + SDL2
// Opcode timing and palette from the supplied VirtualNES source.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;
using B = uint8_t;
using W = uint16_t;
constexpr unsigned palette[] = {
    0xff545454, 0xff001e74, 0xff081090, 0xff300088, 0xff440064, 0xff5c0030,
    0xff540400, 0xff3c1800, 0xff202a00, 0xff083a00, 0xff004000, 0xff003c00,
    0xff00323c, 0xff000000, 0xff000000, 0xff000000, 0xff989698, 0xff084cc4,
    0xff3032ec, 0xff5c1ee4, 0xff8814b0, 0xffa01464, 0xff982220, 0xff783c00,
    0xff545a00, 0xff287200, 0xff087c00, 0xff007628, 0xff006678, 0xff000000,
    0xff000000, 0xff000000, 0xffeceeec, 0xff4c9aec, 0xff787cec, 0xffb062ec,
    0xffe454ec, 0xffec58b4, 0xffec6a64, 0xffd48820, 0xffa0aa00, 0xff74c400,
    0xff4cd020, 0xff38cc6c, 0xff38b4cc, 0xff3c3c3c, 0xff000000, 0xff000000,
    0xffeceeec, 0xffa8ccec, 0xffbcbcec, 0xffd4b2ec, 0xffecaeec, 0xffecaed4,
    0xffecb4b0, 0xffe4c490, 0xffccd278, 0xffb4de78, 0xffa8e290, 0xff98e2b4,
    0xffa0d6e4, 0xffa0a2a0, 0xff000000, 0xff000000};
enum Op {
  ADC,
  AHX,
  ALR,
  ANC,
  AND,
  ARR,
  ASL,
  AXS,
  BCC,
  BCS,
  BEQ,
  BIT,
  BMI,
  BNE,
  BPL,
  BRK,
  BVC,
  BVS,
  CLC,
  CLD,
  CLI,
  CLV,
  CMP,
  CPX,
  CPY,
  DCP,
  DEC,
  DEX,
  DEY,
  EOR,
  INC,
  INX,
  INY,
  ISC,
  JMP,
  JSR,
  KIL,
  LAS,
  LAX,
  LDA,
  LDX,
  LDY,
  LSR,
  NOP,
  ORA,
  PHA,
  PHP,
  PLA,
  PLP,
  RLA,
  ROL,
  ROR,
  RRA,
  RTI,
  RTS,
  SAX,
  SBC,
  SEC,
  SED,
  SEI,
  SHX,
  SHY,
  SLO,
  SRE,
  STA,
  STX,
  STY,
  TAS,
  TAX,
  TAY,
  TSX,
  TXA,
  TXS,
  TYA,
  XAA
};
enum Mode {
  mabs,
  mabx,
  maby,
  macc,
  mimm,
  mimp,
  mind,
  mizx,
  mizy,
  mrel,
  mzp,
  mzpx,
  mzpy
};
constexpr struct Instruction {
  Op op;
  Mode mode;
  int cycles;
  bool penalty;
} table[] = {
    {BRK, mimp, 7, 0}, {ORA, mizx, 6, 1}, {KIL, mimp, 2, 0}, {SLO, mizx, 8, 0},
    {NOP, mzp, 3, 1},  {ORA, mzp, 3, 1},  {ASL, mzp, 5, 0},  {SLO, mzp, 5, 0},
    {PHP, mimp, 3, 0}, {ORA, mimm, 2, 1}, {ASL, macc, 2, 0}, {ANC, mimm, 2, 0},
    {NOP, mabs, 4, 1}, {ORA, mabs, 4, 1}, {ASL, mabs, 6, 0}, {SLO, mabs, 6, 0},
    {BPL, mrel, 2, 0}, {ORA, mizy, 5, 1}, {KIL, mimp, 2, 0}, {SLO, mizy, 8, 0},
    {NOP, mzpx, 4, 1}, {ORA, mzpx, 4, 1}, {ASL, mzpx, 6, 0}, {SLO, mzpx, 6, 0},
    {CLC, mimp, 2, 0}, {ORA, maby, 4, 1}, {NOP, mimp, 2, 1}, {SLO, maby, 7, 0},
    {NOP, mabx, 4, 1}, {ORA, mabx, 4, 1}, {ASL, mabx, 7, 0}, {SLO, mabx, 7, 0},
    {JSR, mabs, 6, 0}, {AND, mizx, 6, 1}, {KIL, mimp, 2, 0}, {RLA, mizx, 8, 0},
    {BIT, mzp, 3, 0},  {AND, mzp, 3, 1},  {ROL, mzp, 5, 0},  {RLA, mzp, 5, 0},
    {PLP, mimp, 4, 0}, {AND, mimm, 2, 1}, {ROL, macc, 2, 0}, {ANC, mimm, 2, 0},
    {BIT, mabs, 4, 0}, {AND, mabs, 4, 1}, {ROL, mabs, 6, 0}, {RLA, mabs, 6, 0},
    {BMI, mrel, 2, 0}, {AND, mizy, 5, 1}, {KIL, mimp, 2, 0}, {RLA, mizy, 8, 0},
    {NOP, mzpx, 4, 1}, {AND, mzpx, 4, 1}, {ROL, mzpx, 6, 0}, {RLA, mzpx, 6, 0},
    {SEC, mimp, 2, 0}, {AND, maby, 4, 1}, {NOP, mimp, 2, 1}, {RLA, maby, 7, 0},
    {NOP, mabx, 4, 1}, {AND, mabx, 4, 1}, {ROL, mabx, 7, 0}, {RLA, mabx, 7, 0},
    {RTI, mimp, 6, 0}, {EOR, mizx, 6, 1}, {KIL, mimp, 2, 0}, {SRE, mizx, 8, 0},
    {NOP, mzp, 3, 1},  {EOR, mzp, 3, 1},  {LSR, mzp, 5, 0},  {SRE, mzp, 5, 0},
    {PHA, mimp, 3, 0}, {EOR, mimm, 2, 1}, {LSR, macc, 2, 0}, {ALR, mimm, 2, 0},
    {JMP, mabs, 3, 0}, {EOR, mabs, 4, 1}, {LSR, mabs, 6, 0}, {SRE, mabs, 6, 0},
    {BVC, mrel, 2, 0}, {EOR, mizy, 5, 1}, {KIL, mimp, 2, 0}, {SRE, mizy, 8, 0},
    {NOP, mzpx, 4, 1}, {EOR, mzpx, 4, 1}, {LSR, mzpx, 6, 0}, {SRE, mzpx, 6, 0},
    {CLI, mimp, 2, 0}, {EOR, maby, 4, 1}, {NOP, mimp, 2, 1}, {SRE, maby, 7, 0},
    {NOP, mabx, 4, 1}, {EOR, mabx, 4, 1}, {LSR, mabx, 7, 0}, {SRE, mabx, 7, 0},
    {RTS, mimp, 6, 0}, {ADC, mizx, 6, 1}, {KIL, mimp, 2, 0}, {RRA, mizx, 8, 0},
    {NOP, mzp, 3, 1},  {ADC, mzp, 3, 1},  {ROR, mzp, 5, 0},  {RRA, mzp, 5, 0},
    {PLA, mimp, 4, 0}, {ADC, mimm, 2, 1}, {ROR, macc, 2, 0}, {ARR, mimm, 2, 0},
    {JMP, mind, 5, 0}, {ADC, mabs, 4, 1}, {ROR, mabs, 6, 0}, {RRA, mabs, 6, 0},
    {BVS, mrel, 2, 0}, {ADC, mizy, 5, 1}, {KIL, mimp, 2, 0}, {RRA, mizy, 8, 0},
    {NOP, mzpx, 4, 1}, {ADC, mzpx, 4, 1}, {ROR, mzpx, 6, 0}, {RRA, mzpx, 6, 0},
    {SEI, mimp, 2, 0}, {ADC, maby, 4, 1}, {NOP, mimp, 2, 1}, {RRA, maby, 7, 0},
    {NOP, mabx, 4, 1}, {ADC, mabx, 4, 1}, {ROR, mabx, 7, 0}, {RRA, mabx, 7, 0},
    {NOP, mimm, 2, 1}, {STA, mizx, 6, 0}, {NOP, mimm, 2, 1}, {SAX, mizx, 6, 0},
    {STY, mzp, 3, 0},  {STA, mzp, 3, 0},  {STX, mzp, 3, 0},  {SAX, mzp, 3, 0},
    {DEY, mimp, 2, 0}, {NOP, mimm, 2, 1}, {TXA, mimp, 2, 0}, {XAA, mimm, 2, 0},
    {STY, mabs, 4, 0}, {STA, mabs, 4, 0}, {STX, mabs, 4, 0}, {SAX, mabs, 4, 0},
    {BCC, mrel, 2, 0}, {STA, mizy, 6, 0}, {KIL, mimp, 2, 0}, {AHX, mizy, 6, 0},
    {STY, mzpx, 4, 0}, {STA, mzpx, 4, 0}, {STX, mzpy, 4, 0}, {SAX, mzpy, 4, 0},
    {TYA, mimp, 2, 0}, {STA, maby, 5, 0}, {TXS, mimp, 2, 0}, {TAS, maby, 5, 0},
    {SHY, mabx, 5, 0}, {STA, mabx, 5, 0}, {SHX, maby, 5, 0}, {AHX, maby, 5, 0},
    {LDY, mimm, 2, 1}, {LDA, mizx, 6, 1}, {LDX, mimm, 2, 1}, {LAX, mizx, 6, 1},
    {LDY, mzp, 3, 1},  {LDA, mzp, 3, 1},  {LDX, mzp, 3, 1},  {LAX, mzp, 3, 1},
    {TAY, mimp, 2, 0}, {LDA, mimm, 2, 1}, {TAX, mimp, 2, 0}, {LAX, mimm, 2, 1},
    {LDY, mabs, 4, 1}, {LDA, mabs, 4, 1}, {LDX, mabs, 4, 1}, {LAX, mabs, 4, 1},
    {BCS, mrel, 2, 0}, {LDA, mizy, 5, 1}, {KIL, mimp, 2, 0}, {LAX, mizy, 5, 1},
    {LDY, mzpx, 4, 1}, {LDA, mzpx, 4, 1}, {LDX, mzpy, 4, 1}, {LAX, mzpy, 4, 1},
    {CLV, mimp, 2, 0}, {LDA, maby, 4, 1}, {TSX, mimp, 2, 0}, {LAS, maby, 4, 1},
    {LDY, mabx, 4, 1}, {LDA, mabx, 4, 1}, {LDX, maby, 4, 1}, {LAX, maby, 4, 1},
    {CPY, mimm, 2, 0}, {CMP, mizx, 6, 1}, {NOP, mimm, 2, 1}, {DCP, mizx, 8, 0},
    {CPY, mzp, 3, 0},  {CMP, mzp, 3, 1},  {DEC, mzp, 5, 0},  {DCP, mzp, 5, 0},
    {INY, mimp, 2, 0}, {CMP, mimm, 2, 1}, {DEX, mimp, 2, 0}, {AXS, mimm, 2, 0},
    {CPY, mabs, 4, 0}, {CMP, mabs, 4, 1}, {DEC, mabs, 6, 0}, {DCP, mabs, 6, 0},
    {BNE, mrel, 2, 0}, {CMP, mizy, 5, 1}, {KIL, mimp, 2, 0}, {DCP, mizy, 8, 0},
    {NOP, mzpx, 4, 1}, {CMP, mzpx, 4, 1}, {DEC, mzpx, 6, 0}, {DCP, mzpx, 6, 0},
    {CLD, mimp, 2, 0}, {CMP, maby, 4, 1}, {NOP, mimp, 2, 1}, {DCP, maby, 7, 0},
    {NOP, mabx, 4, 1}, {CMP, mabx, 4, 1}, {DEC, mabx, 7, 0}, {DCP, mabx, 7, 0},
    {CPX, mimm, 2, 0}, {SBC, mizx, 6, 1}, {NOP, mimm, 2, 1}, {ISC, mizx, 8, 0},
    {CPX, mzp, 3, 0},  {SBC, mzp, 3, 1},  {INC, mzp, 5, 0},  {ISC, mzp, 5, 0},
    {INX, mimp, 2, 0}, {SBC, mimm, 2, 1}, {NOP, mimp, 2, 1}, {SBC, mimm, 2, 1},
    {CPX, mabs, 4, 0}, {SBC, mabs, 4, 1}, {INC, mabs, 6, 0}, {ISC, mabs, 6, 0},
    {BEQ, mrel, 2, 0}, {SBC, mizy, 5, 1}, {KIL, mimp, 2, 0}, {ISC, mizy, 8, 0},
    {NOP, mzpx, 4, 1}, {SBC, mzpx, 4, 1}, {INC, mzpx, 6, 0}, {ISC, mzpx, 6, 0},
    {SED, mimp, 2, 0}, {SBC, maby, 4, 1}, {NOP, mimp, 2, 1}, {ISC, maby, 7, 0},
    {NOP, mabx, 4, 1}, {SBC, mabx, 4, 1}, {INC, mabx, 7, 0}, {ISC, mabx, 7, 0},
};
// iNES banks in 8 KiB PRG and 1 KiB CHR units.
struct NES {
  vector<B> prg, chr;
  B ram[2048]{}, save[8192]{}, nt[4096]{}, pal[32]{}, oam[256]{};
  unsigned pixels[240][256]{};
  int mapper = 0, mirror = 0, bank = 0, cb = 0, ctl = 12, c0 = 0, c1 = 0,
      shift = 16, sel = 0, reg[8] = {0, 2, 4, 5, 6, 7, 0, 1};
  bool writable = false, four = false, irq = false, enable = false,
       reload = false;
  int count = 0, latch = 0;
  NES(string path) {
    ifstream f(path, ios::binary);
    B h[16];
    if (!f.read((char *)h, 16) || string((char *)h, 4) != "NES\032" || !h[4] ||
        (h[7] & 12) == 8)
      throw runtime_error("Expected an iNES 1.0 .nes file");
    mapper = (h[6] >> 4) | (h[7] & 240);
    if (mapper > 4 && mapper != 7 && mapper != 66)
      throw runtime_error("Unsupported mapper " + to_string(mapper));
    mirror = h[6] & 1;
    four = h[6] & 8;
    if (mapper == 7 || mapper == 1)
      mirror = 2;
    if (h[6] & 4)
      f.seekg(512, ios::cur);
    prg.resize(h[4] * 16384);
    writable = !h[5];
    chr.resize(max(1, int(h[5])) * 8192);
    if (!f.read((char *)prg.data(), prg.size()) ||
        (!writable && !f.read((char *)chr.data(), chr.size())))
      throw runtime_error("Truncated cartridge");
    pc = word(0xfffc);
  }
  int program(int a) {
    int k = (a >> 13) & 3, n = prg.size() / 8192;
    if (mapper == 4) {
      int b[] = {reg[6] & 63, reg[7] & 63, n - 2, n - 1};
      return b[k ^ ((sel & 64) && !(k & 1) ? 2 : 0)];
    }
    if (mapper == 7 || mapper == 66)
      return 4 * bank + k;
    if (mapper == 1 && !(ctl & 8))
      return 2 * (bank & 14) + k;
    if (mapper == 1 && !(ctl & 4))
      return k < 2 ? k : 2 * bank + k - 2;
    if (mapper == 1 || mapper == 2)
      return k < 2 ? 2 * bank + k : n - 4 + k;
    return k;
  }
  void change(int a, B d) {
    switch (mapper) {
    case 1:
      if (d & 128) {
        shift = 16;
        ctl |= 12;
        break;
      }
      {
        bool ready = shift & 1;
        shift = (shift >> 1) | ((d & 1) << 4);
        if (!ready)
          break;
        switch ((a >> 13) & 3) {
        case 0:
          ctl = shift;
          mirror = (ctl & 3) ^ 2;
          if ((ctl & 3) >= 2)
            mirror = 3 - (ctl & 3);
          break;
        case 1:
          c0 = shift;
          break;
        case 2:
          c1 = shift;
          break;
        default:
          bank = shift & 15;
        }
        shift = 16;
      }
      break;
    case 2:
      bank = d;
      break;
    case 3:
      cb = d;
      break;
    case 7:
      bank = d & 7;
      mirror = 2 + ((d >> 4) & 1);
      break;
    case 66:
      bank = (d >> 4) & 3;
      cb = d & 3;
      break;
    case 4:
      switch (a & 0xe001) {
      case 0x8000:
        sel = d;
        break;
      case 0x8001:
        reg[sel & 7] = d;
        break;
      case 0xa000:
        mirror = 1 - (d & 1);
        break;
      case 0xc000:
        latch = d;
        break;
      case 0xc001:
        reload = true;
        break;
      case 0xe000:
        enable = irq = false;
        break;
      case 0xe001:
        enable = true;
      }
    }
  }
  B &video(int a) {
    a &= 16383;
    if (a < 8192) {
      int k = a >> 10, b = cb * 8 + k;
      if (mapper == 1)
        b = (ctl & 16) ? 4 * (k < 4 ? c0 : c1) + (k & 3) : 4 * (c0 & 30) + k;
      if (mapper == 4) {
        if (sel & 128)
          k ^= 4;
        b = k < 4 ? (reg[k / 2] & 254) + (k & 1) : reg[k - 2];
      }
      return chr[(b * 1024 + (a & 1023)) % chr.size()];
    }
    if (a >= 0x3f00)
      return pal[a & ((a & 3) ? 31 : 15)];
    int k = (a >> 10) & 3;
    if (!four)
      k = mirror >= 2 ? mirror - 2 : mirror ? k & 1 : k >> 1;
    return nt[k * 1024 + (a & 1023)];
  }
  B ctrl = 0, mask = 0, status = 0, oa = 0, buf = 0, sx = 0, sy = 0, pad[2]{},
    keys[2]{};
  bool second = false, nmi = false, strobe = false;
  W va = 0;
  B r(W a) {
    if (a >= 32768)
      return prg[(program(a) * 8192 + (a & 8191)) % prg.size()];
    if (a < 2048 * 4)
      return ram[a & 2047];
    if (a < 16384) {
      switch (a & 7) {
      case 2: {
        B d = status;
        status &= 127;
        second = false;
        return d;
      }
      case 4:
        return oam[oa];
      case 7: {
        B d = video(va);
        bool direct = (va & 16383) >= 0x3f00;
        B result = direct ? d : buf;
        buf = direct ? video(va - 4096) : d;
        va += (ctrl & 4) ? 32 : 1;
        return result;
      }
      }
      return 0;
    }
    if (a >= 0x6000)
      return save[a & 8191];
    if (a == 0x4015) {
      B v = 0;
      for (int i = 0; i < 4; i++)
        if (length[i])
          v |= 1 << i;
      v |= (remaining ? 16 : 0) | (frameIRQ ? 64 : 0) | (dmcIRQ ? 128 : 0);
      frameIRQ = false;
      return v;
    }
    if (a == 0x4016 || a == 0x4017) {
      int k = a & 1;
      B d = strobe ? keys[k] : pad[k];
      pad[k] = (d >> 1) | 128;
      return 64 | (d & 1);
    }
    return 0;
  }
  int debt = 0;
  void w(W a, B d) {
    if (a >= 32768)
      change(a, d);
    else if (a >= 0x6000)
      save[a & 8191] = d;
    else if (a < 8192)
      ram[a & 2047] = d;
    else if (a < 16384)
      switch (a & 7) {
      case 0:
        if ((status & 128) && (d & 128) && !(ctrl & 128))
          nmi = true;
        ctrl = d;
        break;
      case 1:
        mask = d;
        break;
      case 3:
        oa = d;
        break;
      case 4:
        oam[oa++] = d;
        break;
      case 5:
        (second ? sy : sx) = d;
        second = !second;
        break;
      case 6:
        if (!second)
          va = (d & 63) << 8;
        else
          va = (va & 0xff00) | d;
        second = !second;
        break;
      case 7:
        if (writable || (va & 16383) >= 8192)
          video(va) = d;
        va += (ctrl & 4) ? 32 : 1;
        break;
      }
    else if (a == 0x4014) {
      for (int i = 0; i < 256; i++)
        oam[oa++] = r(d * 256 + i);
      debt += 513;
    } else if (a == 0x4016) {
      strobe = d & 1;
      copy(keys, keys + 2, pad);
    } else if (a == 0x4017) {
      frameControl = d;
      if (d & 64)
        frameIRQ = false;
    } else if (a <= 0x4015)
      soundWrite(a - 0x4000, d);
  }
  // 2A03 instruction interpreter
  B A = 0, X = 0, Y = 0, P = 36, S = 253;
  W pc = 0;
  B fetch() { return r(pc++); }
  W word(W a) {
    B lo = r(a);
    return lo + 256 * r(a + 1);
  }
  void push(B b) { ram[256 + S--] = b; }
  B pop() { return ram[256 + (++S)]; }
  void flag(int f, bool b) { P = b ? P | f : P & ~f; }
  B nz(B v) {
    P = (P & 125) | (v & 128) | (!v ? 2 : 0);
    return v;
  }
  void add(B v) {
    int t = A + v + (P & 1);
    flag(64, (~(A ^ v) & (A ^ t) & 128));
    flag(1, t > 255);
    A = nz(t);
  }
  void cmp(B l, B v) {
    flag(1, l >= v);
    nz(l - v);
  }
  void interrupt(int a, bool br = false) {
    push(pc >> 8);
    push(pc);
    push(P | (br ? 16 : 0));
    P |= 4;
    pc = word(a);
  }
  int step() {
    if (nmi) {
      nmi = false;
      interrupt(0xfffa);
      return 7;
    }
    if ((irq || dmcIRQ || frameIRQ) && !(P & 4)) {
      interrupt(0xfffe);
      return 7;
    }
    auto [op, m, t, pen] = table[fetch()];
    W a = 0, b = 0;
    switch (m) {
    case mimm:
    case mrel:
      a = pc++;
      break;
    case mzp:
      a = fetch();
      break;
    case mzpx:
      a = B(fetch() + X);
      break;
    case mzpy:
      a = B(fetch() + Y);
      break;
    case mizx:
    case mizy: {
      B z = fetch() + (m == mizx ? X : 0);
      b = r(z) + 256 * r(B(z + 1));
      a = b + (m == mizy ? Y : 0);
      break;
    }
    case mabs:
    case mabx:
    case maby:
    case mind:
      b = word(pc);
      pc += 2;
      a = b + (m == mabx ? X : m == maby ? Y : 0);
      if (m == mind)
        a = r(b) + 256 * r((b & 0xff00) | B(b + 1));
      break;
    default:
      break;
    }
    if (pen && (m == mabx || m == maby || m == mizy) && ((a ^ b) & 0xff00))
      t++;
    auto branch = [&](bool take) {
      if (take) {
        W old = pc;
        pc += int8_t(r(a));
        t += 1 + ((old >> 8) != (pc >> 8));
      }
    };
    B v = 0, c = P & 1, h = (a >> 8) + 1;
    switch (op) {
    case ADC:
      add(r(a));
      break;
    case AHX:
      w(a, A & X & h);
      break;
    case ALR:
      v = A & r(a);
      flag(1, v & 1);
      A = nz(v >> 1);
      break;
    case ANC:
      A = nz(A & r(a));
      flag(1, A & 128);
      break;
    case AND:
      A = nz(A & r(a));
      break;
    case ARR:
      A = nz(((A & r(a)) >> 1) | (c << 7));
      flag(1, A & 64);
      flag(64, (A ^ (A << 1)) & 64);
      break;
    case ASL:
      v = m == macc ? A : r(a);
      flag(1, v & 128);
      v <<= 1;
      nz(v);
      if (m == macc)
        A = v;
      else
        w(a, v);
      break;
    case AXS:
      v = r(a);
      flag(1, (A & X) >= v);
      X = nz((A & X) - v);
      break;
    case BCC:
      branch(bool(P & 1) == 0);
      break;
    case BCS:
      branch(bool(P & 1) == 1);
      break;
    case BEQ:
      branch(bool(P & 2) == 1);
      break;
    case BIT:
      v = r(a);
      flag(2, !(A & v));
      P = (P & 63) | (v & 192);
      break;
    case BMI:
      branch(bool(P & 128) == 1);
      break;
    case BNE:
      branch(bool(P & 2) == 0);
      break;
    case BPL:
      branch(bool(P & 128) == 0);
      break;
    case BRK:
      pc++;
      interrupt(0xfffe, true);
      break;
    case BVC:
      branch(bool(P & 64) == 0);
      break;
    case BVS:
      branch(bool(P & 64) == 1);
      break;
    case CLC:
      flag(1, false);
      break;
    case CLD:
      flag(8, false);
      break;
    case CLI:
      flag(4, false);
      break;
    case CLV:
      flag(64, false);
      break;
    case CMP:
      cmp(A, r(a));
      break;
    case CPX:
      cmp(X, r(a));
      break;
    case CPY:
      cmp(Y, r(a));
      break;
    case DCP:
      v = r(a);
      v--;
      w(a, v);
      cmp(A, v);
      break;
    case DEC:
      v = m == macc ? A : r(a);
      v--;
      nz(v);
      if (m == macc)
        A = v;
      else
        w(a, v);
      break;
    case DEX:
      nz(--X);
      break;
    case DEY:
      nz(--Y);
      break;
    case EOR:
      A = nz(A ^ r(a));
      break;
    case INC:
      v = m == macc ? A : r(a);
      v++;
      nz(v);
      if (m == macc)
        A = v;
      else
        w(a, v);
      break;
    case INX:
      nz(++X);
      break;
    case INY:
      nz(++Y);
      break;
    case ISC:
      v = r(a);
      v++;
      w(a, v);
      add(~v);
      break;
    case JMP:
      pc = a;
      break;
    case JSR:
      pc--;
      push(pc >> 8);
      push(pc);
      pc = a;
      break;
    case KIL:
      pc--;
      break;
    case LAS:
      X = A = S = nz(S & r(a));
      break;
    case LAX:
      X = A = nz(r(a));
      break;
    case LDA:
      A = nz(r(a));
      break;
    case LDX:
      X = nz(r(a));
      break;
    case LDY:
      Y = nz(r(a));
      break;
    case LSR:
      v = m == macc ? A : r(a);
      flag(1, v & 1);
      v >>= 1;
      nz(v);
      if (m == macc)
        A = v;
      else
        w(a, v);
      break;
    case NOP:;
      break;
    case ORA:
      A = nz(A | r(a));
      break;
    case PHA:
      push(A);
      break;
    case PHP:
      push(P | 48);
      break;
    case PLA:
      A = nz(pop());
      break;
    case PLP:
      P = (pop() & 239) | 32;
      break;
    case RLA:
      v = r(a);
      flag(1, v & 128);
      v = (v << 1) | c;
      w(a, v);
      A = nz(A & v);
      break;
    case ROL:
      v = m == macc ? A : r(a);
      flag(1, v & 128);
      v = (v << 1) | c;
      nz(v);
      if (m == macc)
        A = v;
      else
        w(a, v);
      break;
    case ROR:
      v = m == macc ? A : r(a);
      flag(1, v & 1);
      v = (v >> 1) | (c << 7);
      nz(v);
      if (m == macc)
        A = v;
      else
        w(a, v);
      break;
    case RRA:
      v = r(a);
      flag(1, v & 1);
      v = (v >> 1) | (c << 7);
      w(a, v);
      add(v);
      break;
    case RTI:
      P = (pop() & 239) | 32;
      pc = pop();
      pc += 256 * pop();
      break;
    case RTS:
      pc = pop();
      pc += 256 * pop();
      pc++;
      break;
    case SAX:
      w(a, A & X);
      break;
    case SBC:
      add(~r(a));
      break;
    case SEC:
      flag(1, true);
      break;
    case SED:
      flag(8, true);
      break;
    case SEI:
      flag(4, true);
      break;
    case SHX:
      w(a, X & h);
      break;
    case SHY:
      w(a, Y & h);
      break;
    case SLO:
      v = r(a);
      flag(1, v & 128);
      v <<= 1;
      w(a, v);
      A = nz(A | v);
      break;
    case SRE:
      v = r(a);
      flag(1, v & 1);
      v >>= 1;
      w(a, v);
      A = nz(A ^ v);
      break;
    case STA:
      w(a, A);
      break;
    case STX:
      w(a, X);
      break;
    case STY:
      w(a, Y);
      break;
    case TAS:
      S = A & X;
      w(a, S & h);
      break;
    case TAX:
      X = nz(A);
      break;
    case TAY:
      Y = nz(A);
      break;
    case TSX:
      X = nz(S);
      break;
    case TXA:
      A = nz(X);
      break;
    case TXS:
      S = X;
      break;
    case TYA:
      A = nz(Y);
      break;
    case XAA:
      A = nz(X & r(a));
      break;
    }
    return t;
  }
  // Tile and sprite composition, one scanline at a time.
  int pixel(int a, int x) {
    return ((video(a) >> (7 - x)) & 1) | (((video(a + 8) >> (7 - x)) & 1) << 1);
  }
  void line(int y) {
    bool bg[256]{}, used[256]{};
    for (int x = 0; x < 256; x++) {
      int col = 0;
      if ((mask & 8) && (x >= 8 || (mask & 2))) {
        int u = x + sx + 256 * (ctrl & 1), v = y + sy + 240 * ((ctrl >> 1) & 1);
        int base = 8192 + 1024 * ((u >> 8) & 1) + 2048 * ((v / 240) & 1);
        int tx = (u & 255) / 8, ty = (v % 240) / 8;
        int id = video(base + ty * 32 + tx),
            att = video(base + 960 + (ty / 4) * 8 + tx / 4);
        int p = pixel((ctrl & 16 ? 4096 : 0) + id * 16 + (v & 7), u & 7);
        if (p) {
          bg[x] = true;
          col = p + 4 * ((att >> ((ty & 2) * 2 + (tx & 2))) & 3);
        }
      }
      pixels[y][x] = palette[pal[col] & 63];
    }
    if (mask & 16) {
      int size = ctrl & 32 ? 16 : 8, n = 0;
      for (int i = 0; i < 256; i += 4) {
        int row = y - oam[i] - 1;
        if (row < 0 || row >= size)
          continue;
        if (++n > 8) {
          status |= 32;
          break;
        }
        int id = oam[i + 1], attr = oam[i + 2];
        if (attr & 128)
          row = size - 1 - row;
        int addr = size == 16
                       ? (id & 1) * 4096 + (id & 254) * 16 + (row / 8) * 16
                       : ((ctrl & 8) ? 4096 : 0) + id * 16;
        for (int j = 0; j < 8; j++) {
          int x = oam[i + 3] + j;
          if (x >= 256 || used[x] || (x < 8 && !(mask & 4)))
            continue;
          int p = pixel(addr + (row & 7), attr & 64 ? 7 - j : j);
          if (!p)
            continue;
          used[x] = true;
          if (!i && bg[x] && x < 255)
            status |= 64;
          if (!bg[x] || !(attr & 32))
            pixels[y][x] = palette[pal[16 + 4 * (attr & 3) + p] & 63];
        }
      }
    }
    if (mapper == 4 && (mask & 24)) {
      if (!count || reload)
        count = latch;
      else
        count--;
      reload = false;
      if (!count && enable)
        irq = true;
    }
  }
  // Approximate audio at 44.1 kHz, with frame-clocked length and envelopes.
  B ap[22]{}, length[4]{}, env[4]{}, divider[4]{};
  double phase[4]{};
  int noise = 1, linear = 0;
  bool linearReload = false;

  int remaining = 0, bits = 0, dac = 0, sweepTimer[2]{};
  W sampleAddress = 0;
  B dataByte = 0, frameControl = 0;
  bool dmcIRQ = false, frameIRQ = false;
  double dmcClock = 0, dc = 0;
  void restartSample() {
    sampleAddress = 0xc000 + 64 * ap[18];
    remaining = 1 + 16 * ap[19];
  }
  double deltaSample() {
    static const int rates[] = {428, 380, 340, 320, 286, 254, 226, 214,
                                190, 160, 142, 128, 106, 84,  72,  54};
    dmcClock += 1789773.0 / 44100;
    int rate = rates[ap[16] & 15];
    if (dmcClock >= rate) {
      dmcClock -= rate;
      if (!bits && remaining) {
        dataByte = r(sampleAddress++);
        if (!sampleAddress)
          sampleAddress = 0x8000;
        bits = 8;
        debt += 4;
        if (!--remaining) {
          if (ap[16] & 64)
            restartSample();
          else if (ap[16] & 128)
            dmcIRQ = true;
        }
      }
      if (bits) {
        int next = dac + ((dataByte & 1) ? 2 : -2);
        if (next >= 0 && next <= 127)
          dac = next;
        bits--;
        dataByte >>= 1;
      }
    }
    dc += 0.01 * (dac - dc);
    return (dac - dc) * 70;
  }
  void sweep(int k) {
    B *a = ap + k * 4;
    int shift = a[1] & 7, period = a[2] + 256 * (a[3] & 7);
    if (sweepTimer[k]) {
      sweepTimer[k]--;
      return;
    }
    sweepTimer[k] = (a[1] >> 4) & 7;
    if (!(a[1] & 128) || !shift || period < 8)
      return;
    int delta = period >> shift;
    int target = period + ((a[1] & 8) ? -delta - (k == 0) : delta);
    if (target >= 0 && target < 2048) {
      a[2] = target;
      a[3] = (a[3] & 248) | (target >> 8);
    }
  }
  void soundWrite(int i, B v) {
    static const int lengths[] = {10, 254, 20,  2,  40, 4,  80, 6,  160, 8,  60,
                                  10, 14,  12,  26, 14, 12, 16, 24, 18,  48, 20,
                                  96, 22,  192, 24, 72, 26, 16, 28, 32,  30};
    ap[i] = v;
    if (i == 1 || i == 5)
      sweepTimer[i / 4] = (v >> 4) & 7;
    if (i == 16 && !(v & 128))
      dmcIRQ = false;
    if (i == 17)
      dac = v & 127;
    if (i == 21) {
      dmcIRQ = false;
      if (!(v & 16))
        remaining = 0;
      else if (!remaining)
        restartSample();
    }
    if (i == 21) {
      for (int k = 0; k < 4; k++)
        if (!(v & (1 << k)))
          length[k] = 0;
    }
    if (i < 16 && i % 4 == 3) {
      int k = i / 4;
      if (ap[21] & (1 << k))
        length[k] = lengths[v >> 3];
      env[k] = 15;
      divider[k] = ap[k * 4] & 15;
      if (k == 2)
        linearReload = true;
      else
        phase[k] = 0;
    }
  }
  int16_t samples[735]{};
  int sampleIndex = 0;
  void audio(int y) {
    static const int periods[] = {4,   8,   16,  32,  64,  96,   128,  160,
                                  202, 254, 380, 508, 762, 1016, 2034, 4068};
    if (y == 261 && !(frameControl & 192))
      frameIRQ = true;
    if (y == 130 || y == 261) {
      sweep(0);
      sweep(1);
    }
    if (y == 65 || y == 130 || y == 196 || y == 261) {
      for (int k = 0; k < 4; k++) {
        B a = ap[4 * k];
        if ((y == 130 || y == 261) && length[k] && !(a & (k == 2 ? 128 : 32)))
          length[k]--;
        if (divider[k])
          divider[k]--;
        else {
          divider[k] = a & 15;
          if (env[k])
            env[k]--;
          else if (a & 32)
            env[k] = 15;
        }
      }
      if (linearReload)
        linear = ap[8] & 127;
      else if (linear)
        linear--;
      if (!(ap[8] & 128))
        linearReload = false;
    }
    while (sampleIndex < (y + 1) * 735 / 262) {
      double out = deltaSample();
      for (int k = 0; k < 4; k++) {
        if (!length[k])
          continue;
        B *a = ap + 4 * k;
        int period = a[2] + 256 * (a[3] & 7);
        int vol = (a[0] & 16) ? a[0] & 15 : env[k];
        double &p = phase[k];
        if (k == 3) {
          p += 1789773.0 / 44100 / periods[a[2] & 15];
          while (p >= 1) {
            noise = (noise >> 1) |
                    (((noise ^ (noise >> ((a[2] & 128) ? 6 : 1))) & 1) << 14);
            p--;
          }
          out += (noise & 1 ? 1 : -1) * vol * 110;
        } else {
          if (period < (k == 2 ? 2 : 8))
            continue;
          p += 1789773.0 / 44100 / (k == 2 ? 32 : 16) / (period + 1);
          p -= floor(p);
          if (k == 2) {
            if (linear)
              out += (4 * abs(p - .5) - 1) * 3100;
          } else {
            static const double duty[] = {.125, .25, .5, .75};
            double d = duty[a[0] >> 6];
            out += ((p < d) - d) * vol * 290;
          }
        }
      }
      samples[sampleIndex++] = int16_t(out);
    }
  }
  int dots = 0;
  void frame() {
    sampleIndex = 0;
    for (int y = 0; y < 262; y++) {
      if (y == 241) {
        status |= 128;
        if (ctrl & 128)
          nmi = true;
      }
      if (y == 261)
        status = 0;
      dots += 341;
      while (dots > 0) {
        int cycles = step();
        dots -= (cycles + debt) * 3;
        debt = 0;
      }
      if (y < 240)
        line(y);
      audio(y);
    }
  }
};
// SDL2 desktop frontend. Linux can also build against the installed runtime.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
#if __has_include(<SDL.h>)
#define SDL_MAIN_HANDLED
#include <SDL.h>
#else
// SDL 2.x public C ABI subset for 64-bit Linux without development headers.
static_assert(sizeof(void *) == 8);
struct SDL_Rect {
  int x, y, w, h;
};
struct SDL_AudioSpec {
  int freq;
  W format;
  B channels, silence;
  W samples, padding;
  unsigned size;
  void (*callback)(void *, B *, int);
  void *userdata;
};
union SDL_Event {
  unsigned type;
  struct {
    unsigned type, time, id;
    B state, repeat, p1, p2;
    struct {
      int scancode, sym;
      W mod;
      unsigned unused;
    } keysym;
  } key;
  struct {
    unsigned type, time, id, which;
    B button, state, clicks, pad;
    int x, y;
  } button;
  struct {
    unsigned type, time;
    char *file;
    unsigned id;
  } drop;
  B padding[56];
};
extern "C" {
int SDL_Init(unsigned);
void SDL_Quit();
const char *SDL_GetError();
void *SDL_CreateWindow(const char *, int, int, int, int, unsigned);
void *SDL_CreateRenderer(void *, int, unsigned);
void *SDL_CreateTexture(void *, unsigned, int, int, int);
int SDL_UpdateTexture(void *, const SDL_Rect *, const void *, int);
int SDL_RenderCopy(void *, void *, const SDL_Rect *, const SDL_Rect *);
int SDL_SetRenderDrawColor(void *, B, B, B, B);
int SDL_RenderFillRect(void *, const SDL_Rect *);
void SDL_RenderPresent(void *);
int SDL_RenderClear(void *);
int SDL_PollEvent(SDL_Event *);
void SDL_free(void *);
const B *SDL_GetKeyboardState(int *);
int SDL_ShowSimpleMessageBox(unsigned, const char *, const char *, void *);
unsigned SDL_OpenAudioDevice(const char *, int, const SDL_AudioSpec *,
                             SDL_AudioSpec *, int);
void SDL_PauseAudioDevice(unsigned, int);
int SDL_QueueAudio(unsigned, const void *, unsigned);
unsigned SDL_GetQueuedAudioSize(unsigned);
void SDL_ClearQueuedAudio(unsigned);
void SDL_CloseAudioDevice(unsigned);
}
#endif
static constexpr W glyph[95][17] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 24, 24, 24, 24, 24, 24, 24, 0, 24, 24, 0, 0, 0, 0},
    {0, 0, 0, 102, 102, 102, 102, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 72, 72, 104, 254, 44, 36, 127, 22, 18, 18, 0, 0, 0, 0},
    {0, 0, 16, 16, 124, 86, 22, 62, 120, 208, 208, 214, 124, 16, 16, 0, 0},
    {0, 0, 0, 6, 9, 9, 198, 48, 12, 99, 144, 144, 96, 0, 0, 0, 0},
    {0, 0, 0, 56, 12, 12, 8, 28, 222, 246, 246, 102, 252, 0, 0, 0, 0},
    {0, 0, 0, 24, 24, 24, 24, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 96, 48, 48, 24, 24, 24, 24, 24, 24, 48, 48, 96, 0, 0, 0},
    {0, 0, 12, 24, 24, 48, 48, 48, 48, 48, 48, 24, 24, 12, 0, 0, 0},
    {0, 0, 0, 16, 214, 124, 124, 214, 16, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 24, 24, 24, 255, 255, 24, 24, 24, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 24, 24, 8, 4, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 60, 60, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 24, 24, 24, 0, 0, 0, 0},
    {0, 0, 0, 192, 96, 96, 96, 48, 48, 24, 24, 12, 12, 12, 6, 0, 0},
    {0, 0, 0, 56, 108, 198, 198, 214, 214, 198, 198, 108, 56, 0, 0, 0, 0},
    {0, 0, 0, 56, 52, 48, 48, 48, 48, 48, 48, 48, 252, 0, 0, 0, 0},
    {0, 0, 0, 124, 194, 192, 192, 96, 112, 56, 28, 14, 254, 0, 0, 0, 0},
    {0, 0, 0, 124, 194, 192, 192, 56, 224, 192, 192, 226, 124, 0, 0, 0, 0},
    {0, 0, 0, 96, 112, 120, 108, 100, 102, 254, 96, 96, 96, 0, 0, 0, 0},
    {0, 0, 0, 126, 6, 6, 62, 98, 192, 192, 192, 98, 60, 0, 0, 0, 0},
    {0, 0, 0, 56, 76, 6, 126, 198, 198, 198, 198, 196, 120, 0, 0, 0, 0},
    {0, 0, 0, 254, 192, 224, 96, 112, 48, 48, 24, 24, 12, 0, 0, 0, 0},
    {0, 0, 0, 124, 198, 198, 198, 56, 198, 198, 198, 198, 124, 0, 0, 0, 0},
    {0, 0, 0, 60, 70, 198, 198, 198, 198, 252, 192, 100, 56, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 24, 24, 24, 0, 24, 24, 24, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 24, 24, 24, 0, 24, 24, 8, 4, 0, 0, 0},
    {0, 0, 0, 0, 0, 128, 240, 60, 6, 60, 240, 128, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 254, 254, 0, 0, 254, 254, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 2, 30, 120, 192, 120, 30, 2, 0, 0, 0, 0, 0},
    {0, 0, 0, 120, 196, 192, 96, 48, 24, 24, 0, 24, 24, 0, 0, 0, 0},
    {0, 0, 0, 120, 198, 130, 249, 205, 133, 133, 205, 249, 2, 132, 248, 0, 0},
    {0, 0, 0, 56, 56, 56, 40, 108, 108, 124, 108, 198, 198, 0, 0, 0, 0},
    {0, 0, 0, 126, 198, 198, 198, 62, 198, 198, 198, 198, 126, 0, 0, 0, 0},
    {0, 0, 0, 120, 140, 6, 6, 6, 6, 6, 6, 140, 120, 0, 0, 0, 0},
    {0, 0, 0, 62, 102, 198, 198, 198, 198, 198, 198, 102, 62, 0, 0, 0, 0},
    {0, 0, 0, 254, 6, 6, 6, 126, 6, 6, 6, 6, 254, 0, 0, 0, 0},
    {0, 0, 0, 254, 6, 6, 6, 126, 6, 6, 6, 6, 6, 0, 0, 0, 0},
    {0, 0, 0, 120, 140, 6, 6, 6, 230, 198, 198, 204, 248, 0, 0, 0, 0},
    {0, 0, 0, 198, 198, 198, 198, 254, 198, 198, 198, 198, 198, 0, 0, 0, 0},
    {0, 0, 0, 126, 24, 24, 24, 24, 24, 24, 24, 24, 126, 0, 0, 0, 0},
    {0, 0, 0, 240, 192, 192, 192, 192, 192, 192, 192, 194, 124, 0, 0, 0, 0},
    {0, 0, 0, 198, 102, 54, 62, 62, 62, 118, 102, 198, 198, 0, 0, 0, 0},
    {0, 0, 0, 6, 6, 6, 6, 6, 6, 6, 6, 6, 254, 0, 0, 0, 0},
    {0, 0, 0, 238, 238, 238, 238, 254, 214, 198, 198, 198, 198, 0, 0, 0, 0},
    {0, 0, 0, 206, 206, 206, 222, 214, 214, 246, 230, 230, 230, 0, 0, 0, 0},
    {0, 0, 0, 56, 108, 198, 198, 198, 198, 198, 198, 108, 56, 0, 0, 0, 0},
    {0, 0, 0, 126, 198, 198, 198, 198, 126, 6, 6, 6, 6, 0, 0, 0, 0},
    {0, 0, 0, 56, 108, 198, 198, 198, 198, 198, 198, 108, 120, 96, 64, 0, 0},
    {0, 0, 0, 126, 198, 198, 198, 198, 62, 102, 198, 198, 390, 0, 0, 0, 0},
    {0, 0, 0, 124, 134, 6, 6, 62, 120, 224, 192, 194, 124, 0, 0, 0, 0},
    {0, 0, 0, 255, 24, 24, 24, 24, 24, 24, 24, 24, 24, 0, 0, 0, 0},
    {0, 0, 0, 198, 198, 198, 198, 198, 198, 198, 198, 198, 124, 0, 0, 0, 0},
    {0, 0, 0, 198, 198, 108, 108, 108, 108, 108, 40, 56, 56, 0, 0, 0, 0},
    {0, 0, 0, 195, 195, 195, 219, 218, 90, 126, 102, 102, 102, 0, 0, 0, 0},
    {0, 0, 0, 198, 108, 108, 56, 56, 56, 56, 108, 108, 198, 0, 0, 0, 0},
    {0, 0, 0, 195, 102, 102, 60, 60, 24, 24, 24, 24, 24, 0, 0, 0, 0},
    {0, 0, 0, 254, 192, 96, 112, 48, 24, 28, 12, 6, 254, 0, 0, 0, 0},
    {0, 0, 120, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 120, 0, 0, 0},
    {0, 0, 0, 6, 4, 12, 8, 24, 24, 48, 48, 32, 96, 64, 192, 0, 0},
    {0, 0, 60, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 60, 0, 0, 0},
    {0, 0, 0, 24, 60, 102, 195, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 0},
    {0, 6, 12, 24, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 56, 100, 96, 124, 102, 102, 102, 124, 0, 0, 0, 0},
    {0, 0, 6, 6, 6, 62, 102, 102, 102, 102, 102, 102, 62, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 56, 76, 6, 6, 6, 6, 76, 56, 0, 0, 0, 0},
    {0, 0, 96, 96, 96, 124, 102, 102, 102, 102, 102, 102, 124, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 60, 100, 102, 126, 6, 6, 76, 60, 0, 0, 0, 0},
    {0, 0, 112, 24, 24, 126, 24, 24, 24, 24, 24, 24, 24, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 124, 102, 102, 102, 102, 102, 102, 124, 96, 96, 60, 0},
    {0, 0, 6, 6, 6, 62, 102, 102, 102, 102, 102, 102, 102, 0, 0, 0, 0},
    {0, 0, 24, 24, 0, 30, 24, 24, 24, 24, 24, 24, 127, 0, 0, 0, 0},
    {0, 0, 48, 48, 0, 60, 48, 48, 48, 48, 48, 48, 48, 48, 48, 30, 0},
    {0, 0, 6, 6, 6, 38, 54, 30, 30, 30, 54, 54, 102, 0, 0, 0, 0},
    {0, 0, 30, 24, 24, 24, 24, 24, 24, 24, 24, 24, 240, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 255, 219, 219, 219, 219, 219, 219, 219, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 62, 102, 102, 102, 102, 102, 102, 102, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 60, 36, 102, 102, 102, 102, 36, 60, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 62, 102, 102, 102, 102, 102, 102, 62, 6, 6, 6, 0},
    {0, 0, 0, 0, 0, 124, 102, 102, 102, 102, 102, 102, 124, 96, 96, 96, 0},
    {0, 0, 0, 0, 0, 252, 28, 12, 12, 12, 12, 12, 12, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 60, 70, 6, 30, 120, 96, 98, 60, 0, 0, 0, 0},
    {0, 0, 0, 24, 24, 254, 24, 24, 24, 24, 24, 24, 240, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 102, 102, 102, 102, 102, 102, 102, 124, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 102, 102, 102, 36, 60, 60, 24, 24, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 195, 195, 219, 90, 90, 90, 102, 102, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 102, 60, 60, 24, 24, 60, 60, 102, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 102, 102, 52, 60, 60, 28, 24, 24, 24, 12, 14, 0},
    {0, 0, 0, 0, 0, 126, 96, 48, 56, 28, 12, 6, 126, 0, 0, 0, 0},
    {0, 0, 112, 24, 24, 24, 24, 24, 6, 24, 24, 24, 24, 24, 112, 0, 0},
    {0, 0, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 0},
    {0, 0, 14, 24, 24, 24, 24, 24, 96, 24, 24, 24, 24, 24, 14, 0, 0},
    {0, 0, 0, 0, 0, 0, 156, 254, 98, 0, 0, 0, 0, 0, 0, 0, 0},
};
string choose() {
#ifdef __APPLE__
  const char *cmd = "osascript -e 'POSIX path of (choose file with prompt "
                    "\"Open NES cartridge\")'";
#else
  const char *cmd =
      "if command -v zenity >/dev/null; then zenity --file-selection "
      "--title='Open NES cartridge'; elif command -v kdialog >/dev/null; then "
      "kdialog --getopenfilename; else echo :no-picker:; fi";
#endif
  string path;
  char buf[1024];
  if (auto f = popen(cmd, "r")) {
    while (fgets(buf, sizeof buf, f))
      path += buf;
    pclose(f);
  }
  if (!path.empty() && path.back() == '\n')
    path.pop_back();
  return path;
}
int main(int argc, char **argv) {
  bool locked = false, sound = true, paused = false, run = true, head = false;
  string path;
  int limit = 0;
  for (int i = 1; i < argc; i++) {
    string a = argv[i];
    if (a == "--files-off")
      locked = true;
    else if (a == "--no-sound")
      sound = false;
    else if (a == "--headless")
      head = true;
    else if (a == "--frames" && i + 1 < argc)
      limit = atoi(argv[++i]);
    else if (a == "--help") {
      cout << "VirtualNES [--files-off] [--no-sound] [--headless] [--frames N] "
              "[game.nes]\n";
      return 0;
    } else
      path = a;
  }
  unique_ptr<NES> nes;
  if (head) {
    try {
      NES n(path);
      for (int i = 0; i < (limit > 0 ? limit : 60); i++)
        n.frame();
      cout << "Mapper " << n.mapper << " PC " << hex << n.pc << " RAM[0] "
           << int(n.ram[0]) << " Pixel " << n.pixels[0][0] << endl;
      return 0;
    } catch (exception &e) {
      cerr << e.what() << endl;
      return 1;
    }
  }
  if (SDL_Init(32 | (sound ? 16 : 0)) < 0) {
    cerr << SDL_GetError() << endl;
    return 1;
  }
  auto win = SDL_CreateWindow("VirtualNES 0.1.1 | A.C Kondo Solutions",
                              0x2fff0000, 0x2fff0000, 600, 400, 4);
  auto ren = win ? SDL_CreateRenderer(win, -1, 0) : nullptr;
  auto tex = ren ? SDL_CreateTexture(ren, 0x16362004, 1, 256, 240) : nullptr;
  if (!tex) {
    cerr << SDL_GetError() << endl;
    SDL_Quit();
    return 1;
  }
  SDL_AudioSpec spec{};
  spec.freq = 44100;
  spec.channels = 1;
  spec.format = 0x8010;
  spec.samples = 1024;
  unsigned dev = sound ? SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0) : 0;
  if (dev)
    SDL_PauseAudioDevice(dev, 0);
  auto message = [&](string s) {
    SDL_ShowSimpleMessageBox(64, "VirtualNES", s.c_str(), win);
  };
  auto load = [&](string p) {
    if (p.empty())
      return;
    try {
      auto next = make_unique<NES>(p);
      if (dev)
        SDL_ClearQueuedAudio(dev);
      nes = move(next);
      path = p;
      paused = false;
    } catch (exception &e) {
      message(e.what());
    }
  };
  auto openRom = [&]() {
    if (locked) {
      message("File loading locked. Ctrl+F unlocks it.");
      return;
    }
    auto p = choose();
    if (p == ":no-picker:")
      message("Drop a .nes file here or install zenity.");
    else
      load(p);
  };
  if (!path.empty())
    load(path);
  auto rect = [&](int x, int y, int w, int h, int col) {
    SDL_SetRenderDrawColor(ren, col >> 16, col >> 8, col, 255);
    SDL_Rect dst{x, y, w, h};
    SDL_RenderFillRect(ren, &dst);
  };
  auto text = [&](int x, int y, string s, int col = 0x54b6ff, int scale = 1) {
    for (unsigned char c : s) {
      if (c >= 32 && c <= 126)
        for (int j = 0; j < 17; j++)
          for (int k = 0; k < 9; k++)
            if (glyph[c - 32][j] & (1 << k))
              rect(x + k * scale, y + j * scale, scale, scale, col);
      x += 9 * scale;
    }
  };
  string items[] = {"Load ROM   Ctrl+O", "Quit       Ctrl+Q",
                    "Pause      Space",  "Reset      Ctrl+R",
                    "Sound      M",      "Files      Ctrl+F",
                    "Controls",          "About"};
  int menu = -1;
  auto action = [&](int id) {
    menu = -1;
    switch (id) {
    case 0:
      openRom();
      break;
    case 1:
      run = false;
      break;
    case 2:
      paused = !paused;
      break;
    case 3:
      if (nes) {
        auto saved = vector<B>(nes->save, nes->save + 8192);
        load(path);
        copy(saved.begin(), saved.end(), nes->save);
      }
      break;
    case 4:
      if (dev) {
        sound = !sound;
        SDL_ClearQueuedAudio(dev);
      } else
        message("Audio unavailable. Check your device or restart without "
                "--no-sound.");
      break;
    case 5:
      locked = !locked;
      break;
    case 6:
      message(
          "P1: Arrows, X / Z, Shift / Enter\nP2: WASD, H / G, R / T\nSpace "
          "pauses. M toggles audio. Ctrl+R resets.\nDrop a .nes file to play.");
      break;
    case 7:
      message("VirtualNES 0.1.1 | A.C Kondo Solutions\nC++17 / SDL2 | 60 FPS "
              "target\niNES mappers 0, 1, 2, 3, 4, 7, 66\nApproximate audio. "
              "Save RAM is session-only.");
    }
  };
  using Clock = chrono::steady_clock;
  auto next = Clock::now();
  while (run) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == 0x100)
        run = false;
      if (e.type == 0x1000) {
        if (!locked && e.drop.file)
          load(e.drop.file);
        SDL_free(e.drop.file);
      }
      if (e.type == 0x401) {
        int x = e.button.x, y = e.button.y;
        if (y < 26 && x < 320)
          menu = menu == x / 80 ? -1 : x / 80;
        else if (menu >= 0 && x >= menu * 80 && x < menu * 80 + 180 &&
                 y >= 26 && y < 78)
          action(menu * 2 + (y - 26) / 26);
        else if (menu < 0 && !nes && x >= 196 && x < 404 && y >= 225 && y < 265)
          action(locked ? 5 : 0);
        else
          menu = -1;
      }
      if (e.type == 0x300 && !e.key.repeat) {
        int k = e.key.keysym.sym;
        if (e.key.keysym.mod & 0xcc0) {
          if (k == 'o')
            action(0);
          if (k == 'q')
            action(1);
          if (k == 'r')
            action(3);
          if (k == 'f')
            action(5);
        } else if (k == ' ')
          action(2);
        else if (k == 'm')
          action(4);
        else if (k == 27)
          menu = -1;
        else if (k == 13 && !nes)
          action(0);
      }
    }
    SDL_SetRenderDrawColor(ren, 3, 9, 19, 255);
    SDL_RenderClear(ren);
    if (nes) {
      auto kb = SDL_GetKeyboardState(nullptr);
      int codes[2][8] = {{27, 29, 225, 40, 82, 81, 80, 79},
                         {11, 10, 21, 23, 26, 22, 4, 7}};
      for (int j = 0; j < 2; j++) {
        nes->keys[j] = 0;
        for (int i = 0; i < 8; i++)
          if (kb[codes[j][i]])
            nes->keys[j] |= 1 << i;
      }
      if (kb[229])
        nes->keys[0] |= 4;
      if (!paused && menu < 0) {
        nes->frame();
        if (sound && dev && SDL_GetQueuedAudioSize(dev) < 735 * 8)
          SDL_QueueAudio(dev, nes->samples, sizeof nes->samples);
      }
      SDL_UpdateTexture(tex, nullptr, nes->pixels, 1024);
      SDL_Rect dest{76, 30, 448, 336};
      SDL_RenderCopy(ren, tex, nullptr, &dest);
    } else {
      text(165, 108, "VirtualNES", 0x56baff, 3);
      text(183, 178, "Drop a .nes cartridge here", 0xc3dcff);
      rect(196, 225, 208, 40, 0x1055af);
      text(232, 236, locked ? "Unlock   Ctrl+F" : "Open ROM  Ctrl+O", 0xffffff);
    }
    rect(0, 0, 600, 26, 0xdce2eb);
    for (int i = 0; i < 4; i++) {
      if (menu == i)
        rect(i * 80, 0, 80, 26, 0x97c2ff);
      text(i * 80 + 10, 4, vector<string>{"File", "NES", "Config", "Help"}[i],
           0x102337);
    }
    text(436, 4, "VirtualNES 0.1.1", 0x164a88);
    rect(0, 370, 600, 30, 0x0d2038);
    text(12, 376,
         string(locked ? "FILES OFF" : "FILES ON ") +
             (sound && dev ? "   SOUND ON    " : "   SOUND OFF   ") +
             (nes ? (paused ? "PAUSED" : "PLAYING") : "READY"));
    text(465, 376, "60 FPS TARGET");
    if (menu >= 0) {
      rect(menu * 80, 26, 180, 52, 0xeef3ff);
      for (int i = 0; i < 2; i++)
        text(menu * 80 + 8, 30 + i * 26, items[menu * 2 + i], 0x102337);
    }
    SDL_RenderPresent(ren);
    if (limit > 0 && !--limit)
      break;
    next += chrono::nanoseconds(16666667);
    if (Clock::now() - next > chrono::milliseconds(100))
      next = Clock::now();
    this_thread::sleep_until(next);
  }
  if (dev)
    SDL_CloseAudioDevice(dev);
  SDL_Quit();
  return 0;
}
