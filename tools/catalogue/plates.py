"""Physical texture slots in the client, in sampler order.

One record per layer, including multi-up sheets. Producer paths and layer IDs
are more useful than making a new, incompatible set of art identifiers.
"""
import base64
import gzip
import subprocess
from models import ROOT

HC = 'tools/districts/highcross-art.cpp'
BP = 'tools/districts/blackpine-art.cpp'


def webp(rgb, side, width):
    # Package a low-res proof from the actual RGB payload. Keep material
    # channels intact. The browser can switch from relief to the three masks.
    source = f'P6\n{side} {side}\n255\n'.encode('ascii') + rgb
    blob = subprocess.run(['cwebp', '-quiet', '-q', '85', '-resize', str(width), str(width),
                           '-o', '-', '--', '-'], input=source, check=True, stdout=subprocess.PIPE).stdout
    return base64.b64encode(blob).decode('ascii')


def pages(book, prefix):
    lines = [s.split('\t')[:2] for s in book.splitlines()]
    out = []
    for i in range(0, len(lines), 4):
        slots = lines[i:i+4]
        first, last = slots[0][0], slots[-1][0]
        label = first if first == last else first+' – '+last
        out.append((f'{prefix} {label}', [f'{code}  {title}' for code, title in slots]))
    return out


def municipal(book):
    rows = []
    def add(family, names, ratio=1, mask=False):
        for name in names:
            title, slots = name if isinstance(name, tuple) else (name, [])
            rows.append((family, title, ratio, mask, slots))

    turns = ['Station', 'Market Hall', 'Outpatients', 'Ash yard', 'Service subway', 'Way out',
             'West tickets', 'Parcels', 'Central Line', 'South buses', 'Ambulance', 'North Steps', 'Tram depot']
    stops = ['North Steps', 'Infirmary', 'Civic Offices', 'West buses', 'Station Avenue']
    add('Districts', ['North Steps', 'Infirmary', 'Civic Offices', 'Station', 'Market', 'Heat Works'], 384/520)
    add('Wayfinding', turns[:12], 672/192)
    for label, ratio in zip(['Departures', 'Highcross control', 'Fare machine', 'South buses', 'RX 01',
                             'Feed and return'], [624/396, 672/360, 480/344, 624/396, 480/344, 672/360]):
        add('Screens', [label], ratio)
    add('Campaigns', ['Night line', 'Warm homes', 'Time to give', 'South shop',
                      'Record fair', 'Rent book', 'End of shift', 'City plan'], 384/536)
    add('Service plates', ['Telephone', 'Tickets', 'District heat', 'Fire main', 'Clinic', 'Staff only',
                           'Lift 02', 'Stores', 'Caution', 'Inspection', 'Video', 'Laundry',
                           'Post', 'Signal', 'First aid', 'Stand 06'], 480/233)
    add('Finishes', ['Shuttered concrete', 'Glazed subway brick', 'Aluminium cladding', 'Split pavers',
                     'Tactile domes', 'Terrazzo', 'Smoked safety glass', 'Acoustic baffles'], mask=True)
    tenants = pages(book, 'H')
    tenants[-1][1].append('Shelf and post cage stock')
    add('Address plates', tenants)
    add('Finishes', ['Lozenge wallpaper', 'Timber strips', 'Painted plaster', 'Woven cloth'], mask=True)
    add('Shop signs', ['Fruit', 'Fish', 'Milk', 'Coffee', 'Video', 'Wash', 'Books', 'Radio',
                       'Chemist', 'Flowers', 'Print', 'Games', 'Live steam', 'Deliveries', 'Fire point', 'Post'], 480/432)
    add('Exit signs', [place+' · '+side for side in ('Left', 'Right') for place in
                       ('Boiler Steps', 'Ambulance Ramp', 'South Turnstile', 'Ash Siding')], 4)
    add('Transit', ['Night bus · '+s for s in stops], 480/233)
    add('Transit', ['Route map · '+s for s in stops], 624/396)
    add('Wayfinding', [turns[i]+' · Turn' for i in (1, 2, 2, 7, 10, 11, 12)], 672/192)
    for label, ratio in zip(['Station clock', 'Reservoir · Day', 'Reservoir · Night', 'Interval · Sleeve',
                             'Interval · Record', 'Orbital · Screen', 'Orbital · Poster', 'Proof sheet',
                             'Sight test', 'Pressure dial', 'Wholesale prices', 'All day menu', 'Station section',
                             'Hotel keys', 'Stay the night', 'Duty roster'],
                            [1, 2, 2, 1, 1, 512/340, 320/608, 480/384, 320/448, 392/256, 464/324, 464/324,
                             608/384, 600/240, 384/544, 536/352], strict=True):
        add('Local print', [label], ratio)
    add('Stencils', ['16 glyphs and fracture mask'], mask=True)
    if len(rows) != 145:
        raise ValueError('Check the Highcross print directory')
    return rows


def works(book):
    rows = []
    def add(family, names, ratio=1, mask=False):
        for name in names:
            title, slots = name if isinstance(name, tuple) else (name, [])
            rows.append((family, title, ratio, mask, slots))

    add('Factory signs', ['Green chain', 'Case works', 'Melt shop', 'Caster', 'Wheel forge',
                          'Motor works', 'Weld bays', 'Recovery', 'Transfer 04', 'Bonded stores',
                          'Refit line', 'Optical glass', 'Test gallery', 'Pithead baths', 'Drill shed'], 960/214)
    add('Emblems', ['Works mark'])
    add('Finishes', ['Peat and gravel', 'Split bark', 'Trapezoidal sheet', 'Refractory brick',
                     'Formwork concrete', 'Oxidised steel', 'Bolted access plate', 'Wired glass block',
                     'Tread plate', 'Sawn boards', 'Slag ballast', 'Oiled shutter'], mask=True)
    add('Address plates', pages(book, 'P'))
    add('Screens', ['Charge 061', 'Hold 04', 'Route 72', 'Winder 2', 'Optical zero', 'Thrust 06',
                    'Yard 04', 'Relay RX 1'], 512/384)
    add('Wayfinding', ['Timber yard / Scrap lift', 'Furnace / Forge', 'Recovery / Kerr’s',
                        'Rail transfer / Bonded stores', 'North gate / Refit line', 'Test gallery / Sight assembly',
                        'Last bus / Pithead baths', 'Barracks / East sluice'], 768/336)
    add('Campaigns', ['Face down', 'Stand clear', 'Move as one', 'Keep clean',
                      'Report in', 'Stay on line', 'No entry', 'Change here'], 448/688)
    add('Dispatch plates', ['Log intake', 'Hot metal', 'Fleet service', 'Freight', 'Vehicle group',
                            'Clean area', 'Shift bus', 'Security', 'Kerr’s', 'Optics', 'Glass · Fragile',
                            'Rail · Bonded', 'Stop · Army control', 'N4 · Last bus', '061 · Last heat'], 2)
    add('Foliage', ['Spruce branch'], mask=True)
    add('Finishes', ['Gneiss and lichen'], mask=True)
    add('Screens', ['Rail dispatch board'], 2)
    if len(rows) != 91:
        raise ValueError('Check the Blackpine print directory')
    return rows


def catalogue(maps):
    labels, previews = [], {}
    def run(asset, bank, sampler, first, side, rows, producer):
        source = 'docs/play/data/'+asset+'.bin.gz'
        data = gzip.decompress((ROOT/source).read_bytes())
        stride = side*side*3
        if len(data) != stride*len(rows):
            raise ValueError('Layer mismatch in '+source)
        for i, (group, name, ratio, mask, slots) in enumerate(rows):
            key = f'{sampler}:{i+first}'
            if key in previews:
                raise ValueError('Duplicate layer '+key)
            links = [producer, source, 'assets/scene.frag']
            if asset == 'highcross-art' and i >= 128:
                links.insert(0, 'tools/districts/highcross-posters.hpp')
            if asset == 'prints':
                links.insert(0, 'art/prints/'+['district', 'household', 'flyers', 'afterhours'][i//6]+'.png')
            labels.append(dict(type='material', key=key, group=group, title=name, bank=bank,
                               paths=links, layer=i+first, local=i, sampler=sampler, side=side, mask=mask,
                               ratio=round(ratio, 4), slots=slots))
            previews[key] = webp(data[i*stride:(i+1)*stride], side, 256 if slots else 192)

    directory = {m['id']:m['directory'] for m in maps}
    run('walls', 'Shared', 'wallInk', 0, 384,
        [('Finishes', s, 1, True, []) for s in ('Glazed tile', 'Cast concrete', 'Pressed steel shutter', 'Timber boards',
                                               'Brick bond', 'Wired glass', 'Machinery enamel', 'Broken asphalt')],
        'tools/wall-ink.cjs')
    runs = [
        ('Coastal posters', ['Switchyard', 'Ferry North', 'Ward Line', 'Breakwater']),
        ('Gallery prints', ['Black Pine', 'Twin Tides', 'Cat', 'North Face']),
        ('Cinema posters', ['Red Shift', 'Last Run', 'Orbit 5', 'Dead Heat']),
        ('Food and drink', ['Volt', 'Brew', 'Hot Bun', 'Ion']),
        ('Workshop warnings', ['Danger', 'Keep out', 'Caution', 'Isolate']),
        ('Transit diagrams', ['Ferry line', 'Bus routes', 'Evacuate', 'Night mail']),
        ('Shift boards', ['Duty rota', 'Departures', 'Bay check', 'Work list']),
        ('Medical plates', ['Left film', 'Right film', 'Red medical cross', 'Green medical cross']),
        ('Photographs', ['87.11', '88.05', '86.03', '90.10']),
        ('Electronics posters', ['Logic 86', 'Synth FM', 'Micro 8', 'Hi Fi']),
        ('Fish trade', ['Wharf', 'North Sea', 'Ice House', 'Dock 7']),
        ('Counter notices', ['Menu', 'Wash', 'Prices', 'Rentals'])]
    run('interiors', 'Shared', 'wallInk', 8, 384, [('Interior sheets', s, 1, False, r) for s, r in runs],
        'tools/interior-prints.cjs')
    run('highcross-art', 'Highcross', 'wallInk', 20, 384, municipal(directory['highcross']), HC)
    run('blackpine-art', 'Blackpine Works', 'wallInk', 165, 384, works(directory['blackpine']), BP)
    run('floors', 'Ultra', 'floorFinish', 0, 768,
        [('Floor detail', s, 1, False, []) for s in ('Shop floor · M85', 'Floor · M86')], 'assets/scene.frag')
    paper = [
        'Sleep High', 'Volt · Electric eel', '02.18 · Mountain railway', 'Fish market portrait',
        'Till in the rain', 'Flooded street',
        'Terrace portrait', 'Lighthouse and dog', 'Wedding portrait', 'Torn wallpaper',
        'Volt · Petrol prices', 'Hang Up',
        'Howl', 'Reed Ferry', 'Blackout', 'Missing', 'All Night', 'Anchor seal',
        'Kestrel', 'Awake', 'Replay', 'Crew portrait', 'Sunflower portrait', 'Willow and boat',
    ]
    run('prints', 'Shared', 'prints', 0, 256,
        [('Paper prints', s, 1, False, []) for s in paper], 'tools/prints.cpp')
    return labels, previews
