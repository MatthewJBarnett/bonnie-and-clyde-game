import {spawnSync} from 'child_process';const r=spawnSync('node',['tools/run.mjs','--name=smoke','--script=tools/smoke-script.mjs'],{stdio:'inherit'});process.exit(r.status);
