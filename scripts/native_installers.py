"""Build installers from the same staged payload used by the native archives."""
import argparse
from dataclasses import dataclass
import os
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys
import tempfile
import zipfile
from xml.etree import ElementTree

from release_package import git, verify, version

INSTALLER_NAMES = {
    'windows': 'CheapSynth01-windows-setup.exe',
    'macos': 'CheapSynth01-macos.dmg',
}

MAC_PRODUCTS = (
    ('app', 'Standalone application', '/Applications'),
    ('vst3', 'VST3 plug-in', '/Library/Audio/Plug-Ins/VST3'),
    ('clap', 'CLAP plug-in', '/Library/Audio/Plug-Ins/CLAP'),
    ('component', 'Audio Unit (AUv2) plug-in', '/Library/Audio/Plug-Ins/Components'),
)


@dataclass(frozen=True)
class MacSigning:
    keychain: Path
    application: str
    installer: str


def build_installer(root, archive, output, platform, signing=None):
    if (platform, sys.platform) not in (('windows', 'win32'), ('macos', 'darwin')):
        raise ValueError('Build each installer on its native platform')
    release = version(root)
    verify(archive, git(root, 'rev-parse', 'HEAD'), release,
           'Windows' if platform == 'windows' else 'macOS')
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output) as directory:
        work = Path(directory)
        payload = work / 'payload'
        destination = work / INSTALLER_NAMES[platform]
        if platform == 'windows':
            with zipfile.ZipFile(archive) as package:
                package.extractall(payload)
            shutil.copy2(root / 'INSTALL.md', payload)
            iscc = shutil.which('ISCC.exe') or Path(os.environ['ProgramFiles(x86)']) / 'Inno Setup 6/ISCC.exe'
            subprocess.run([iscc, f'/DProductVersion={release}', f'/DFileVersion={release}.0',
                            f'/DPayloadDir={payload}', f'/DPackageDir={work}',
                            root / 'CheapSynth01/installer/CheapSynth01.iss'], check=True)
        else:
            subprocess.run(['ditto', '-x', '-k', archive, payload], check=True)
            shutil.copy2(root / 'INSTALL.md', payload)
            build_macos_installer(payload, destination, release, signing=signing)
        if not destination.is_file() or not destination.stat().st_size:
            raise ValueError(f'Missing installer: {destination}')
        return destination.replace(output / destination.name)


def build_macos_installer(payload, destination, version, *, signing=None):
    work = destination.parent / 'macos-installer'
    packages = work / 'components'
    image = work / 'image'
    packages.mkdir(parents=True)
    image.mkdir()

    distribution = ElementTree.Element('installer-gui-script', {'minSpecVersion': '2'})
    ElementTree.SubElement(distribution, 'title').text = f'CheapSynth01 {version}'
    ElementTree.SubElement(distribution, 'options', {
        'customize': 'allow', 'require-scripts': 'false', 'hostArchitectures': 'arm64'})
    ElementTree.SubElement(distribution, 'domains', {
        'enable_anywhere': 'false', 'enable_currentUserHome': 'false', 'enable_localSystem': 'true'})
    outline = ElementTree.SubElement(distribution, 'choices-outline')

    for suffix, title, location in MAC_PRODUCTS:
        name = f'CheapSynth01.{suffix}'
        identifier = f'io.github.yasuyuki-baba.cheapsynth01.installer.{suffix}'
        component = work / suffix
        component.mkdir()
        shutil.copytree(payload / 'out' / name, component / name, symlinks=True)
        executable = component / name / 'Contents/MacOS/CheapSynth01'
        archs = subprocess.check_output(['lipo', '-archs', executable], text=True).split()
        if archs != ['arm64']:
            raise ValueError(f'Expected arm64 only for {name}, got {archs}')
        if signing:
            subprocess.run(['codesign', '--verify', '--deep', '--strict', '--verbose=2',
                            component / name], check=True)
        plist = work / f'{suffix}.plist'
        subprocess.run(['pkgbuild', '--analyze', '--root', component, plist], check=True)
        with plist.open('rb') as stream:
            bundles = plistlib.load(stream)
        for bundle in bundles:
            bundle['BundleIsRelocatable'] = False
            bundle['BundleOverwriteAction'] = 'upgrade'
        with plist.open('wb') as stream:
            plistlib.dump(bundles, stream)

        package = packages / f'{suffix}.pkg'
        subprocess.run(['pkgbuild', '--root', component, '--component-plist', plist,
                        '--identifier', identifier, '--version', version,
                        '--install-location', location, package], check=True)
        ElementTree.SubElement(outline, 'line', {'choice': suffix})
        choice = ElementTree.SubElement(distribution, 'choice', {
            'id': suffix, 'title': title,
            'start_selected': 'false' if suffix == 'app' else 'true'})
        ElementTree.SubElement(choice, 'pkg-ref', {'id': identifier})
        ElementTree.SubElement(distribution, 'pkg-ref', {
            'id': identifier, 'version': version}).text = package.name

    xml = work / 'distribution.xml'
    ElementTree.ElementTree(distribution).write(xml, encoding='utf-8', xml_declaration=True)
    installer = image / 'CheapSynth01.pkg'
    productbuild = ['productbuild', '--distribution', xml, '--package-path', packages]
    if signing:
        productbuild += ['--sign', signing.installer, '--keychain', signing.keychain,
                         '--timestamp']
    subprocess.run([*productbuild, installer], check=True)
    # Inspect the actual flat package, including its embedded component payloads.
    expanded = work / 'expanded'
    subprocess.run(['pkgutil', '--expand-full', installer, expanded], check=True)
    for suffix, _, location in MAC_PRODUCTS:
        component = expanded / f'{suffix}.pkg'
        metadata = ElementTree.parse(component / 'PackageInfo').getroot()
        if metadata.get('install-location') != location:
            raise ValueError(f'Unexpected install location for {suffix}')
        binary = Path(f'CheapSynth01.{suffix}/Contents/MacOS/CheapSynth01')
        if (component / 'Payload' / binary).read_bytes() != (payload / 'out' / binary).read_bytes():
            raise ValueError(f'Installer binary mismatch for {suffix}')
    if signing:
        subprocess.run(['pkgutil', '--check-signature', installer], check=True)
    for name in ('LICENSE', 'THIRD_PARTY_NOTICES.md', 'INSTALL.md', 'BUILD-INFO.json'):
        shutil.copy2(payload / name, image / name)
    shutil.copytree(payload / 'notices', image / 'notices')
    subprocess.run(['hdiutil', 'create', '-srcfolder', image, '-format', 'UDZO',
                    '-volname', 'CheapSynth01', destination], check=True)
    if signing:
        subprocess.run(['codesign', '--timestamp', '--keychain', signing.keychain,
                        '--sign', signing.application, destination], check=True)
        subprocess.run(['codesign', '--verify', '--verbose=2', destination], check=True)
    subprocess.run(['hdiutil', 'verify', destination], check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--platform', choices=INSTALLER_NAMES, required=True)
    parser.add_argument('--output', type=Path, default=Path('release-packages'))
    parser.add_argument('--keychain', type=Path)
    parser.add_argument('--application')
    parser.add_argument('--installer')
    args = parser.parse_args()
    identities = (args.keychain, args.application, args.installer)
    signing = None
    if any(identities):
        if args.platform != 'macos' or not all(identities):
            parser.error('macOS signing requires a keychain and both Developer ID identities')
        signing = MacSigning(*identities)
    output = args.output.resolve()
    platform = 'Windows' if args.platform == 'windows' else 'macOS'
    print(build_installer(Path(__file__).resolve().parents[1], output / f'cheapsynth01-{platform}.zip',
                          output, args.platform, signing))
