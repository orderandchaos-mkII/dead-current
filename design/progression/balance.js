/* Dead Current / design inputs only. One source for the book, explorer and
   seeded trials. Quantities are units. Durations are real minutes. */
'use strict'
const Plan = (() => {
  const material = (name, group, size, kg, stack, value, look, use) =>
    ({name, group, size, kg, stack, value, look, use})
  const items = {
    Plate: material('Fixing strip','Common','1×1',.32,4,14,
      'A strip of punched brass. One end still has a thumbprint in the solder.','Brackets, shells, electrical contacts.'),
    Cloth: material('Sailcloth','Common','2×1',.64,1,24,
      'A folded tarpaulin with a green eyelet and a square of the old ferry flag.','Pack panels, dressings and insulation.'),
    Filter: material('Filter paper','Common','1×1',.07,5,16,
      'A blue pharmacy envelope with five white discs showing at the torn end.','Sterile packs, field medicine and filters.'),
    Brine: material('Brine cake','Common','1×1',.29,4,19,
      'A white puck in a rusted tin. Copper green around the rim.','Cell electrolyte. Keep away from drinking salts.'),
    Vice: material('Bench vice','Tool','2×1',2.2,1,68,
      'An orange bench vice with an offset handle and a chipped jaw.','Mount permanently on the table or frame bed.'),
    Tile: material('Kiln tile','Industrial','1×2',.82,1,58,
      'Six-sided furnace tile, white glaze, a scorched black reverse.','Heat shields and armour backing.'),
    Blank: material('Optical blank','Industrial','1×1',.21,3,52,
      'A thick, smoky disc with one polished edge in a red paper sleeve.','Scope glass, collimators and sight alignment.'),
    Shuttle: material('Steel shuttle','Tool','1×1',.28,2,44,
      'A narrow steel boat with a spool of yellow thread showing through its belly.','Canvas feed and aramid seams.'),
    Rotor: material('Dry rotor','Rare','2×2',2.75,1,214,
      'A ceramic shaft with six red fins. Check the inspection stripe for salt.','High-output generator, frame bed and press drive.'),
    Die: material('Matched die','Rare','2×1',1.28,1,186,
      'Two steel jaws wired together. A single serial runs across the split.','Frame tooling and armour dies.'),
    Quartz: material('Delay crystal','Rare','1×1',.13,2,206,
      'A purple shard in a square tuning fork. It repeats the sound of being dropped.','Optic calibration, generator controls and precision mods.'),
    Lamp: material('Cold cathode','Rare','2×1',.38,1,178,
      'A capped violet U-tube with a blackened top and two warning rings.','Sterile hood, sealed filters and night optics.'),
    Braid: material('Ballistic braid','Rare','1×1',.41,2,177,
      'Yellow felt on a black spool, bound with a tram inspector’s lead seal.','Load straps, face seals and heavy plate backing.'),
    Slide: material('Hardened slide','Rare','3×1',2.8,1,184,
      'Twin steel tracks wired to an oily red rag. The ends carry matching wear lines.','Straight bed travel, tool carriages and a lift for the power assembly.'),
    Flask: material('Vacuum flask','Rare','1×2',.82,1,169,
      'A silvered glass bottle behind a wire cage. The green test bead hangs in mid-air.','Sterile lines, optical coating and insulated coolant loops.'),
    Loom: material('Wiring loom','Assembly','1×1',.49,3,38,
      'Red and green cloth wire tied in a figure of eight.','Power distribution on every line.'),
    Seal: material('Gasket set','Assembly','1×1',.28,3,30,
      'Three nested pink rings punched from rubberised cloth.','Pressure joints, waterproof pockets and fog capsules.'),
    Sterile: material('Sterile pack','Assembly','1×1',.24,3,33,
      'A wax packet with a stripe that turns black over steam.','Trauma care, charge preparation and clean assembly.'),
    Bush: material('Spindle bush','Assembly','1×1',.41,3,36,
      'A turned brass sleeve with an eccentric bore.','Bed alignment and high-speed generators.'),
    Driver: material('Pulse board','Assembly','1×1',.39,2,61,
      'A green daughterboard with an amber seven-segment eight.','Power control and timed charge delivery.'),
    Panel: material('Press panel','Assembly','2×1',1.14,1,67,
      'A dull glazed plate wrapped in strips of rubber.','Plate carrier, insulated bed and blunt trauma lining.'),
    Marrow: material('Marrow cell','Fuel','1×1',.57,3,0,
      'A square ceramic jar. Six brass contacts. Something pulls the liquid uphill.','Six workshop charge units. Sealed for the safehouse. Cannot feed a rifle.'),
  }
  const tissue = ['SplitJaw','GallBladder','HaloEye','SumpMucus']
  const substitutes = {Tissue:tissue}
  const disciplines = {
    endurance: ['Endurance','valid sprint metres',48000,270,'Stamina reserve',100,112,'',
      'Count horizontal displacement with sprint engaged. Over 20 kg, credit half distance. No forced movement.'],
    stride: ['Stride','travel metres',164000,760,'Uninjured pace',100,104,'%',
      'Count grounded walking and running. Exclude a return across the same four-metre strip within 20 seconds.'],
    hauling: ['Load bearing','weighted metres',42000,320,'Load penalty removed',0,16,'%',
      'Credit walking distance times the fraction from 14 to 26 kg, clamped to 0–1. Use the server’s recursive pack mass.'],
    vault: ['Jumping','obstacles cleared',660,5,'Take-off speed',3.90,4.056,' m/s',
      'Land on your feet after gaining 25 cm or crossing a gap of 1.2 m. Credit a new take-off and landing pair once per raid.'],
    search: ['Search','first reveals',6000,25,'Seconds per reveal',2.20,1.25,' s',
      'Count the first reveal of each item in a world container or eligible body. Preserve the existing second concurrent reveal at mastery.'],
    aim: ['Sight handling','aimed hits',1800,12,'ADS transition to 95%',158,134,' ms',
      'Credit a hit on a living hostile after 250 ms on sights. One credit per shot and per target per 1.5 s, up to three on that target per raid.']
  }
  const skills = Object.entries(disciplines).map(([id,[name,unit,mastery,limit,measure,start,end,suffix,rule]])=>
    ({id,name,unit,mastery,limit,measure,start,end,suffix,rule}))
  const threshold = (skill,rank) => Math.ceil(skill.mastery * (rank*8 + rank*rank) / 560)
  const rank = (skill,xp) => {
    let n=0
    while (n<20 && xp>=threshold(skill,n+1)) n++
    return n
  }
  const benefit = (skill,xp) => {
    const u=Math.min(1,Math.max(0,xp/skill.mastery))
    if (skill.id==='search') return (132-Math.round(57*u))/60
    // Continuous progress between levels. No jump at a rank threshold.
    const r=rank(skill,xp)
    const next=threshold(skill,r+1), prev=threshold(skill,r)
    return skill.start + (skill.end-skill.start) * (r+(u*skill.mastery-prev)/(next-prev))/20
  }
  const station = (name, short, tools) => ({name, short, tools})
  const stations = {
    U:station('Service table','Utility',['Hand crimper','Cable jig','Recovery cabinet']),
    G:station('Generator','Power',['Six-pole dynamo','Twin bus','Isolated supply']),
    S:station('Cutting table','Bags',['Treadle machine','Walking foot','Sail loft']),
    M:station('Medical bench','Health',['Steam kettle','Pressure pot','Sterile hood']),
    W:station('Weapons bench','Weapons',['Frame vice','Feed mill','Pulse lathe']),
    O:station('Mod bench','Mods',['Test lamp','Scope rail','Dark cabinet']),
    A:station('Armour press','Armour',['Plate form','Hot press','Sealed die'])
  }
  const power = [0,1,2,3] // simultaneous powered jobs
  const capacity = [0,12,24,48]
  const perCell = 6
  const steps = []
  // A full step includes everything left bolted to the bench. The free
  // fitting screen and the hand crimper remain usable during upgrades.
  function fit(id, needs, minutes, charge, cost, result) {
    const [station,tier] = [id[0],Number(id[1])]
    const prev = tier>1 ? [station+(tier-1)] : []
    steps.push({id,station,tier,pre:[...prev,...needs],minutes,charge,cost,result,
      name:stations[station].tools[tier-1]})
  }
  fit('U1',[],4,0,{Vice:1,Plate:3,Tape:1},'Crimp a Marrow cell by hand. Wind looms without power.')
  fit('S1',['U1'],8,0,{Shuttle:1,Cloth:3,Plate:2,Tape:2},'Sew small packs and punch gaskets by foot.')
  fit('M1',['U1'],10,0,{Filter:4,Brine:2,Plate:2,Tape:1},'Prepare sterile packs and patches without grid power.')
  fit('G1',['U1'],15,0,{Motor:1,Loom:2,Circuit:1,Plate:5},'Run one powered job. Bank 12 units. The first start is cold.')
  fit('W1',['G1'],20,1,{Vice:1,Plate:6,Loom:1,Tile:1},'Cut bushings, assemble a Kite, press standard charges.')
  fit('O1',['G1'],15,1,{Blank:2,Circuit:3,Loom:1,Plate:3},'Solder pulse boards and build basic sights.')
  fit('A1',['G1','S1'],20,1,{Tile:3,Seal:2,Plate:4,Cloth:2},'Laminate panels and fit light armour.')
  fit('U2',['W1','S1'],30,2,{Bush:2,Loom:2,Seal:1,Plate:5,Tape:3},'Rewind damaged equipment into usable parts.')
  fit('G2',['U2','O1'],55,0,{Rotor:1,Motor:2,Driver:2,Bush:2,Loom:2,Tile:2},'Run two powered jobs. Bank 24 units.')
  fit('S2',['U2'],35,2,{Shuttle:2,Bush:1,Seal:2,Cloth:4,Loom:1},'Stitch a Survey pack and reinforced webbing.')
  fit('M2',['U2','O1'],35,2,{Lamp:1,Filter:6,Seal:2,Driver:1,Brine:2},'Brew antiserum and pack trauma kits.')
  fit('W2',['G2'],50,3,{Die:1,Motor:1,Bush:2,Driver:1,Plate:6},'Machine Lumen frames and convert pistol charges.')
  fit('O2',['G2','M1'],45,2,{Quartz:1,Blank:4,Driver:2,Sterile:2,Coil:2},'Align powered optics and field modules.')
  fit('A2',['G2','W1'],50,3,{Die:1,Motor:1,Panel:2,Seal:2,Tile:2},'Press a liner or a sealed helmet.')
  fit('U3',['G2','A2','M2','O2'],70,3,{Slide:1,Flask:1,Lamp:2,Quartz:1,Panel:2,Bush:2,Sterile:2,Driver:2},'Test circuits and recover intact specialist fittings.')
  fit('S3',['G2','A2'],70,3,{Slide:1,Braid:3,Shuttle:3,Cloth:6,Panel:1,Seal:3,Driver:1},'Bind the load-bearing seams of a Hauler.')
  fit('M3',['U3','S2'],85,4,{Flask:2,Lamp:2,Braid:1,Sterile:4,Seal:3,Filter:7,Driver:2},'Seal stimulant batches and filter specimen by-products.')
  fit('G3',['U3','W2'],120,0,{Slide:1,Flask:2,Rotor:4,Quartz:2,Motor:2,Loom:5,Driver:3,Bush:3,Panel:2},'Run three powered jobs. Bank 48 units.')
  fit('A3',['G3','S3'],100,5,{Slide:2,Die:3,Braid:3,Rotor:1,Panel:3,Seal:3,Bush:2},'Bond heavy protection across the abdomen.')
  fit('O3',['G3','M3'],105,5,{Flask:2,Quartz:3,Lamp:2,Blank:6,Driver:3,Sterile:4,Loom:2},'Tune night optics and high-power output modules.')
  fit('W3',['G3','O2'],120,6,{Slide:2,Die:3,Rotor:2,Quartz:1,Bush:3,Driver:3,Panel:3},'Build the Vesper and convert long-arm charges.')

  // One issued locker, a clean side for drinking water and food, and
  // seven production lines. The locker includes the existing storage.
  const initial=['D1']
  stations.D=station('Dry room','Storage',['Issued locker','Storm shutters','Flood rack'])
  stations.N=station('Galley','Supplies',['Rain filter','Ferry stove','Cold store'])
  fit('N1',['U1'],5,0,{Filter:2,Brine:1,Cloth:1},'Collect rain and bottle water without a running generator.')
  fit('D2',['G1','S1'],35,1,{Plate:5,Loom:1,Tape:2,Cloth:2},'Seal and light the alcove. Add four stash rows, from 256 to 288 cells.')
  fit('N2',['G1','M1'],25,1,{Tile:2,Seal:1,Plate:3,Filter:2},'Heat the stove, seal field rations and make two packs of salts.')
  fit('D3',['G2','M2','O2'],75,3,{Motor:1,Slide:1,Driver:1,Bush:1,Plate:4},'Lift the rack above the waterline. Add eight more rows for 352 cells in all.')
  fit('N3',['D2','M2','G2'],65,2,{Motor:1,Seal:2,Flask:1,Sterile:2,Loom:2},'Store clean ingredients for a bulk ration run. Nothing expires at logout.')
  // Each fee belongs to one installation. A protected unit
  // must be personally extracted. Ordinary copies can fill the unmarked part.
  const rules={
    U1:[0], S1:[10], M1:[10], G1:[30], N1:[5],
    W1:[20], O1:[15], A1:[20],
    D2:[60,{Plate:2},'V2','search',2],
    N2:[20,{Tile:1}], G2:[85,{Motor:1}], S2:[35,{Shuttle:1}],
    U2:[30,{Tape:1}], M2:[45,{Filter:2},'M2'], W2:[70,{Motor:1},'V2'],
    O2:[55,{Blank:2},'I2'], A2:[55,{Tile:1}],
    U3:[80,{},'I3'], N3:[60,{Motor:1},'M3'],
    D3:[120,{Plate:2},'V3','search',4], S3:[90,{Shuttle:1,Cloth:2}],
    G3:[150,{Motor:1},'I3'], A3:[140,{},'V4'], O3:[125,{Blank:2},'I4'],
    M3:[110,{Filter:3},'M4'], W3:[145,{},'V4']
  }
  const gates={G1:'D1',M2:'N1',W2:'D2',G3:'D3'}
  for(const s of steps){
    if(gates[s.id])s.pre.push(gates[s.id])
    const [fee,raid={},loyalty='',skill='',min=0]=rules[s.id]
    Object.assign(s,{fee,raid,loyalty,skill,min})
  }
  // Stable display / installation priority, one possible topological order.
  const order='U1 S1 M1 G1 N1 W1 O1 A1 D2 N2 U2 G2 S2 M2 W2 O2 A2 U3 S3 N3 M3 D3 G3 A3 O3 W3'.split(' ')
  steps.sort((a,b)=>order.indexOf(a.id)-order.indexOf(b.id))
  items.Kelp=material('Pressed kelp','Provision','1×1',.51,3,26,
    'A block of dried river greens inside a faded ferry timetable.','Galley ingredient. Keep clear of the specimen press.')
  const tools={}
  function loan(key,name,size,kg,value,job,family,look,targets){
    const uses=targets.split(' ')
    tools[key]={job,family,uses}
    items[key]=material(name,'Reusable',size,kg,1,value,look,'Return to the tool rail on completion. One physical copy per concurrent job.')
  }
  loan('Snips','Cable snips','1×1',.24,52,'I1','signal','Yellow handles. The grip is stamped with an emergency frequency.',
    'U2:Cable U2:EchoLure U3:Circuit O1:Torch O2:Flux O3:Echo S2:Webbing')
  loan('Meter','Needle meter','1×2',.70,96,'I2','power','Black brick, cracked dial, a needle that bends at the warning line.',
    'U3:Circuit U3:Marrow O2:Reservoir O2:Flux O3:Surge O3:NightGlass O3:Echo W2:VesperRibbon')
  loan('Forceps','Locking forceps','1×1',.14,39,'M2','clinic','Thin steel jaws with a trace of blue lacquer in the hinge.',
    'M2:Trauma M2:Antiserum M3:Trauma M3:Stim O3:Oracle O3:NightGlass')
  loan('Scale','Dispensing scale','2×1',.52,84,'M3','supplies','A brushed tray over three orange digits. A ferry token sits on the pan.',
    'M2:Antiserum M2:FogCapsule M3:Stim N2:Salts N3:Ration W3:VesperLace')
  loan('Gauge','Slide gauge','1×1',.26,44,'V2','works','Long black jaws against a chipped steel rule.',
    'W1:Kite W2:Lumen W3:Vesper W1:LumenShard W1:VesperRibbon W1:KiteSpark O1:Prism O2:Glass A2:Visor')
  loan('Shears','Sail shears','2×1',.41,48,'V3','textile','Long blades with a brass screw and a loop of maroon cord.',
    'S1:Cloth S1:Courier S2:Survey S3:Hauler S2:Webbing A1:Weave A2:Liner')
  loan('Awl','Curved awl','1×1',.22,37,'V4','freight','Blackened point in a rounded cork block with a thumb groove.',
    'S2:Survey S3:Hauler U2:TanglePad A1:Weave A3:Carapace')
  loan('OpticKey','Lens spanner','1×1',.19,81,'I4','signal','Sliding twin pins in a red case with white calibration marks.',
    'O1:Blank O1:Prism O2:Glass O2:FlareBulb O3:Oracle O3:NightGlass')
  loan('Spigot','Frame mandrel','2×1',1.3,99,'V5','works','A stepped spindle. Each shaft has a different stripe.',
    'W2:Lumen W3:Vesper W2:KiteWisp W3:LumenCinder W3:VesperLace O2:Hush')
  loan('Rivet','Rivet setter','1×2',1.10,79,'V6','freight','A steel squeeze handle with three spare tips clipped into the grip.',
    'A2:Liner A2:Visor A3:Carapace O2:Hush O3:Surge S3:Hauler')

  // One charge works for one unit of capacity, whatever the wall time.
  const recipes = []
  function make(at,out,qty,minutes,charge,cost,unlock='',notes='') {
    recipes.push({at,out,qty,minutes,charge,cost,unlock,notes})
  }
  make('U0','Bandage',2,3,0,{Cloth:1},'','Manual. Always available, including a blackout.')
  make('U1','Marrow',1,9,0,{Tissue:1,Brine:1,Plate:1},'','Hand crank. Choose one of the four common organs.')
  make('U1','Loom',1,6,0,{Cable:1,Tape:1})
  make('U2','Cable',2,12,1,{Coil:1,Plate:1})
  make('U2','EchoLure',4,16,1,{Cassette:1,Circuit:1})
  make('U2','TanglePad',2,14,1,{Seal:1,Shuttle:1})
  make('U3','Circuit',1,22,1,{Cassette:1,Plate:1},'','Recover the control board from a pirate cassette. Never consumes a contract recording.')
  make('U3','Marrow',3,30,0,{NerveWhorl:1,Brine:2,Plate:2},'','Rare tissue. Hand crank. Three sealed cells.')
  make('S1','Seal',1,6,0,{Cloth:1,Tape:1})
  make('S1','Satchel',1,8,0,{Cloth:1})
  make('S1','Courier',1,18,0,{Cloth:2})
  make('S2','Webbing',1,26,0,{Cloth:2,Plate:1})
  make('S2','Survey',1,44,1,{Cloth:3,Seal:1,Shuttle:1})
  make('S3','Hauler',1,92,4,{Braid:1,Cloth:5,Seal:1,Plate:3},'V8')
  make('M1','Sterile',1,6,0,{Filter:1,Brine:1})
  make('M1','Patch',2,12,0,{Sterile:1,Cloth:1})
  make('N2','Salts',2,8,0,{Brine:1,Filter:2})
  make('M2','Antiserum',4,19,1,{GallBladder:1,Sterile:1,Filter:1})
  make('M2','Trauma',1,33,1,{Sterile:1,Bandage:2,Seal:1})
  make('M2','FogCapsule',4,20,1,{SumpMucus:1,Filter:1,Seal:1})
  make('M3','Stim',9,41,2,{NerveWhorl:1,Sterile:2,Salts:1},'M8')
  make('M3','Filter',3,19,1,{Cloth:1,Brine:1})
  make('M3','Trauma',4,76,3,{SplitJaw:1,Sterile:3,Seal:2,Bandage:4},'M12','Dental matrix holds a fracture in place. Same healing rules as the single kit.')
  make('W1','Bush',1,9,1,{Plate:2})
  make('W1','Kite',1,22,1,{Bush:1,Plate:1,Circuit:1})
  make('W1','KiteSpark',96,24,1,{Plate:1,Coil:1})
  make('W1','LumenShard',36,18,1,{Plate:1,Circuit:1})
  make('W1','VesperRibbon',36,16,1,{Tape:1,Cable:1})
  make('W2','Lumen',1,72,2,{Bush:2,Loom:1,Plate:1})
  make('W2','KiteWisp',8,23,1,{KiteSpark:8,SumpMucus:1,Filter:1})
  make('W3','Vesper',1,120,6,{Die:1,Bush:1,Driver:1,Plate:1},'V12')
  make('W3','LumenCinder',6,38,2,{LumenShard:6,SplitJaw:1,Tile:1})
  make('W3','VesperLace',9,40,2,{VesperRibbon:9,GallBladder:1,Sterile:1})
  make('O1','Driver',1,11,1,{Circuit:1,Cable:1})
  make('O1','Torch',1,16,0,{Blank:1,Plate:1})
  make('O1','Prism',1,26,1,{Blank:2,Plate:1,Sterile:1})
  make('O2','Reservoir',1,36,2,{Coil:1,Driver:1,Seal:1})
  make('O2','Flux',1,47,2,{Coil:1,Driver:1,Bush:1})
  make('O2','Hush',1,43,2,{Seal:1,Bush:2,Filter:1})
  make('O2','Glass',1,26,1,{Blank:2,Sterile:1})
  make('O3','Oracle',1,87,4,{Quartz:1,Blank:3,Driver:1,HaloEye:1},'I8')
  make('O3','Surge',1,68,4,{Rotor:1,Coil:2,Driver:1})
  make('O3','Echo',1,68,3,{Quartz:1,Cassette:1})
  make('O3','NightGlass',1,115,5,{Lamp:1,Quartz:1,Blank:3,HaloEye:1},'I12')
  make('A1','Panel',1,13,1,{Tile:1,Plate:1})
  make('A1','Shell',1,29,0,{Tile:1,Cloth:1,Plate:1})
  make('A1','Weave',1,38,1,{Tile:1,Cloth:2,Plate:1})
  make('A2','Liner',1,25,1,{Panel:1,Cloth:2})
  make('A2','Visor',1,56,3,{Panel:2,Blank:1,Seal:2})
  make('A3','Carapace',1,119,5,{Panel:4,Braid:1,Seal:2,Cloth:2},'V8')
  make('N1','Water',2,7,0,{Filter:1,Brine:1},'','Rain barrel. Drinking water never uses specimen brine from an opened cell.')
  make('N2','Ration',4,22,1,{Kelp:1,Water:1,Brine:1})
  make('N3','Ration',9,65,2,{Kelp:3,Filter:1,Water:1,Brine:1},'M10','Cold storage batch for several raids.')
  make('U1','Glowstick',4,9,0,{Brine:1,Filter:1,Plate:1})
  make('U2','Flare',3,17,1,{Cloth:1,Tape:1,Brine:1,Plate:1})
  make('O2','FlareBulb',4,27,1,{HaloEye:1,Blank:1,Plate:1})
  make('S1','Cloth',1,6,0,{Courier:1},'','Strip an empty spare Courier for intact cloth.')
  make('S2','Survey',1,30,1,{Courier:1,Seal:1,Cloth:1},'','Extend an empty Courier. Keeps the old shoulder straps.')
  make('S3','Hauler',1,51,2,{Survey:1,Seal:1,Cloth:2,Braid:1},'V8','Extend an empty Survey using a reinforced frame.')
  make('A1','Weave',1,18,0,{Cloth:1,Plate:1},'','Repair the selected Weave. Restore 30 condition points, up to 85%.')
  make('A2','Visor',1,24,1,{Blank:1,Seal:1},'','Refit an unmounted Sentinel. Restore 40 condition points, up to 90%.')
  make('A3','Carapace',1,49,2,{Panel:1,Seal:1},'','Repair the selected Carapace. Restore 45 condition points, up to 90%.')
  make('W2','VesperRibbon',36,16,1,{Cell:1,Tape:1},'','Rehouse a sealed Lumen supply cell. Marrow cells will not fit.')
  make('W3','Vesper',1,71,3,{Lumen:1,Driver:1,Bush:1,Plate:1},'V12','Replace the action on a bare, unloaded spare Lumen.')
  make('O1','Blank',1,13,0,{Glass:1},'','Grind down a loose magnifier. The module is consumed.')
  make('O3','Oracle',1,54,3,{Prism:1,Quartz:1,Driver:1},'I8','Regrind a loose Prism and retain the mount.')
  const repairs={Weave:[30,85],Visor:[40,90],Carapace:[45,90]}
  for(const r of recipes){
    r.tools=Object.keys(tools).filter(k=>tools[k].uses.includes(r.at+':'+r.out))
    if(r.at[0]==='A'&&r.notes&&repairs[r.out])r.repair=repairs[r.out]
  }
  // Optional finds. These do not replace a guaranteed contract item or consume
  // a regular extraction. A counterfoil is spent only after a successful use.
  items.LastFare=material('Last ferry chit','Access','1×1',.03,1,595,
    'Black punched card with a silver 02:18 across one corner.','One quiet ride. Call a service boat at a marked landing during the last two minutes. Keep the normal exits.')
  items.StampKey=material('Inspector’s key','Access','1×1',.09,1,720,
    'A bright blue key with two brass tabs and the shift foreman’s teeth marks.','Open either authority armoury twice. Each visit offers a sealed helmet or night glass, special charges and a matching mount. Spend one tab per visit. No required parts.')
  const passes={LastFare:{rooms:['K0','S6'],pct:1.2,uses:1},StampKey:{rooms:['K3','S3'],pct:.65,uses:2}}
  const fabrication = ['Marrow','Loom','Seal','Sterile','Bush','Driver','Panel']
  // All seven required sub-assemblies have a default recipe. Optional
  // alternatives and player equipment are deliberately excluded from the bill.
  const parts = Object.fromEntries(fabrication.map(k=>[k,recipes.find(r=>r.out===k)]))

  // Each specialised room has a designated case, a named surface and a
  // family. IDs below address the actual sites from tools/loot-sites.cjs.
  // Weights are percentages of one draw, leaving the remainder empty.
  const pools = {
    signal:   {Circuit:20,Blank:18,Coil:13,Cable:12,Quartz:4,Tape:7},
    works:    {Plate:22,Tile:17,Vice:8,Motor:6,Die:4,Cable:10,Tape:7},
    freight:  {Plate:19,Cable:15,Tape:12,Vice:6,Tile:13,Cloth:11,Shuttle:5,Slide:4},
    clinic:   {Filter:22,Brine:19,Tape:11,Lamp:4,Circuit:8,Blank:9},
    textile:  {Cloth:27,Tape:14,Shuttle:14,Filter:8,Plate:10,Braid:4},
    supplies: {Kelp:9,Cloth:17,Brine:20,Filter:11,Tape:13,Plate:9,Cable:7,Circuit:5,Flask:4},
    power:    {Motor:15,Coil:15,Circuit:14,Cable:15,Rotor:4,Plate:10,Tape:5}
  }
  const commons = {Plate:24,Tape:13,Cloth:12,Filter:8,Brine:7,Cable:13,Circuit:5}
  const bundle = {Plate:2,Filter:2,Brine:2}
  const rare = {signal:'Quartz',works:'Die',clinic:'Lamp',textile:'Braid',power:'Rotor',freight:'Slide',supplies:'Flask'}
  // Recovery is a field job. Neither money nor elapsed time buys a part.
  // A run of unrewarded inspections makes the contact offer a job BEFORE
  // the next deployment. Successful work plus extraction pays exactly one.
  const dryVisits=11, preferred=8, joint=7, clinicVisits=7
  const brokers={clinic:'M',supplies:'M',freight:'V',works:'V',textile:'V',power:'I',signal:'I',organ:'M'}
  const recoveries={
    signal:['Second hand','Catch the last tick on the test set. Pull the paper strip before the next one prints.'],
    works:['One good pair','Take a squeeze of the two jaw marks in the bench wax. The foreman broke the right tooth.'],
    clinic:['The blue line','Hold the tester against the lamp until the tube sings. Bring back the exposure strip.'],
    textile:['Lifeline','Cut the lead seal off the numbered sling and bring it back intact.'],
    power:['Dead centre','Turn the shaft to the dry stripe. Take the brass tag off the housing.'],
    freight:['Clearance','Draw the travelling block across the rack. Bring the strip of flattened solder.'],
    supplies:['Empty seats','Read the bottle numbers from the underside of the shelf. Take a rubbing of the odd one out.'],
    organ:['Specimen run','Take the temperature of the sealed box on the trolley. Bring back the strip before it goes clear.']
  }
  const toolOdds = 8 // per tool in the matched family, one exclusive extra draw
  const premium = [0,2,4] // extra rare percentage points in guarded rooms and surges
  const occupancy = {Clinic:59,Works:45,Signal:40,Rations:54,Watch:48,Effects:34,Votive:31}
  const locations = {}
  function room(id,name,family,container,surface,adjacent,clue) {
    locations[id]={id,name,family,container,surface,adjacent,clue,
      district:id[0]==='K'?'Kestrel':'Silt Marsh',guarded:['1','3'].includes(id[1])}
  }
  room('K0','Relay 09','signal',0,34,['K1','K6'],'Find the bench under the aerial. The coil bins are numbered backwards.')
  room('K1','Spindle works','works',30,38,['K2','K6'],'Toolroom steel. The foreman keeps the matched pairs behind a heavy lid.')
  room('K2','Bonded store','freight',5,41,['K1','K4'],'The straps are worth more than most of the freight now.')
  room('K3','Cold bunker','clinic',7,45,['K4','K5'],'Blue light at the trolley means there is still a seal on the tube.')
  room('K4','Tithe barn','textile',32,48,['K2','K3'],'The green canvas came from a ferry. Check the farm bench.')
  room('K5','Exchange','supplies',11,53,['K6','K3'],'Look above the empty tins. Staff kept a second shelf.')
  room('K6','Pump house','power',12,55,['K0','K5'],'A dry stripe across the shaft is worth the weight.')
  room('S0','Tide chapel','supplies',1,34,['S2','S1'],'The usher kept the boat blankets by the door.')
  room('S1','Drain works','power',30,36,['S4','S5'],'The driest motors go on the high rack, away from the waterline.')
  room('S2','Tithe barn','freight',5,41,['S0','S1'],'Try the repair bench. They used to fix the ferry seats here.')
  room('S3','Red sluice','clinic',7,43,['S6','S5'],'Gate injuries came through here. Check the field trolley.')
  room('S4','Pine lodge','textile',8,47,['S2','S1'],'Somebody unpicked all the life jackets in the front room.')
  room('S5','Saw mill','works',10,51,['S1','S3'],'Follow the sawdust to the joinery bench. Mind the long windows.')
  room('S6','Ferry shed','signal',12,56,['S3','S5'],'The last ticket clerk repaired radios under the counter.')
  // An offer from a merchant is independent of craft eligibility. The
  // four commodity inputs stay useful on the player market. Some specific
  // installations request a qualified copy even for a commodity.
  const personal = new Set([...Object.values(rare), ...Object.keys(tools), ...Object.keys(passes),
    ...tissue,'Tissue','NerveWhorl','Amber','Pearl','Idol','Plate','Brine','Vice','Shuttle',
    'Motor','Circuit','Coil','Tile','Blank','Kelp','Cassette'])
  function qualified(order,key){
    return personal.has(key) ? order.cost[key]||0 : order.raid?.[key]||0
  }
  // A recovered blank or board can be made from a personally recovered
  // donor. Vendor glass remains useful as an optic, never as proof.
  const salvaged={Blank:'Glass',Circuit:'Cassette'}
  function eligible(origin,key){
    return origin==='raid'||origin==='mission'||(origin==='recovered'&&!!salvaged[key])
  }
  return {items,initial,tools,passes,brokers,preferred,tissue,substitutes,skills,threshold,rank,benefit,stations,steps,recipes,parts,
          personal,qualified,salvaged,eligible,
          power,capacity,perCell,pools,commons,bundle,rare,toolOdds,dryVisits,clinicVisits,recoveries,premium,occupancy,locations,joint}
})()
if (typeof module!=='undefined') module.exports = Plan
