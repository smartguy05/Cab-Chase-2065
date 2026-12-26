"""Run with the project's run_build.py -- build.py OUTPUT REPOSITORY JOB"""
from pathlib import Path
import sys,csv
root=Path(__file__).resolve().parent
repo=Path(sys.argv[-2])
job=sys.argv[-1]
models=root.parent
rows=list(csv.DictReader(open(repo/'content/cabs.csv')))
def read(name):
    return (root/(name+'.py')).read_text()
for item in job.split(','):
    exec(compile(read('base'),'base.py','exec'))
    exec(compile(read(item.split('/')[0]),item,'exec'))
