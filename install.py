import os
import plistlib
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
import re
GUID = '7C436110-AB2A-4BBB-A880-FE41995C9F82'
NAME = 'XYIntelBattery'
BUNDLE = NAME + '.kext'
LABEL = 'local.xingyao.battery'


def require(ok, reason):
    if not ok:
        raise SystemExit(reason)


def update(raw):
    p = plistlib.loads(raw)
    require(p['PlatformInfo']['Generic']['SystemProductName'] == 'MacBookPro16,2', '机型不匹配')
    require(p['Misc']['Security']['Vault'] == 'Optional', 'Vault 已启用')
    entries = p['Kernel']['Add']
    enabled = [e['BundlePath'] for e in entries if e['Enabled']]
    require({'VirtualSMC.kext', 'SMCBatteryManager.kext', 'XY74Panel.kext'} <= set(enabled), '驱动依赖不匹配')
    require(not any(e['BundlePath'] in (BUNDLE, 'XYBatteryProbe.kext') for e in entries), '已有电池实验驱动')
    i = next(i for i,e in enumerate(entries) if e['Enabled'] and e['BundlePath'] == 'VirtualSMC.kext')
    entries.insert(i+1, dict(Arch='x86_64', BundlePath=BUNDLE, Comment='Intel battery management',
        Enabled=True, ExecutablePath='Contents/MacOS/'+NAME, MinKernel='25.0.0', MaxKernel='25.99.99',
        PlistPath='Contents/Info.plist'))
    nv = p['NVRAM']['Add'][GUID]
    for arg in ['-xychargeprobe', '-xychargewrite']:
        if arg not in nv['boot-args'].split():
            nv['boot-args'] += ' ' + arg
    return plistlib.dumps(p, sort_keys=False)


def deploy(oc, root, rollback):
    config = oc/'config.plist'
    backup = oc/'config.before-xybattery.plist'
    target = oc/'Kexts'/BUNDLE
    binary = root/'Library/PrivilegedHelperTools'/LABEL
    job = root/'Library/LaunchDaemons'/(LABEL+'.plist')
    temp = oc/'config.xybattery.new.plist'
    require(not temp.exists(), '已有临时配置，请检查上次安装')
    old = config.read_bytes()
    if rollback:
        new = backup.read_bytes()
        require(plistlib.loads(old) == plistlib.loads(update(new)), 'EFI 已有其他改动，停止覆盖')
    else:
        require(not any(f.exists() for f in (backup, target, binary, job)), '已有安装或备份，停止覆盖')
        new = update(old)
        subprocess.run(['codesign','--verify','--strict', HERE/BUNDLE], check=True)
        subprocess.run(['codesign','--verify','--strict', HERE/'xybattery'], check=True)
    try:
        temp.write_bytes(new)
        subprocess.run([HERE/'ocvalidate',temp], check=True)
        if not rollback:
            backup.write_bytes(old)
            require(backup.read_bytes() == old, '备份校验失败')
            shutil.copytree(HERE/BUNDLE, target, copy_function=shutil.copyfile)
            subprocess.run(['diff','-qr',HERE/BUNDLE,target], check=True)
            binary.parent.mkdir(exist_ok=True, parents=True, mode=0o755)
            shutil.copyfile(HERE/'xybattery',binary)
            binary.chmod(0o755)
            job.write_bytes(plistlib.dumps(dict(Label=LABEL, ProgramArguments=[str(binary)],
                RunAtLoad=True, KeepAlive=True, ThrottleInterval=30, ProcessType='Background')))
            job.chmod(0o644)
        require(config.read_bytes()==old, '配置同时被其他程序修改')
        os.sync()
        os.replace(temp,config)
        os.sync()
    except BaseException:
        if not rollback and config.read_bytes()==old:
            job.unlink(missing_ok=True)
            binary.unlink(missing_ok=True)
            if target.exists(): shutil.rmtree(target)
            backup.unlink(missing_ok=True)
        raise
    finally:
        temp.unlink(missing_ok=True)
    if rollback:
        if root == Path('/'):
            subprocess.run(['launchctl','bootout','system/'+LABEL], check=False)
        job.unlink(missing_ok=True)
        binary.unlink(missing_ok=True)
        shutil.rmtree(target)
        backup.unlink()
    print('回退完成' if rollback else '安装完成，原配置已保存为 config.before-xybattery.plist', '请保存工作后重启。')


def disk(device):
    return plistlib.loads(subprocess.check_output(['/usr/sbin/diskutil','info','-plist',device]))


if __name__ == '__main__':
    require(sys.argv[1:] in (['install'],['rollback']), '参数应为 install 或 rollback')
    require(os.geteuid()==0, '请以管理员身份运行')
    subprocess.run(['/usr/sbin/diskutil','list'], check=True)
    device = input('请输入 OPENCORE EFI 分区标识（diskNsM，留空取消）: ').strip()
    require(re.fullmatch(r'disk[0-9]+s[0-9]+',device), '未选择有效分区')
    info = disk(device)
    expected = info.get('DiskUUID')
    require(expected and info.get('Content')=='EFI' and info.get('VolumeName')=='OPENCORE', '启动分区不匹配')
    mount = not info.get('MountPoint')
    if mount: subprocess.run(['diskutil','mount',info['DeviceIdentifier']],check=True)
    try:
        info = disk(device)
        require(info.get('DiskUUID')==expected and info.get('MountPoint'), '挂载失败')
        deploy(Path(info['MountPoint'])/'EFI/OC',Path('/'),sys.argv[1]=='rollback')
    finally:
        if mount: subprocess.run(['diskutil','unmount',info['DeviceIdentifier']],check=False)
