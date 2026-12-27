"""Downloads ITU's world atlas of ground conductivities (medium frequencies).

   python tools/download_ground_conductivity.py

The data belong to ITU and are not part of this repository. They come from the
ITU Digitized World Map (IDWM), layer "Ground Conductivity Zones (World ATLAS
MF: Rec. ITU-R P.832-4)", under the licence CC BY-NC-ND 3.0 IGO: name ITU as
the source, no commercial use, and do not share changed versions.
"""

import argparse
import json
import os
import sys
import urllib.error
import urllib.parse
import urllib.request

_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_PATH = os.path.join(_ROOT, 'ITURHFProp', 'Data', 'GroundConductivity',
                     'gc_mf.json')
_PAGE = ('https://br-geoportal.itu.int/ITU-R/BR-GeoCatalogue/BR-GeoApi/'
         'collections/idwm/items/gcmf')
_SERVICE = 'https://br-geoportal.itu.int/ITU-R/BR-Geo/wfs'
_QUERY = {
    'service': 'WFS',
    'version': '2.0.0',
    'request': 'GetFeature',
    'typeNames': 'vector:gc_mf',
    'outputFormat': 'application/json',
}


def _check(data: bytes) -> int:
    """Returns the number of areas, or raises ValueError."""
    features = json.loads(data)['features']
    if not features or any('gnd_cond' not in feature['properties']
                           for feature in features):
        raise ValueError('no conductivities in the answer')
    return len(features)


def main() -> None:
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--force',
                        action='store_true',
                        help='download again if the file exists')
    args = parser.parse_args()
    if os.path.exists(_PATH) and not args.force:
        print(f'Already downloaded: {_PATH}')
        return
    print('Downloading about 8 MB from ITU...')
    url = f'{_SERVICE}?{urllib.parse.urlencode(_QUERY)}'
    try:
        with urllib.request.urlopen(url, timeout=120) as response:
            data = response.read()
        count = _check(data)
    except (urllib.error.URLError, TimeoutError, KeyError, ValueError) as e:
        sys.exit(f'The download failed: {e}\n'
                 f'Use "Download GeoJSON" on {_PAGE}\n'
                 f'and save the file as {_PATH}')
    os.makedirs(os.path.dirname(_PATH), exist_ok=True)
    with open(_PATH + '.tmp', 'wb') as f:
        f.write(data)
    os.replace(_PATH + '.tmp', _PATH)
    print(f'Saved {count} areas: {_PATH}')
    print('Source: ITU, IDWM, Rec. ITU-R P.832-4. Licence: CC BY-NC-ND 3.0 IGO.')


if __name__ == '__main__':
    main()
