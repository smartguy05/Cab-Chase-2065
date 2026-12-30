"""City construction kit. Metres, Z up, frontage facing -Y."""
import sys
from pathlib import Path

import bpy

here=Path(__file__).resolve().parent
mid=here.parent/"middles"
sys.path[:0]=[str(mid/"landmarks"),str(mid/"alleys"),str(mid)]
from frontage import sc,export
from big_scale import brass,paint,edge
from build import hoop,profile
from cross import lettering,basalt
from make import plaque,motor,disc,hazard

def write(name):
    export(name,list(sc.objects),here)
    bpy.ops.wm.save_as_mainfile(filepath=str(here/(name+".blend")),compress=True)
