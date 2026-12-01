#!/usr/bin/env python3
"""Exercise the headless input timeline using a synthetic BS93 program."""
import pathlib
import subprocess
import sys
import tempfile

with tempfile.TemporaryDirectory(prefix='cl_cp46_') as tmp:
    p=pathlib.Path(tmp)
    (p/'bios.img').write_bytes(bytes([0xea])*512)
    # First wait for A to be held, then wait for its release, then park at $200e.
    code=bytes.fromhex('AD B0 FC 29 01 F0 F9 AD B0 FC 29 01 D0 F9 4C 0E 20')
    (p/'input.bll').write_bytes(bytes([0x80,8,0x20,0,0,len(code)])+b'BS93'+code)
    cmd=[sys.argv[1],str(p/'bios.img'),str(p/'input.bll'),'160000',str(p/'frame.ppm')]
    def run(plan=None):
        args=cmd[:]
        if plan is not None:
            (p/'input.csv').write_text(plan)
            args+=['--input-plan',str(p/'input.csv')]
        return subprocess.run(args,capture_output=True,text=True,timeout=15)
    def pc(plan=None):
        result=run(plan);assert result.returncode==0,result.stderr
        row=result.stdout.strip().split(',');assert len(row)==10 and row[3]=='0' and row[7]=='0'
        assert (p/'frame.ppm').stat().st_size==48975
        return int(row[2])
    assert 0x2000<=pc()<=0x2005
    assert 0x2007<=pc('2,A,1\n')<=0x200c
    assert pc('# press then release\n2,A,1\n4,A,0\n')==0x200e
    for invalid in ('3,A,1\n2,A,0\n','1,Invalid,1\n','1,A,2\n','10,A,1\n','-1,A,1\n','1,A\n'):
        assert run(invalid).returncode==2,invalid
