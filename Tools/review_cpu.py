# [AI: ChatGPT] 시작 - 검수 작업 트리 CPU 강제 제한
"""Launch inside a Windows Job before the initial thread can run."""
import ctypes as c
import os
import subprocess
from ctypes import wintypes as w


def budget_mask(available):
    if available <= 0: raise ValueError('No processors available')
    count=max(1,min(2,available.bit_count()//4));result=0
    for _ in range(count):
        bit=available & -available;result|=bit;available^=bit
    return result


class BasicLimits(c.Structure):
    _fields_=[('process_time',c.c_int64),('job_time',c.c_int64),('flags',w.DWORD),
              ('min_ws',c.c_size_t),('max_ws',c.c_size_t),('active_limit',w.DWORD),
              ('affinity',c.c_size_t),('priority',w.DWORD),('scheduling',w.DWORD)]


class IOCounters(c.Structure):
    _fields_=[(name,c.c_uint64) for name in ('read_ops','write_ops','other_ops','read_bytes','write_bytes','other_bytes')]


class ExtendedLimits(c.Structure):
    _fields_=[('basic',BasicLimits),('io',IOCounters),('process_memory',c.c_size_t),
              ('job_memory',c.c_size_t),('peak_process_memory',c.c_size_t),('peak_job_memory',c.c_size_t)]


class CpuRate(c.Structure):
    _fields_=[('flags',w.DWORD),('rate',w.DWORD)]


class Accounting(c.Structure):
    _fields_=[('user',c.c_int64),('kernel',c.c_int64),('period_user',c.c_int64),
              ('period_kernel',c.c_int64),('faults',w.DWORD),('total',w.DWORD),
              ('active',w.DWORD),('terminated',w.DWORD)]


class ThreadEntry(c.Structure):
    _fields_=[('size',w.DWORD),('usage',w.DWORD),('tid',w.DWORD),('pid',w.DWORD),
              ('base_priority',w.LONG),('delta_priority',w.LONG),('flags',w.DWORD)]


kernel=c.WinDLL('kernel32',use_last_error=True)
for name,args,result in [
    ('GetCurrentProcess',[],w.HANDLE),
    ('GetProcessAffinityMask',[w.HANDLE,c.POINTER(c.c_size_t),c.POINTER(c.c_size_t)],w.BOOL),
    ('SetProcessAffinityMask',[w.HANDLE,c.c_size_t],w.BOOL),
    ('GetProcessTimes',[w.HANDLE]+[c.POINTER(w.FILETIME)]*4,w.BOOL),
    ('CreateJobObjectW',[c.c_void_p,w.LPCWSTR],w.HANDLE),
    ('SetInformationJobObject',[w.HANDLE,c.c_int,c.c_void_p,w.DWORD],w.BOOL),
    ('QueryInformationJobObject',[w.HANDLE,c.c_int,c.c_void_p,w.DWORD,c.c_void_p],w.BOOL),
    ('AssignProcessToJobObject',[w.HANDLE,w.HANDLE],w.BOOL),
    ('CreateToolhelp32Snapshot',[w.DWORD,w.DWORD],w.HANDLE),
    ('Thread32First',[w.HANDLE,c.POINTER(ThreadEntry)],w.BOOL),
    ('Thread32Next',[w.HANDLE,c.POINTER(ThreadEntry)],w.BOOL),
    ('OpenThread',[w.DWORD,w.BOOL,w.DWORD],w.HANDLE),
    ('ResumeThread',[w.HANDLE],w.DWORD),
    ('CloseHandle',[w.HANDLE],w.BOOL),
]:
    function=getattr(kernel,name);function.argtypes=args;function.restype=result


def checked(ok):
    if not ok: raise c.WinError(c.get_last_error())


def current_mask(handle=None):
    available,system=c.c_size_t(),c.c_size_t()
    checked(kernel.GetProcessAffinityMask(handle or kernel.GetCurrentProcess(),c.byref(available),c.byref(system)))
    return available.value


def set_mask(mask):
    checked(kernel.SetProcessAffinityMask(kernel.GetCurrentProcess(),mask))


def cpu_seconds(process):
    created,exited,system,user=(w.FILETIME() for _ in range(4))
    checked(kernel.GetProcessTimes(w.HANDLE(int(process._handle)),c.byref(created),c.byref(exited),c.byref(system),c.byref(user)))
    return ((system.dwHighDateTime<<32)+system.dwLowDateTime+(user.dwHighDateTime<<32)+user.dwLowDateTime)/10000000


def guard_failure(mask,allowed,cpu_percent,cap):
    if mask & ~allowed:return 'Process affinity escaped the job budget'
    # Allow short accounting/scheduler jitter, but stop a clear overshoot immediately.
    if cpu_percent>cap+8:return 'Process-tree CPU exceeded its expected hard cap'
    return ''


class ReviewJob:
    def __init__(self,mask):
        self.handle=kernel.CreateJobObjectW(None,None);checked(self.handle)
        self.mask=mask
        self.rate=max(1,int(mask.bit_count()*10000/(os.cpu_count() or 1)))
        try:
            limits=ExtendedLimits()
            # CPU subsets are allowed; expanding outside the job's mask is forbidden.
            limits.basic.flags=0x10|0x4000|0x2000
            limits.basic.affinity=mask
            checked(kernel.SetInformationJobObject(self.handle,9,c.byref(limits),c.sizeof(limits)))
            rate=CpuRate(0x1|0x4,self.rate)
            checked(kernel.SetInformationJobObject(self.handle,15,c.byref(rate),c.sizeof(rate)))
        except BaseException:
            self.close();raise

    def stats(self):
        data=Accounting();limits=ExtendedLimits();rate=CpuRate()
        checked(kernel.QueryInformationJobObject(self.handle,1,c.byref(data),c.sizeof(data),None))
        checked(kernel.QueryInformationJobObject(self.handle,9,c.byref(limits),c.sizeof(limits),None))
        checked(kernel.QueryInformationJobObject(self.handle,15,c.byref(rate),c.sizeof(rate),None))
        return {'total_cpu_seconds':(data.user+data.kernel)/10000000,
                'active_processes':data.active,'total_processes':data.total,
                'peak_job_commit_mb':limits.peak_job_memory/(1024*1024),
                'configured_affinity_mask':limits.basic.affinity,'configured_cpu_hard_cap_percent':rate.rate/100}

    def close(self):
        if self.handle:
            kernel.CloseHandle(self.handle);self.handle=None

    def __del__(self):
        self.close()


def resume_initial_thread(process):
    snapshot=kernel.CreateToolhelp32Snapshot(0x4,0)
    if snapshot==c.c_void_p(-1).value:raise c.WinError(c.get_last_error())
    ids=[];entry=ThreadEntry();entry.size=c.sizeof(entry)
    try:
        more=kernel.Thread32First(snapshot,c.byref(entry))
        while more:
            if entry.pid==process.pid:ids.append(entry.tid)
            more=kernel.Thread32Next(snapshot,c.byref(entry))
    finally:kernel.CloseHandle(snapshot)
    if len(ids)!=1:raise RuntimeError('Cannot identify the suspended initial thread safely')
    thread=kernel.OpenThread(0x2,False,ids[0]);checked(thread)
    try:
        if kernel.ResumeThread(thread)==0xffffffff:raise c.WinError(c.get_last_error())
    finally:kernel.CloseHandle(thread)


def launch_review(args,**kwargs):
    original=current_mask();limited=budget_mask(original);job=ReviewJob(limited)
    process=None
    try:
        kwargs['creationflags']=kwargs.get('creationflags',0)|0x4  # CREATE_SUSPENDED
        process=subprocess.Popen(args,**kwargs)
        checked(kernel.AssignProcessToJobObject(job.handle,w.HANDLE(int(process._handle))))
        process.review_job=job
        resume_initial_thread(process)
    except BaseException:
        if process is not None:
            process.kill();process.wait(timeout=5)
        job.close();raise
    return process,{'available_logical_processors':original.bit_count(),
                    'review_logical_processors':limited.bit_count(),'affinity_mask':limited,
                    'job_cpu_hard_cap_percent':job.rate/100,'assigned_before_resume':True}
# [AI] 끝
