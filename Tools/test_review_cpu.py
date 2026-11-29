# [AI: ChatGPT] 시작 - CPU 제한의 가벼운 검증
import json
import subprocess
import sys
from review_cpu import budget_mask, current_mask, launch_review, guard_failure

assert budget_mask(0b111111111111).bit_count() == 2
assert budget_mask(0b1111).bit_count() == 1
assert budget_mask(0b10100000) == 0b100000
try:
    budget_mask(0)
    raise AssertionError('Empty mask accepted')
except ValueError:
    pass
original = current_mask()
assert not guard_failure(3,3,17,16.66)
assert guard_failure(4095,3,10,16.66)
assert guard_failure(3,3,70,16.66)
# This child and grandchild only read their own masks; no workload or Unreal launch.
code = "import json,subprocess,sys;from review_cpu import current_mask;print(json.dumps([current_mask(),int(subprocess.check_output([sys.executable,'-c','from review_cpu import current_mask;print(current_mask())']).strip())]))"
child, budget = launch_review([sys.executable, '-c', code], cwd=__file__.rsplit('\\',1)[0],
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                              creationflags=subprocess.CREATE_NO_WINDOW|subprocess.BELOW_NORMAL_PRIORITY_CLASS)
out, error = child.communicate(timeout=10)
assert child.returncode == 0, error
assert json.loads(out) == [budget['affinity_mask'], budget['affinity_mask']]
assert current_mask() == original
assert child.review_job.stats()['total_processes']>=2
assert child.review_job.stats()['configured_affinity_mask']==budget['affinity_mask']
assert child.review_job.stats()['configured_cpu_hard_cap_percent']==budget['job_cpu_hard_cap_percent']
child.review_job.close()
# A runtime widening attempt must be refused, without creating a CPU workload.
code="from review_cpu import set_mask,current_mask;\ntry:\n set_mask("+str(original)+"); print('expanded',current_mask())\nexcept OSError:\n print('blocked',current_mask())"
child, budget = launch_review([sys.executable,'-c',code],cwd=__file__.rsplit('\\',1)[0],
    stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,creationflags=subprocess.CREATE_NO_WINDOW)
out,error=child.communicate(timeout=10)
assert child.returncode==0,error
assert out.strip().split()[-1]==str(budget['affinity_mask']),out
child.review_job.close()
try:
    launch_review(['C:/__missing_review_cpu_test__.exe'])
    raise AssertionError('Missing executable accepted')
except FileNotFoundError:
    pass
assert current_mask() == original
# Closing this owner must also stop a still-running child in the job.
child, budget = launch_review([sys.executable,'-c','import time;time.sleep(30)'],creationflags=subprocess.CREATE_NO_WINDOW)
child.review_job.close()
child.wait(timeout=5)  # Without the job close this child would still sleep for 30 seconds.
assert child.poll() is not None
print(json.dumps({'status':'passed','child_and_grandchild_inherit_limit':True,
                  'runtime_affinity_cannot_escape_job':True,
                  'parent_unchanged_on_success_and_failure':True, **budget}))
# [AI] 끝
