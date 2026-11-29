"""Run only checks directly affected by street, AI and entry changes, sequentially."""
from pathlib import Path
import subprocess
import sys

root=Path(__file__).resolve().parents[2]
for mode in ('layoutverify','movement','lobby','exploration','drone','layoutvisual'):
    label='street-final-20261128-'+mode
    result=subprocess.run([sys.executable,str(root/'Tools/run_review.py'),mode,label],cwd=root)
    if result.returncode:raise SystemExit(result.returncode)
