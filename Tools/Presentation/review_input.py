"""Opt-in, bounded input for the game PID recorded by qa_session.py.

Preparation is safe to inspect. Run without --execute to print the plan only.
"""
import argparse
import ctypes as c
from ctypes import wintypes as w
import json
from pathlib import Path
import time

ap=argparse.ArgumentParser()
ap.add_argument('session',type=Path)
ap.add_argument('--key',choices=['W','A','S','D','UP','DOWN','LEFT','RIGHT'])
ap.add_argument('--shift',action='store_true')
ap.add_argument('--seconds',type=float,default=1)
ap.add_argument('--mouse-x',type=float,default=0)
ap.add_argument('--mouse-y',type=float,default=0)
ap.add_argument('--execute',action='store_true')
args=ap.parse_args()
assert 0<args.seconds<=8 and abs(args.mouse_x)<=300 and abs(args.mouse_y)<=300
state=json.loads((args.session/'session.json').read_text())
pid=state['pid']
plan={'pid':pid,'key':args.key,'shift':args.shift,'seconds':args.seconds,'mouse_velocity':[args.mouse_x,args.mouse_y]}
if not args.execute:
    print(json.dumps({'dry_run':True,**plan}));raise SystemExit(0)
user=c.WinDLL('user32',use_last_error=True)
user.GetForegroundWindow.restype=w.HWND
user.GetWindowThreadProcessId.argtypes=[w.HWND,c.POINTER(w.DWORD)]
user.SendInput.argtypes=[w.UINT,c.c_void_p,c.c_int]
user.SendInput.restype=w.UINT
class Mouse(c.Structure):
    _fields_=[('dx',w.LONG),('dy',w.LONG),('data',w.DWORD),('flags',w.DWORD),('time',w.DWORD),('extra',c.c_size_t)]
class Keyboard(c.Structure):
    _fields_=[('vk',w.WORD),('scan',w.WORD),('flags',w.DWORD),('time',w.DWORD),('extra',c.c_size_t)]
class Payload(c.Union):
    _fields_=[('mouse',Mouse),('keyboard',Keyboard)]
class Input(c.Structure):
    _fields_=[('kind',w.DWORD),('payload',Payload)]
assert c.sizeof(Input)==40
def focused():
    current=w.DWORD()
    user.GetWindowThreadProcessId(user.GetForegroundWindow(),c.byref(current))
    return current.value==pid
def send(item):
    if user.SendInput(1,c.byref(item),c.sizeof(item))!=1:raise c.WinError(c.get_last_error())
def key(vk,up=False):send(Input(1,Payload(keyboard=Keyboard(vk,0,2 if up else 0,0,0))))
keys={'W':87,'A':65,'S':83,'D':68,'UP':38,'DOWN':40,'LEFT':37,'RIGHT':39}
held=[];reason='completed';start=time.monotonic();last=start;rx=ry=0.
try:
    assert focused(),'QA game must already have foreground focus.'
    if args.shift:key(16);held.append(16)
    if args.key:key(keys[args.key]);held.append(keys[args.key])
    while time.monotonic()-start<args.seconds:
        if not focused():reason='focus_lost';break
        now=time.monotonic();dt=now-last;last=now
        rx+=args.mouse_x*dt;ry+=args.mouse_y*dt
        dx,dy=int(rx),int(ry);rx-=dx;ry-=dy
        if dx or dy:send(Input(0,Payload(mouse=Mouse(dx,dy,0,1,0,0))))
        time.sleep(.016)
finally:
    for vk in reversed(held):key(vk,True)
print(json.dumps({**plan,'elapsed':time.monotonic()-start,'result':reason,'released':True}))
