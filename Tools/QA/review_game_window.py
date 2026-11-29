"""Capture/input only the live manual review PID; use the existing CUDA Python for Pillow."""
import argparse
import ctypes as c
from ctypes import wintypes as w
import json
from pathlib import Path
import re
import time
from PIL import ImageGrab

ap=argparse.ArgumentParser()
ap.add_argument('label')
ap.add_argument('--execute',action='store_true')
ap.add_argument('--key',choices=['W','A','S','D','E','F','Q','V','H','TAB','ESC','ENTER','SPACE'])
ap.add_argument('--seconds',type=float,default=.1)
ap.add_argument('--click',type=int,nargs=2,metavar=('X','Y'))
ap.add_argument('--size',type=int,nargs=2,metavar=('WIDTH','HEIGHT'))
a=ap.parse_args()
assert re.fullmatch(r'[A-Za-z0-9_-]+',a.label) and 0<a.seconds<=3
root=Path(__file__).resolve().parents[2]
active=root/'Saved/Automation/Review/active.json'
assert 0<=time.time()-active.stat().st_mtime<600,'Manual review record is stale'
state=json.loads(active.read_text(encoding='utf-8'))
assert state['mode']=='manual','Only an active manual review may receive OS input'
pid=state['pid']
k=c.WinDLL('kernel32',use_last_error=True)
k.OpenProcess.argtypes=[w.DWORD,w.BOOL,w.DWORD];k.OpenProcess.restype=w.HANDLE
k.QueryFullProcessImageNameW.argtypes=[w.HANDLE,w.DWORD,w.LPWSTR,c.POINTER(w.DWORD)]
k.CloseHandle.argtypes=[w.HANDLE]
process=k.OpenProcess(0x1000,False,pid);assert process,'Manual review process has exited'
try:
    executable=c.create_unicode_buffer(32768);length=w.DWORD(len(executable))
    assert k.QueryFullProcessImageNameW(process,0,executable,c.byref(length))
    assert Path(executable.value)==Path('C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe'),'Review PID does not belong to the expected engine'
finally:k.CloseHandle(process)
u=c.WinDLL('user32',use_last_error=True)
u.GetForegroundWindow.restype=w.HWND
u.GetWindowThreadProcessId.argtypes=[w.HWND,c.POINTER(w.DWORD)]
u.GetClientRect.argtypes=[w.HWND,c.POINTER(w.RECT)]
u.GetWindowRect.argtypes=[w.HWND,c.POINTER(w.RECT)]
u.SetWindowPos.argtypes=[w.HWND,w.HWND,c.c_int,c.c_int,c.c_int,c.c_int,w.UINT]
u.ClientToScreen.argtypes=[w.HWND,c.POINTER(w.POINT)]
u.SetForegroundWindow.argtypes=[w.HWND]
u.BringWindowToTop.argtypes=[w.HWND]
u.ShowWindow.argtypes=[w.HWND,c.c_int]
u.AttachThreadInput.argtypes=[w.DWORD,w.DWORD,w.BOOL]
u.IsWindowVisible.argtypes=[w.HWND]
u.IsWindow.argtypes=[w.HWND]
found=[]
callback=c.WINFUNCTYPE(w.BOOL,w.HWND,w.LPARAM)
def visit(hwnd,param):
    owner=w.DWORD();u.GetWindowThreadProcessId(hwnd,c.byref(owner))
    if owner.value==pid and u.IsWindowVisible(hwnd):
        rect=w.RECT();u.GetClientRect(hwnd,c.byref(rect))
        if rect.right>=640 and rect.bottom>=360:found.append((hwnd,rect.right,rect.bottom))
    return True
u.EnumWindows(callback(visit),0)
assert found,'The manual review game window is not available'
hwnd,width,height=max(found,key=lambda x:x[1]*x[2])
if a.execute and u.GetForegroundWindow()!=hwnd:
    current=c.WinDLL('kernel32').GetCurrentThreadId()
    foreground=u.GetWindowThreadProcessId(u.GetForegroundWindow(),None)
    attached=foreground!=current and u.AttachThreadInput(current,foreground,True)
    try:
        u.ShowWindow(hwnd,9);u.BringWindowToTop(hwnd);u.SetForegroundWindow(hwnd)
    finally:
        if attached:u.AttachThreadInput(current,foreground,False)
    time.sleep(.2)
assert u.GetForegroundWindow()==hwnd,'Review window must have focus; no other app will be captured or controlled'
if a.size:
    assert a.execute
    requested_width,requested_height=a.size
    assert 640<=requested_width<=2560 and 360<=requested_height<=1440
    frame=w.RECT();assert u.GetWindowRect(hwnd,c.byref(frame))
    outer_width=requested_width+frame.right-frame.left-width
    outer_height=requested_height+frame.bottom-frame.top-height
    assert outer_width<=u.GetSystemMetrics(0) and outer_height<=u.GetSystemMetrics(1),'Requested client must fit on the screen'
    assert u.SetWindowPos(hwnd,None,0,0,outer_width,outer_height,4)
    time.sleep(.5)
    rect=w.RECT();assert u.GetClientRect(hwnd,c.byref(rect));width,height=rect.right,rect.bottom
origin=w.POINT(0,0);assert u.ClientToScreen(hwnd,c.byref(origin))
class Mouse(c.Structure):
    _fields_=[('dx',w.LONG),('dy',w.LONG),('data',w.DWORD),('flags',w.DWORD),('time',w.DWORD),('extra',c.c_size_t)]
class Keyboard(c.Structure):
    _fields_=[('vk',w.WORD),('scan',w.WORD),('flags',w.DWORD),('time',w.DWORD),('extra',c.c_size_t)]
class Payload(c.Union):_fields_=[('mouse',Mouse),('keyboard',Keyboard)]
class Input(c.Structure):_fields_=[('kind',w.DWORD),('payload',Payload)]
assert c.sizeof(Input)==40
u.SendInput.argtypes=[w.UINT,c.c_void_p,c.c_int]
def send(item):
    assert u.GetForegroundWindow()==hwnd,'Review lost focus'
    assert u.SendInput(1,c.byref(item),c.sizeof(item))==1,c.get_last_error()
if a.key or a.click:
    assert a.execute,'OS input requires --execute'
    if a.key:
        vk={'TAB':9,'ESC':27,'ENTER':13,'SPACE':32}.get(a.key,ord(a.key[0]))
        send(Input(1,Payload(keyboard=Keyboard(vk,0,0,0,0))))
        try:time.sleep(a.seconds)
        finally:
            item=Input(1,Payload(keyboard=Keyboard(vk,0,2,0,0)))
            assert u.SendInput(1,c.byref(item),c.sizeof(item))==1
    if a.click:
        x,y=a.click;assert 0<=x<width and 0<=y<height
        u.SetCursorPos(origin.x+x,origin.y+y)
        time.sleep(.12)
        send(Input(0,Payload(mouse=Mouse(0,0,0,2,0,0))))
        time.sleep(.08)
        send(Input(0,Payload(mouse=Mouse(0,0,0,4,0,0))))
    time.sleep(.3)
if not u.IsWindow(hwnd):
    print(json.dumps(dict(pid=pid,window_closed_after_input=True,key=a.key,click=a.click)))
    raise SystemExit(0)
assert u.GetForegroundWindow()==hwnd,'Review lost focus before capture'
folder=root/'Saved/Automation/Review/Stabilization/Window';folder.mkdir(parents=True,exist_ok=True)
ImageGrab.grab(bbox=(origin.x,origin.y,origin.x+width,origin.y+height)).save(folder/(a.label+'.png'))
report=dict(pid=pid,client_size=[width,height],key=a.key,seconds=a.seconds if a.key else None,click=a.click,screenshot=str(folder/(a.label+'.png')))
(folder/(a.label+'.json')).write_text(json.dumps(report,indent=2),encoding='utf-8')
print(json.dumps(report))
