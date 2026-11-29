"""Sequential checks for the new source takes and the directly affected gameplay paths."""
from pathlib import Path
import subprocess
import sys

root=Path(__file__).resolve().parents[2]
for mode in ('v4verify','v4compare','exploration','input','presentation','drone','movement','v4motion','v4motiongpu','layoutvisual'):
    label='updated-final-20261128-'+mode
    command=[sys.executable,str(root/'Tools/run_review.py'),mode,label]
    if mode=='v4motion':command=[sys.executable,str(root/'Tools/QA/run_diver_motion_review.py'),mode,label]
    result=subprocess.run(command,cwd=root)
    if result.returncode:raise SystemExit(result.returncode)
