"""Disassemble a VA range of a PE (x86) with capstone.

Usage: python scripts/disasm.py <binary> <va> [count]
"""
import sys
import capstone
import pefile

pe = pefile.PE(sys.argv[1], fast_load=True)
va = int(sys.argv[2], 16)
count = int(sys.argv[3]) if len(sys.argv) > 3 else 40
base = pe.OPTIONAL_HEADER.ImageBase
data = pe.get_data(va - base, count * 16)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
for i, ins in enumerate(md.disasm(data, va)):
    if i >= count:
        break
    print(f"{ins.address:08x}  {ins.bytes.hex():20} {ins.mnemonic} {ins.op_str}")
