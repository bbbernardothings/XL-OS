#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build an XL OS tree (from add_xlos.py) with the FM-1's own compiler into a package an FM-1 can install.
  JIELI_TOOLCHAIN=... AC79_SDK=... mk_package.py TREE EDITION(0 Phill, 1 Maty, 2 James) OUT.fwsc
Not SLOOP's build.sh: that would generate the recordings afresh and undo the trim."""
import sys
from pathlib import Path

d, ed, out = Path(sys.argv[1]).resolve(), int(sys.argv[2]), Path(sys.argv[3]).resolve()
sys.path.insert(0, str(d / "tools"))
import build  # noqa: E402
import fm1pkg_make as m  # noqa: E402

build.OUT.mkdir(parents=True, exist_ok=True)
build.CFLAGS.append(f"-DEDITION={ed}")
ota = build.build_loader()
img, *rest = build.build_app()
errors, notes = build.check(img, *rest)
errors += build.mmio_check()
print(*notes, sep="\n")
if errors:
    sys.exit("problems: " + "; ".join(errors))
pkg = m.ufw(m.flash_image(img, m.KEY), ota, build.PRODUCT)
(build.OUT / "felucca.fwsc").write_bytes(pkg)
out.write_bytes(pkg)
print(f"{out.name}: {len(pkg)} B, identity {build.PRODUCT}, app {len(img)} of {m.APP_SLOT} B")
