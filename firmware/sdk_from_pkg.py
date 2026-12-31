"""Take the three Apache-2.0 SDK files out of SLOOP's own released package and check them against the hashes SLOOP pins.
  sdk_from_pkg.py SLOOP_DIR OUT_SDK_DIR   (then AC79_SDK=OUT_SDK_DIR)"""
import sys, struct, hashlib
from pathlib import Path
S=Path(sys.argv[1]).resolve(); sys.path.insert(0,str(S/"tools"))
import fm1pkg_make as m, build
raw=next((S/"docs/firmware").glob("*.fwsc")).read_bytes()
lg=b"".join(raw[i*48:i*48+47] for i in range(20))+raw[960:]
def parse(b,o):
    x=bytearray(b[o:o+32]); return x
e=bytearray(lg[0x40:0x90]); m.enc(e,0,0x50); off,n=struct.unpack_from("<II",e,8)
f=bytearray(lg[off:off+n])
h=bytearray(f[32:64]); m.enc(h,0,32); d,o,sz=struct.unpack_from("<HII",h,2)
spl=bytes(f[o:o+sz])
r=f[0x4000:]; m.sfc(r,0,len(r),0,m.KEY)
c=struct.unpack_from("<HII",r,64+2); cfg=bytes(r[c[1]:c[1]+c[2]])
blk=0x120+m.APP_SLOT+c[2]; q=struct.unpack_from("<HII",r,blk+32+2); eq=bytes(r[blk+q[1]:blk+q[1]+q[2]])
for k,v in {"uboot.boot":spl,"cfg_tool.bin":cfg,"cfg/eq_cfg_hw.bin":eq}.items():
    if hashlib.sha256(v).hexdigest()!=build.SDK_SHA256[k]: sys.exit(f"{k}: not the pinned file ({len(v)} B)")
    p=Path(sys.argv[2])/"cpu/wl82/tools"/k; p.parent.mkdir(parents=True,exist_ok=True); p.write_bytes(v); print("ok",k,len(v))
