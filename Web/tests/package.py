import hashlib
import subprocess
import tempfile
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, ZIP_STORED

web = Path(__file__).resolve().parents[1]
package = web / 'ZHEST_Web_Update.zip'
print('PASS package SHA256', hashlib.sha256(package.read_bytes()).hexdigest(), flush=True)
with ZipFile(package) as z:
    assert z.testzip() is None
    installer = z.read('ZHEST_Update.html').decode()
    player = z.read('ZHEST_Play.html').decode()
    assert (web / 'zhest/engine.js').read_text() in player
    assert 'engine.js?v=' not in player and 'app.js?v=' not in player
    assert 'src="https://unnecessary-instruments.patch34.workers.dev/zhest/scores.js"' in player
    assert 'src="https:' not in installer
    for script in player.split('<script')[1:]:
        code = script.split('>', 1)[1].split('</script>')[0]
        subprocess.run(['node','--check'],input=code,text=True,check=True)
    script = installer.split('<script>')[1].split('const pick=document.querySelector')[0]

with ZipFile(web / 'tests/legacy.zip') as z:
    old = {name:z.read(name) for name in z.namelist()}
for name in ['engine.js','app.js']:
    print(name, hashlib.sha256(old['zhest/'+name]).hexdigest(), flush=True)

with tempfile.TemporaryDirectory() as tmp:
    wd = Path(tmp)
    (wd / 'test.cjs').write_text(script + """
const fs=require('fs'),assert=require('node:assert/strict');
(async()=>{
 const patch=bytes=>updateZip(bytes,engine,app);
 const src=new Uint8Array(fs.readFileSync('input.zip'));
 const result=await patch(src);
 assert.equal(result.paths.length,4);
 const output=new Uint8Array(await result.zip.arrayBuffer());
 assert.equal(await patch(output), null);
 await assert.rejects(patch(new Uint8Array(fs.readFileSync('modified.zip'))), /отличается/);
 fs.writeFileSync('result.zip',output);
})().catch(e=>{console.error(e);process.exitCode=1});
""")
    for prefix,method in [('', ZIP_DEFLATED),('shelf/', ZIP_STORED)]:
        for filename in ('input.zip','modified.zip'):
            with ZipFile(wd / filename,'w',compression=method) as z:
                z.comment=b'unrelated ZIP comment'
                z.writestr(prefix+'index.html',b'<a download href="zhest/ZHEST_1.2.4.zip">ZHEST</a>')
                z.writestr(prefix+'other/тест.bin',bytes(range(256))*4000)
                for name,data in old.items():
                    if filename=='modified.zip' and name.endswith('/app.js'):
                        data+=b'// owner customization\n'
                    z.writestr(prefix+name,data)
        subprocess.run(['node','test.cjs'],cwd=wd,check=True)
        with ZipFile(wd / 'result.zip') as z, ZipFile(wd / 'input.zip') as src:
            assert z.testzip() is None
            assert z.namelist()==src.namelist() and z.comment==src.comment
            for name in old:
                assert z.read(prefix+name)==(web / name).read_bytes(), name
            assert z.read(prefix+'other/тест.bin')==src.read(prefix+'other/тест.bin')
            assert b'ZHEST_1.2.5.zip' in z.read(prefix+'index.html')
print('PASS ZIP, deflated and stored, scope, custom file guard, idempotence and player syntax')
