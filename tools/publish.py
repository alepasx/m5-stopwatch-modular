#!/usr/bin/env python3
"""Push the current branch using a local ignored GitHub token without persisting it in Git config."""
from pathlib import Path
import os,subprocess
root=Path(__file__).resolve().parents[1]
values={}
if (root/'.env').is_file():
    for line in (root/'.env').read_text().splitlines():
        if line.lstrip().startswith('#'):continue
        key,separator,value=line.partition('=')
        if separator:values[key.strip()]=value.strip().strip('"').strip("'")
token=os.environ.get('GH_TOKEN') or os.environ.get('GITHUB_TOKEN') or values.get('GITHUB_TOKEN')
if not token:raise SystemExit('Configure GITHUB_TOKEN in ignored .env or authenticate GitHub before pushing.')
env=os.environ.copy();env['GH_TOKEN']=token;env['GH_PROMPT_DISABLED']='1'
branch=subprocess.check_output(['git','symbolic-ref','--short','HEAD'],cwd=root,text=True).strip()
subprocess.run(['git','-c','credential.helper=','-c','credential.https://github.com.helper=!gh auth git-credential','push','-u','origin',branch],cwd=root,env=env,check=True)
