#!/usr/bin/env python3
"""Verify repeated captures, audio metrics, BIOS-required classification and private sweep."""
import csv
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile

with tempfile.TemporaryDirectory(prefix='cl_cp53_') as tmp:
    p=Path(tmp)
    roms=p/'roms';roms.mkdir()
    for n in ('first','second'):
        (p/(n+'.img')).write_bytes(bytes([0xea])*512)
    # Direct sample output on channel 0, then loop forever.
    code=bytes.fromhex('A9 10 8D 22 FD 4C 05 20')
    (roms/'demo.bll').write_bytes(bytes([0x80,8,0x20,0,0,len(code)])+b'BS93'+code)
    lnx=bytearray(64+256);lnx[:4]=b'LYNX';lnx[5]=1;lnx[8]=1
    (roms/'cart.lnx').write_bytes(lnx)
    (roms/'unrelated.bin').write_bytes(b'not a ROM')
    probe=sys.argv[1]
    def run(extra):
        return subprocess.run([probe,'-',str(roms/'demo.bll'),'160000',str(p/'frame')]+extra,capture_output=True,text=True,timeout=20)
    result=run(['--capture-ticks','80000,160000','--audio-stats'])
    assert result.returncode==0,result.stderr
    rows=[x.split(',') for x in result.stdout.strip().splitlines()]
    assert [int(x[0]) for x in rows]==[80000,160000] and all(len(x)==15 for x in rows)
    assert 0<int(rows[0][12])<=int(rows[0][11])<int(rows[1][11])
    assert int(rows[1][13])>0 and int(rows[1][14])>=int(rows[0][14])
    for t in (80000,160000):assert (p/f'frame_{t}.ppm').stat().st_size==48975
    for invalid in ('0,160000','80000,80000,160000','160001','80000','160000,','160000,80000'):
        assert run(['--capture-ticks',invalid]).returncode==2,invalid
    args=[sys.executable,sys.argv[2],'--probe',probe,'--bios',f'original={p/"first.img"}',
          '--bios',f'alternate={p/"second.img"}','--rom-dir',str(roms),
          '--output-dir',str(p/'out'),'--capture-ticks','80000,160000','--workers','2']
    r=subprocess.run(args,capture_output=True,text=True,timeout=30);assert r.returncode==0,r.stderr
    rows=list(csv.DictReader((p/'out/matrix.csv').open()))
    assert len(rows)==11 # two snapshots for each runnable job, one expected rejection
    app=[x for x in rows if x['format']=='BS93'];assert len(app)==6 and all(x['status']=='completed' for x in app)
    for t in ('80000','160000'):
        subset=[x for x in app if x['requested_ticks']==t]
        assert len({x['frame_sha256'] for x in subset})==1 and len({x['pcm_abs_sum'] for x in subset})==1
    block=[x for x in rows if x['status']=='expected_bios_required'];assert len(block)==1 and block[0]['name']=='cart.lnx' and block[0]['bios_mode']=='none'
    for x in app:assert x['rom_sha256']==hashlib.sha256((roms/'demo.bll').read_bytes()).hexdigest()
    assert subprocess.run(args,capture_output=True,text=True,timeout=10).returncode!=0 # no overwrite
