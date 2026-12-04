#!/usr/bin/env python3
"""Prepare a small overlay for the supplied CodeIgniter panel; never copy live secrets."""
import argparse
from pathlib import Path, PurePosixPath
import stat
import zipfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--source-panel', type=Path, required=True)
parser.add_argument('--out', type=Path, required=True)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
output = args.out.resolve()
if output == root or root in output.parents or output == args.source_panel.resolve():
    parser.error('Keep the deployment ZIP outside the checkout and source archive')
with zipfile.ZipFile(args.source_panel) as archive:
    if len(archive.infolist()) > 5000 or sum(x.file_size for x in archive.infolist()) > 128 * 1024 * 1024:
        parser.error('Source archive exceeds bounds')
    for entry in archive.infolist():
        path = PurePosixPath(entry.filename)
        if path.is_absolute() or '..' in path.parts or '\\' in entry.filename or stat.S_ISLNK(entry.external_attr >> 16):
            parser.error('Unsafe archive entry')
    routes = archive.read('app/Config/Routes.php').decode()
    filters = archive.read('app/Config/Filters.php').decode()
    connect = archive.read('app/Controllers/Connect.php').decode()
    if not all(text in connect for text in ['public function index_post()', 'getKeysGame', 'checkDevicesAdd', "'EXP'"]):
        parser.error('Unsupported Connect controller; inspect authentication before adapting it')
    route = "$routes->post('launcher/connect', 'LauncherConnect::index_post');"
    if route not in routes:
        anchor = "$routes->match(['GET', 'POST'], 'connect', 'Connect::index');"
        if routes.count(anchor) != 1:
            parser.error('Expected existing /connect route')
        routes = routes.replace(anchor, anchor + '\n' + route)
    if "'connect', 'launcher/connect'" not in filters:
        filters = filters.replace("'connect'", "'connect', 'launcher/connect'")
    if filters.count("'launcher/connect'") != 2:
        parser.error('Expected auth and CSRF exceptions for the native-only route')
files = {'app/Config/Routes.php': routes.encode(), 'app/Config/Filters.php': filters.encode()}
for path in (root / 'server/buyer-panel/app').rglob('*.php'):
    files[path.relative_to(root / 'server/buyer-panel').as_posix()] = path.read_bytes()
files['NPC_LAUNCHER_SETUP.md'] = (root / 'docs/SHAII_BUYER_LAUNCHER.md').read_bytes()
output.parent.mkdir(parents=True, exist_ok=True)
with output.open('wb') as handle:
    output.chmod(0o600)
    with zipfile.ZipFile(handle, 'w', zipfile.ZIP_DEFLATED) as archive:
        for name, data in sorted(files.items()):
            info = zipfile.ZipInfo(name)
            info.external_attr = 0o100644 << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            archive.writestr(info, data)
print('Prepared panel overlay:', output)
print('Includes only routes, filters, the signed-login adapter and setup instructions.')
