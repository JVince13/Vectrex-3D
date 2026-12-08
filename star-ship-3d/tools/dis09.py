#!/usr/bin/env python3
# STAR TREK 3D/STAR SHIP 3D - Copyright (C) 2026 Jerome V. (J.Vince)
# Licence : GNU GPL version 3 ou ulterieure.
"""Small 6809 disassembler (enough for reading a Vectrex cartridge).
usage: dis09.py image start end"""
import sys

def s8(v): return v - 256 if v > 127 else v
def s16(v): return v - 65536 if v > 32767 else v

# mnemonic, mode: inh imm8 imm16 dir ext idx rel8 rel16 psh tfr
P0 = {}
def op(code, name, mode): P0[code] = (name, mode)
for base, mode, n16 in ((0x80, 'imm', False), (0x90, 'dir', False), (0xA0, 'idx', False), (0xB0, 'ext', False)):
    for i, nm in enumerate(['SUBA', 'CMPA', 'SBCA', 'SUBD', 'ANDA', 'BITA', 'LDA', 'STA', 'EORA', 'ADCA', 'ORA', 'ADDA', 'CMPX', 'JSR', 'LDX', 'STX']):
        m = mode
        if mode == 'imm': m = 'imm16' if nm in ('SUBD', 'CMPX', 'LDX') else 'imm8'
        if base == 0x80 and nm in ('STA', 'STX'): continue
        if base == 0x80 and nm == 'JSR': op(0x8D, 'BSR', 'rel8'); continue
        op(base + i, nm, m)
    for i, nm in enumerate(['SUBB', 'CMPB', 'SBCB', 'ADDD', 'ANDB', 'BITB', 'LDB', 'STB', 'EORB', 'ADCB', 'ORB', 'ADDB', 'LDD', 'STD', 'LDU', 'STU']):
        m = mode
        if mode == 'imm': m = 'imm16' if nm in ('ADDD', 'LDD', 'LDU') else 'imm8'
        if base == 0x80 and nm in ('STB', 'STD', 'STU'): continue
        op(base + 0x40 + i, nm, m)
for base, mode in ((0x00, 'dir'), (0x60, 'idx'), (0x70, 'ext'), (0x40, 'inhA'), (0x50, 'inhB')):
    for i, nm in enumerate(['NEG', None, None, 'COM', 'LSR', None, 'ROR', 'ASR', 'ASL', 'ROL', 'DEC', None, 'INC', 'TST', 'JMP', 'CLR']):
        if nm is None: continue
        if mode == 'inhA':
            if nm == 'JMP': continue
            op(base + i, nm + 'A', 'inh')
        elif mode == 'inhB':
            if nm == 'JMP': continue
            op(base + i, nm + 'B', 'inh')
        else: op(base + i, nm, mode)
for c, n in ((0x12, 'NOP'), (0x13, 'SYNC'), (0x19, 'DAA'), (0x1D, 'SEX'), (0x39, 'RTS'), (0x3A, 'ABX'), (0x3B, 'RTI'), (0x3D, 'MUL'), (0x3F, 'SWI')):
    op(c, n, 'inh')
op(0x16, 'LBRA', 'rel16'); op(0x17, 'LBSR', 'rel16')
op(0x1A, 'ORCC', 'imm8'); op(0x1C, 'ANDCC', 'imm8'); op(0x3C, 'CWAI', 'imm8')
op(0x1E, 'EXG', 'tfr'); op(0x1F, 'TFR', 'tfr')
for i, n in enumerate(['LEAX', 'LEAY', 'LEAS', 'LEAU']): op(0x30 + i, n, 'idx')
op(0x34, 'PSHS', 'psh'); op(0x35, 'PULS', 'psh'); op(0x36, 'PSHU', 'pshu'); op(0x37, 'PULU', 'pshu')
BR = ['BRA', 'BRN', 'BHI', 'BLS', 'BCC', 'BCS', 'BNE', 'BEQ', 'BVC', 'BVS', 'BPL', 'BMI', 'BGE', 'BLT', 'BGT', 'BLE']
for i, n in enumerate(BR): op(0x20 + i, n, 'rel8')
P10 = {0x83: ('CMPD', 'imm16'), 0x93: ('CMPD', 'dir'), 0xA3: ('CMPD', 'idx'), 0xB3: ('CMPD', 'ext'),
       0x8C: ('CMPY', 'imm16'), 0x9C: ('CMPY', 'dir'), 0xAC: ('CMPY', 'idx'), 0xBC: ('CMPY', 'ext'),
       0x8E: ('LDY', 'imm16'), 0x9E: ('LDY', 'dir'), 0xAE: ('LDY', 'idx'), 0xBE: ('LDY', 'ext'),
       0x9F: ('STY', 'dir'), 0xAF: ('STY', 'idx'), 0xBF: ('STY', 'ext'),
       0xCE: ('LDS', 'imm16'), 0xDE: ('LDS', 'dir'), 0xEE: ('LDS', 'idx'), 0xFE: ('LDS', 'ext'),
       0xDF: ('STS', 'dir'), 0xEF: ('STS', 'idx'), 0xFF: ('STS', 'ext'), 0x3F: ('SWI2', 'inh')}
for i, n in enumerate(BR[1:], 1): P10[0x20 + i] = ('L' + n, 'rel16')
P11 = {0x83: ('CMPU', 'imm16'), 0x93: ('CMPU', 'dir'), 0xA3: ('CMPU', 'idx'), 0xB3: ('CMPU', 'ext'),
       0x8C: ('CMPS', 'imm16'), 0x9C: ('CMPS', 'dir'), 0xAC: ('CMPS', 'idx'), 0xBC: ('CMPS', 'ext'), 0x3F: ('SWI3', 'inh')}
REGS = ['D', 'X', 'Y', 'U', 'S', 'PC', '?', '?', 'A', 'B', 'CC', 'DP', '?', '?', '?', '?']
IR = ['X', 'Y', 'U', 'S']

def idx(m, p):
    pb = m[p]; r = IR[(pb >> 5) & 3]; n = 1
    if not pb & 0x80:
        return '%d,%s' % (s8((pb & 0x1f) << 3) >> 3, r), 1
    t = pb & 0x0f; ind = pb & 0x10
    if t == 0: s = ',%s+' % r
    elif t == 1: s = ',%s++' % r
    elif t == 2: s = ',-%s' % r
    elif t == 3: s = ',--%s' % r
    elif t == 4: s = ',%s' % r
    elif t == 5: s = 'B,%s' % r
    elif t == 6: s = 'A,%s' % r
    elif t == 8: s = '%d,%s' % (s8(m[p + 1]), r); n = 2
    elif t == 9: s = '%d,%s' % (s16(m[p + 1] << 8 | m[p + 2]), r); n = 3
    elif t == 0xB: s = 'D,%s' % r
    elif t == 0xC: s = '$%04X,PCR' % ((p + 2 + s8(m[p + 1])) & 0xffff); n = 2
    elif t == 0xD: s = '$%04X,PCR' % ((p + 3 + s16(m[p + 1] << 8 | m[p + 2])) & 0xffff); n = 3
    elif t == 0xF: s = '$%04X' % (m[p + 1] << 8 | m[p + 2]); n = 3
    else: s = '?'
    return ('[%s]' % s if ind else s), n

def dis(m, pc):
    c = m[pc]; tab = P0; ln = 1
    if c in (0x10, 0x11):
        tab = P10 if c == 0x10 else P11; c = m[pc + 1]; ln = 2
    if c not in tab: return 'FCB $%02X' % m[pc], 1
    nm, mode = tab[c]; p = pc + ln
    if mode == 'inh': return nm, ln
    if mode == 'imm8': return '%s #$%02X' % (nm, m[p]), ln + 1
    if mode == 'imm16': return '%s #$%04X' % (nm, m[p] << 8 | m[p + 1]), ln + 2
    if mode == 'dir': return '%s <$%02X' % (nm, m[p]), ln + 1
    if mode == 'ext': return '%s $%04X' % (nm, m[p] << 8 | m[p + 1]), ln + 2
    if mode == 'idx': s, n = idx(m, p); return '%s %s' % (nm, s), ln + n
    if mode == 'rel8': return '%s $%04X' % (nm, (p + 1 + s8(m[p])) & 0xffff), ln + 1
    if mode == 'rel16': return '%s $%04X' % (nm, (p + 2 + s16(m[p] << 8 | m[p + 1])) & 0xffff), ln + 2
    if mode == 'tfr': b = m[p]; return '%s %s,%s' % (nm, REGS[b >> 4], REGS[b & 15]), ln + 1
    if mode in ('psh', 'pshu'):
        b = m[p]; rl = ['CC', 'A', 'B', 'DP', 'X', 'Y', 'S' if mode == 'pshu' else 'U', 'PC']
        return '%s %s' % (nm, ','.join(rl[i] for i in range(8) if b & (1 << i))), ln + 1
    return '?', 1

if __name__ == '__main__':
    m = bytearray(open(sys.argv[1], 'rb').read()) + bytes(8)
    a = int(sys.argv[2], 16); e = int(sys.argv[3], 16)
    while a < e:
        t, n = dis(m, a)
        print('%04X  %-12s %s' % (a, ' '.join('%02X' % m[a + i] for i in range(n)), t))
        a += n
