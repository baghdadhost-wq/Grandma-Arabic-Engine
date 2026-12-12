#!/usr/bin/env python3
"""Generate src/gae_ucd_data.h from the official Unicode Character Database.

Usage: python3 tools/gen_ucd_tables.py <UCD_DIR> <out_header>

UCD_DIR must contain the official UCD files (UnicodeData.txt, ArabicShaping.txt,
BidiBrackets.txt, BidiMirroring.txt, LineBreak.txt, EastAsianWidth.txt,
DerivedCoreProperties.txt, emoji/emoji-data.txt, extracted/DerivedBidiClass.txt,
auxiliary/GraphemeBreakProperty.txt, auxiliary/WordBreakProperty.txt).
Each property is stored as a sorted run table: uint32 entry = (start << 8) | value.
Lookups are a binary search over run starts (no heap, read-only flash data).
"""
import os, re, sys

MAXCP = 0x110000

def parse_ranges(path):
    """yield (lo, hi, fields[1:]) for data lines; also returns @missing lines"""
    data, missing = [], []
    for line in open(path, encoding='utf-8'):
        m = re.match(r'#\s*@missing:\s*([0-9A-F]+)\.\.([0-9A-F]+)\s*;\s*(.*)$', line)
        if m:
            missing.append((int(m.group(1),16), int(m.group(2),16), [f.strip() for f in m.group(3).split(';')]))
            continue
        line = line.split('#',1)[0].strip()
        if not line: continue
        f = [x.strip() for x in line.split(';')]
        r = f[0]
        if '..' in r: lo, hi = (int(x,16) for x in r.split('..'))
        else: lo = hi = int(r,16)
        data.append((lo, hi, f[1:]))
    return data, missing

def unicode_data(ucd):
    gc = ['Cn']*MAXCP; decomp = {}
    first = None
    for line in open(os.path.join(ucd,'UnicodeData.txt'), encoding='utf-8'):
        f = line.rstrip('\n').split(';')
        cp = int(f[0],16); name = f[1]
        if name.endswith(', First>'): first = cp; continue
        if name.endswith(', Last>'):
            for c in range(first, cp+1): gc[c] = f[2]
            continue
        gc[cp] = f[2]
        if f[5]: decomp[cp] = f[5]
    return gc, decomp

def runs(arr):
    out = []; prev = None
    for cp, v in enumerate(arr):
        if v != prev: out.append((cp, v)); prev = v
    return out

BC = ['L','R','AL','EN','ES','ET','AN','CS','NSM','BN','B','S','WS','ON','LRE','LRO','RLE','RLO','PDF','LRI','RLI','FSI','PDI']
BC_LONG = {'Left_To_Right':'L','Right_To_Left':'R','Arabic_Letter':'AL','European_Number':'EN','European_Separator':'ES',
 'European_Terminator':'ET','Arabic_Number':'AN','Common_Separator':'CS','Nonspacing_Mark':'NSM','Boundary_Neutral':'BN',
 'Paragraph_Separator':'B','Segment_Separator':'S','White_Space':'WS','Other_Neutral':'ON','Left_To_Right_Embedding':'LRE',
 'Left_To_Right_Override':'LRO','Right_To_Left_Embedding':'RLE','Right_To_Left_Override':'RLO','Pop_Directional_Format':'PDF',
 'Left_To_Right_Isolate':'LRI','Right_To_Left_Isolate':'RLI','First_Strong_Isolate':'FSI','Pop_Directional_Isolate':'PDI'}
LB = ['XX','BK','CR','LF','CM','NL','SG','WJ','ZW','GL','SP','ZWJ','B2','BA','BB','HY','CB','CL','CP','EX','IN','NS','OP','QU',
      'IS','NU','PO','PR','SY','AI','AK','AL','AP','AS','CJ','EB','EM','H2','H3','HL','ID','JL','JV','JT','RI','SA','VF','VI']
GCB = ['Other','CR','LF','Control','Extend','ZWJ','Regional_Indicator','Prepend','SpacingMark','L','V','T','LV','LVT']
INCB = ['None','Linker','Consonant','Extend']
WB = ['Other','CR','LF','Newline','Extend','ZWJ','Regional_Indicator','Format','Katakana','Hebrew_Letter','ALetter',
      'Single_Quote','Double_Quote','MidNumLet','MidLetter','MidNum','Numeric','ExtendNumLet','WSegSpace']
JT = ['U','R','L','D','C','T']
LBX_QU_PI, LBX_QU_PF, LBX_EA_FWH, LBX_PICT_CN, LBX_MN_MC = 1, 2, 4, 8, 16

def main(ucd, out):
    gc, decomp = unicode_data(ucd)
    # ---- bidi class
    bc = ['L']*MAXCP
    data, missing = parse_ranges(os.path.join(ucd,'extracted','DerivedBidiClass.txt'))
    for lo,hi,f in missing:
        v = BC_LONG.get(f[-1], f[-1])
        for c in range(lo,hi+1): bc[c] = v
    for lo,hi,f in data:
        for c in range(lo,hi+1): bc[c] = f[0]
    # ---- joining type (ArabicShaping explicit; else T for Mn/Me/Cf; else U)
    jt = ['U']*MAXCP
    for c in range(MAXCP):
        if gc[c] in ('Mn','Me','Cf'): jt[c] = 'T'
    data,_ = parse_ranges(os.path.join(ucd,'ArabicShaping.txt'))
    for lo,hi,f in data:
        for c in range(lo,hi+1): jt[c] = f[1]
    # ---- line break
    lb = ['XX']*MAXCP
    data, missing = parse_ranges(os.path.join(ucd,'LineBreak.txt'))
    for lo,hi,f in missing:
        for c in range(lo,hi+1): lb[c] = f[-1]
    for lo,hi,f in data:
        for c in range(lo,hi+1): lb[c] = f[0]
    ea = ['N']*MAXCP
    data, missing = parse_ranges(os.path.join(ucd,'EastAsianWidth.txt'))
    for lo,hi,f in missing:
        for c in range(lo,hi+1): ea[c] = f[-1]
    for lo,hi,f in data:
        for c in range(lo,hi+1): ea[c] = f[0]
    pict = [0]*MAXCP
    data,_ = parse_ranges(os.path.join(ucd,'emoji','emoji-data.txt'))
    for lo,hi,f in data:
        if f[0] == 'Extended_Pictographic':
            for c in range(lo,hi+1): pict[c] = 1
    lbx = [0]*MAXCP
    for c in range(MAXCP):
        v = 0
        if lb[c] == 'QU' and gc[c] == 'Pi': v |= LBX_QU_PI
        if lb[c] == 'QU' and gc[c] == 'Pf': v |= LBX_QU_PF
        if ea[c] in ('F','W','H'): v |= LBX_EA_FWH
        if pict[c] and gc[c] == 'Cn': v |= LBX_PICT_CN
        if gc[c] in ('Mn','Mc'): v |= LBX_MN_MC
        lbx[c] = v
    # ---- grapheme + InCB + ExtPict
    gcb = ['Other']*MAXCP
    data,_ = parse_ranges(os.path.join(ucd,'auxiliary','GraphemeBreakProperty.txt'))
    for lo,hi,f in data:
        for c in range(lo,hi+1): gcb[c] = f[0]
    incb = ['None']*MAXCP
    data,_ = parse_ranges(os.path.join(ucd,'DerivedCoreProperties.txt'))
    for lo,hi,f in data:
        if f[0] == 'InCB':
            for c in range(lo,hi+1): incb[c] = f[1]
    gv = [GCB.index(gcb[c]) | (INCB.index(incb[c])<<4) | (pict[c]<<6) for c in range(MAXCP)]
    wb = ['Other']*MAXCP
    data,_ = parse_ranges(os.path.join(ucd,'auxiliary','WordBreakProperty.txt'))
    for lo,hi,f in data:
        for c in range(lo,hi+1): wb[c] = f[0]
    # ---- mirroring + brackets
    mir = []
    data,_ = parse_ranges(os.path.join(ucd,'BidiMirroring.txt'))
    for lo,hi,f in data: mir.append((lo, int(f[0],16)))
    br = []
    data,_ = parse_ranges(os.path.join(ucd,'BidiBrackets.txt'))
    for lo,hi,f in data: br.append((lo, int(f[0],16), f[1]))
    assert all(a<0x10000 and b<0x10000 for a,b in mir) and all(a<0x10000 for a,_,_ in br)
    # ---- Arabic presentation forms from compatibility decompositions
    forms = {}   # base -> [iso,fin,ini,med]
    lig2 = {}    # (lam, alef) -> [iso, fin]
    lig_n = {}   # multi-cp isolated ligatures (e.g. Allah)
    tagidx = {'<isolated>':0,'<final>':1,'<initial>':2,'<medial>':3}
    for cp in sorted(decomp):
        if not (0xFB50 <= cp <= 0xFDFF or 0xFE70 <= cp <= 0xFEFF): continue
        parts = decomp[cp].split()
        if parts[0] not in tagidx: continue
        seq = [int(x,16) for x in parts[1:]]
        t = tagidx[parts[0]]
        if len(seq) == 1:
            b = seq[0]
            if gc[b] in ('Mn',): continue  # spacing mark forms are not joining forms
            forms.setdefault(b,[0,0,0,0])
            if forms[b][t] == 0: forms[b][t] = cp
        elif len(seq) == 2 and seq[0] == 0x0644 and seq[1] in (0x0622,0x0623,0x0625,0x0627) and t in (0,1):
            lig2.setdefault(seq[1],[0,0])[t] = cp
        elif t == 0 and seq == [0x0627,0x0644,0x0644,0x0647]:
            lig_n[cp] = seq
    # keep only joining (R/D/L/C) letters that are not transparent
    forms = {b:v for b,v in forms.items() if jt[b] in ('R','D','L','C','U') and gc[b].startswith('L') or b==0x0621}
    L = []
    L.append('/* AUTO-GENERATED by tools/gen_ucd_tables.py from the official Unicode Character Database.')
    L.append(' * Do not edit by hand. Source: UCD %s (see ucd/ReadMe.txt). */' % ucd_version(ucd))
    L.append('#ifndef GAE_UCD_DATA_H\n#define GAE_UCD_DATA_H\n#include <stdint.h>')
    L.append('#define GAE_UCD_VERSION "%s"' % ucd_version(ucd))
    total = 0
    def emit_runs(name, arr, names=None):
        nonlocal total
        r = runs(arr if names is None else [names.index(x) for x in arr])
        L.append('#define %s_N %d' % (name.upper(), len(r)))
        L.append('static const uint32_t T_%s[%d] = {' % (name, len(r)))
        row = []
        for cp,v in r:
            row.append('0x%08X' % ((cp<<8)|v))
            if len(row) == 8: L.append('  '+','.join(row)+','); row=[]
        if row: L.append('  '+','.join(row)+',')
        L.append('};')
        total += 4*len(r)
        print('%-14s runs=%5d bytes=%6d' % (name, len(r), 4*len(r)))
    emit_runs('gae_ucd_bc', bc, BC)
    emit_runs('gae_ucd_jt', jt, JT)
    emit_runs('gae_ucd_lb', lb, LB)
    emit_runs('gae_ucd_lbx', lbx)
    emit_runs('gae_ucd_gcb', gv)
    emit_runs('gae_ucd_wb', wb, WB)
    L.append('#define GAE_UCD_MIRROR_N %d' % len(mir))
    L.append('static const uint16_t T_gae_ucd_mirror[%d][2] = {' % len(mir))
    for i in range(0,len(mir),6): L.append('  '+','.join('{0x%04X,0x%04X}'%p for p in mir[i:i+6])+',')
    L.append('};'); total += 4*len(mir)
    L.append('#define GAE_UCD_BRACKET_N %d' % len(br))
    L.append('/* cp, paired bracket, type (1=open, 2=close) */')
    L.append('static const uint16_t T_gae_ucd_bracket[%d][3] = {' % len(br))
    for i in range(0,len(br),5): L.append('  '+','.join('{0x%04X,0x%04X,%d}'%(a,b,1 if t=='o' else 2) for a,b,t in br[i:i+5])+',')
    L.append('};'); total += 6*len(br)
    fl = sorted(forms.items())
    L.append('#define GAE_UCD_FORMS_N %d' % len(fl))
    L.append('/* base, isolated, final, initial, medial (0 = form not encoded) */')
    L.append('static const uint16_t T_gae_ucd_forms[%d][5] = {' % len(fl))
    for i in range(0,len(fl),3): L.append('  '+','.join('{0x%04X,0x%04X,0x%04X,0x%04X,0x%04X}'%(b,*v) for b,v in fl[i:i+3])+',')
    L.append('};'); total += 10*len(fl)
    ll = sorted(lig2.items())
    L.append('#define GAE_UCD_LAMALEF_N %d' % len(ll))
    L.append('static const uint16_t T_gae_ucd_lamalef[%d][3] = { %s };' % (len(ll), ','.join('{0x%04X,0x%04X,0x%04X}'%(a,*v) for a,v in ll)))
    total += 6*len(ll)
    for cp,seq in lig_n.items(): L.append('#define GAE_UCD_LIG_ALLAH 0x%04X' % cp)
    L.append('#define GAE_UCD_TABLE_BYTES %d' % total)
    L.append('#endif')
    open(out,'w').write('\n'.join(L)+'\n')
    print('forms', len(fl), 'lamalef', len(ll), 'mirror', len(mir), 'brackets', len(br), 'total bytes', total)

def ucd_version(ucd):
    for line in open(os.path.join(ucd,'auxiliary','LineBreakTest.txt'), encoding='utf-8'):
        m = re.search(r'LineBreakTest-([0-9.]+)\.txt', line)
        if m: return m.group(1)
    return 'unknown'

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
