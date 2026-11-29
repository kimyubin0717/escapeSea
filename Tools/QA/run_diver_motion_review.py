"""Run only the missing diver transitions and sample shared GPU/system memory."""
import ctypes
import json
from pathlib import Path
import subprocess
import sys
import time

root = Path(__file__).resolve().parents[2]
record = root / 'Saved/Automation/Review'
mode = sys.argv[1] if len(sys.argv)>1 else 'divermotion'
label = sys.argv[2] if len(sys.argv)>2 else 'diver-motion-final-20261128'
assert mode in ('divermotion','v4motion','layoutvisual','rigreview','manual','route')
assert label.replace('-','').replace('_','').isalnum()


class MemoryStatus(ctypes.Structure):
    _fields_ = [('length', ctypes.c_ulong), ('load', ctypes.c_ulong)] + [
        (name, ctypes.c_ulonglong) for name in
        ('total_physical', 'available_physical', 'total_page', 'available_page', 'total_virtual', 'available_virtual', 'extended')]


def sample():
    status = MemoryStatus()
    status.length = ctypes.sizeof(status)
    if not ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(status)):
        raise ctypes.WinError()
    row = {'time': time.time(), 'system_ram_used_percent': status.load,
           'system_ram_total_mib': status.total_physical / 1024**2,
           'system_ram_used_mib': (status.total_physical - status.available_physical) / 1024**2}
    try:
        query = subprocess.run(['nvidia-smi', '--query-gpu=utilization.gpu,memory.used,memory.total',
                                '--format=csv,noheader,nounits'], capture_output=True, text=True, timeout=3, check=True)
        gpu, used, total = map(float, query.stdout.strip().splitlines()[0].split(','))
        row.update(gpu_percent=gpu, gpu_used_mib=used, gpu_total_mib=total)
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        row['gpu_sample_error'] = str(error)
    return row


if __name__ == '__main__':
    samples = [sample()]
    with (record / (label + '-monitor.log')).open('w', encoding='utf-8') as output:
        command=[sys.executable,str(root/'Tools/run_review.py'),mode,label]
        if '--held-input' in sys.argv:
            assert mode=='manual'
            command.append('--held-input')
        if '--resume' in sys.argv:
            assert mode=='route'
            command.append('--resume')
        process = subprocess.Popen(command,
                                   cwd=root, stdout=output, stderr=subprocess.STDOUT)
        try:
            while process.poll() is None:
                try:
                    process.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    samples.append(sample())
        finally:
            if process.poll() is None:
                process.terminate()
                process.wait(timeout=10)
    assert samples and all(s['system_ram_total_mib'] > 0 for s in samples)
    path = record / (label + '-resources.json')
    path.write_text(json.dumps({'samples': samples, 'scope': 'GPU and system RAM include other desktop apps'}, indent=2), encoding='utf-8')
    print(json.dumps({'exit': process.returncode, 'samples': len(samples), 'resources': str(path)}))
    sys.exit(process.returncode)
